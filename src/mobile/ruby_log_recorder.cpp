#include "ruby_log_recorder.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QMap>
#include <QMutex>
#include <QMutexLocker>
#include <QProcess>
#include <QStandardPaths>
#include <QStringList>
#include <QThread>

#include <deque>
#include <cstdint>

#if defined(Q_OS_ANDROID)
#include <QJniObject>
#include <android/log.h>
#include <unistd.h>
#endif

namespace ruby::android::logs {

namespace {

constexpr qint64 kRetentionMs = 5 * 60 * 1000; // 5 minutes
constexpr qsizetype kMaxRingBytes = 512 * 1024;
constexpr qsizetype kMaxLogcatBytes = 256 * 1024;

struct Entry {
    qint64 epochMs = 0;
    QString line;
};

struct State {
    QMutex mutex;
    std::deque<Entry> entries;
    qsizetype totalBytes = 0;
    QMap<QString, QString> headers;
    QString liveLogPath;
    QtMessageHandler prevHandler = nullptr;
    bool installed = false;
};

State& state() {
    static State s;
    return s;
}

void pruneLocked(State& st, qint64 nowMs) {
    const qint64 cutoff = nowMs - kRetentionMs;
    while (!st.entries.empty() &&
           (st.entries.front().epochMs < cutoff || st.totalBytes > kMaxRingBytes)) {
        st.totalBytes -= st.entries.front().line.size() * 2;
        st.entries.pop_front();
    }
    if (st.totalBytes < 0) st.totalBytes = 0;
}

void ensureLiveLogPathLocked(State& st) {
    if (!st.liveLogPath.isEmpty()) return;
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) return;
    QDir().mkpath(base);
    st.liveLogPath = base + QStringLiteral("/rubytouch_runtime.log");
}

void recordLine(const QString& formatted, int androidPriority, const char* tag) {
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        st.entries.push_back(Entry{nowMs, formatted});
        st.totalBytes += formatted.size() * 2;
        pruneLocked(st, nowMs);

        ensureLiveLogPathLocked(st);
        if (!st.liveLogPath.isEmpty()) {
            QFile f(st.liveLogPath);
            if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                f.write(formatted.toUtf8());
                f.write("\n", 1);
            }
        }
    }
#if defined(Q_OS_ANDROID)
    const QByteArray utf8 = formatted.toUtf8();
    __android_log_write(androidPriority, tag ? tag : "RubyTouch", utf8.constData());
#else
    Q_UNUSED(androidPriority);
    Q_UNUSED(tag);
#endif
}

const char* msgTypeTag(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:    return "D";
    case QtInfoMsg:     return "I";
    case QtWarningMsg:  return "W";
    case QtCriticalMsg: return "E";
    case QtFatalMsg:    return "F";
    }
    return "?";
}

void qtMessageHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg) {
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
    const quintptr tid = reinterpret_cast<quintptr>(QThread::currentThreadId());
    const QString cat = (ctx.category && ctx.category[0] != '\0')
        ? QString::fromUtf8(ctx.category)
        : QStringLiteral("default");
    const QString line = QStringLiteral("%1 [%2] [T:%3] [%4] %5")
        .arg(ts,
             QLatin1String(msgTypeTag(type)),
             QString::number(quint64(tid) & 0xFFFFu, 16),
             cat,
             msg);

    int prio = 4; // ANDROID_LOG_INFO
#if defined(Q_OS_ANDROID)
    switch (type) {
    case QtDebugMsg:    prio = ANDROID_LOG_DEBUG; break;
    case QtInfoMsg:     prio = ANDROID_LOG_INFO; break;
    case QtWarningMsg:  prio = ANDROID_LOG_WARN; break;
    case QtCriticalMsg: prio = ANDROID_LOG_ERROR; break;
    case QtFatalMsg:    prio = ANDROID_LOG_FATAL; break;
    }
#endif
    recordLine(line, prio, "RubyTouch");

    auto& st = state();
    if (type == QtFatalMsg && st.prevHandler) {
        st.prevHandler(type, ctx, msg);
    }
}

QString readCurrentPidLogcat() {
#if defined(Q_OS_ANDROID)
    const QString pid = QString::number(qint64(::getpid()));
    const QString since = QDateTime::currentDateTime().addSecs(-300)
        .toString(QStringLiteral("MM-dd HH:mm:ss.000"));
    QProcess proc;
    proc.start(QStringLiteral("logcat"),
               {QStringLiteral("-d"),
                QStringLiteral("-v"), QStringLiteral("threadtime"),
                QStringLiteral("--pid=" ) + pid,
                QStringLiteral("-t"), since});
    if (!proc.waitForFinished(3000)) {
        proc.kill();
        return QStringLiteral("(logcat timed out after 3s)\n");
    }
    QByteArray out = proc.readAllStandardOutput();
    if (out.isEmpty()) {
        // Fallback without -t for older Android logcat implementations.
        QProcess proc2;
        proc2.start(QStringLiteral("logcat"),
                    {QStringLiteral("-d"),
                     QStringLiteral("-v"), QStringLiteral("threadtime"),
                     QStringLiteral("--pid=") + pid});
        if (proc2.waitForFinished(3000))
            out = proc2.readAllStandardOutput();
        else
            proc2.kill();
    }
    if (out.size() > kMaxLogcatBytes) {
        out = out.right(kMaxLogcatBytes);
    }
    return QString::fromUtf8(out);
#else
    return QStringLiteral("(logcat only available on Android)\n");
#endif
}

QString readLastCrashFile() {
    QStringList candidates;
#if defined(Q_OS_ANDROID)
    const QJniObject pathObj = QJniObject::callStaticObjectMethod(
        "in/aevora/ruby/RubyActivity",
        "getExternalFilesPathSafe",
        "()Ljava/lang/String;");
    if (pathObj.isValid()) {
        candidates << (pathObj.toString() + QStringLiteral("/last_crash.txt"));
    }
#endif
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!appData.isEmpty())
        candidates << (appData + QStringLiteral("/last_crash.txt"));

    for (const QString& p : candidates) {
        QFile f(p);
        if (f.exists() && f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return QString::fromUtf8(f.readAll());
        }
    }
    return {};
}

} // namespace

void install() {
    auto& st = state();
    QMutexLocker lock(&st.mutex);
    if (st.installed) return;
    st.installed = true;
    st.prevHandler = qInstallMessageHandler(qtMessageHandler);
    lock.unlock();
    append(QStringLiteral("LOG"), QStringLiteral("RubyLogRecorder installed (5-minute ring buffer active)."));
}

void setHeaderContext(const QString& key, const QString& value) {
    auto& st = state();
    QMutexLocker lock(&st.mutex);
    st.headers.insert(key, value);
}

void append(const QString& tag, const QString& message) {
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
    const QString line = QStringLiteral("%1 [I] [%2] %3").arg(ts, tag, message);
    int prio = 4;
#if defined(Q_OS_ANDROID)
    prio = ANDROID_LOG_INFO;
#endif
    recordLine(line, prio, "RubyTouch");
}

int entryCount() {
    auto& st = state();
    QMutexLocker lock(&st.mutex);
    pruneLocked(st, QDateTime::currentMSecsSinceEpoch());
    return int(st.entries.size());
}

QString collectLastFiveMinutesReport() {
    QString out;
    out.reserve(64 * 1024);
    out += QStringLiteral("=== RUBY TOUCH LAST 5 MINUTES DIAGNOSTIC LOG ===\n");
    out += QStringLiteral("Captured: %1\n")
               .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs));

    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        pruneLocked(st, QDateTime::currentMSecsSinceEpoch());
        out += QStringLiteral("\n--- CONTEXT ---\n");
        for (auto it = st.headers.constBegin(); it != st.headers.constEnd(); ++it) {
            out += it.key() + QStringLiteral(": ") + it.value() + QLatin1Char('\n');
        }
        out += QStringLiteral("\n--- QT/QML/VULKAN RING BUFFER (%1 entries) ---\n")
                   .arg(st.entries.size());
        for (const auto& e : st.entries) {
            out += e.line;
            out += QLatin1Char('\n');
        }
    }

    const QString crash = readLastCrashFile();
    if (!crash.isEmpty()) {
        out += QStringLiteral("\n--- LAST_CRASH.TXT ---\n");
        out += crash;
        if (!crash.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    }

    out += QStringLiteral("\n--- ANDROID LOGCAT (OWN PID, LAST 5 MIN) ---\n");
    out += readCurrentPidLogcat();
    if (!out.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    return out;
}

QString saveLastFiveMinutesReport() {
    const QString report = collectLastFiveMinutesReport();
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString fileName = QStringLiteral("rubytouch_last5m_%1.txt").arg(stamp);

    QString dirPath;
#if defined(Q_OS_ANDROID)
    const QJniObject pathObj = QJniObject::callStaticObjectMethod(
        "in/aevora/ruby/RubyActivity",
        "getExternalFilesPathSafe",
        "()Ljava/lang/String;");
    if (pathObj.isValid() && !pathObj.toString().isEmpty()) {
        dirPath = pathObj.toString() + QStringLiteral("/logs");
    }
#endif
    if (dirPath.isEmpty()) {
        dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs");
    }
    QDir().mkpath(dirPath);
    const QString fullPath = dirPath + QLatin1Char('/') + fileName;
    QFile f(fullPath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        qWarning("RubyLogRecorder: failed to write %s: %s",
                 qUtf8Printable(fullPath), qUtf8Printable(f.errorString()));
        return {};
    }
    f.write(report.toUtf8());
    f.close();
    qInfo("RubyLogRecorder: saved 5-min log report (%lld bytes) to %s",
          qint64(report.size()), qUtf8Printable(fullPath));
    return fullPath;
}

bool copyLastFiveMinutesReport() {
    const QString report = collectLastFiveMinutesReport();
    if (auto* cb = QGuiApplication::clipboard()) {
        cb->setText(report);
        qInfo("RubyLogRecorder: copied 5-min log report (%lld chars) to clipboard.",
              qint64(report.size()));
        return true;
    }
    return false;
}

void shareLastFiveMinutesReport() {
    const QString report = collectLastFiveMinutesReport();
    const QString savedPath = saveLastFiveMinutesReport();
#if defined(Q_OS_ANDROID)
    const QJniObject jTitle = QJniObject::fromString(
        QStringLiteral("Ruby Touch Last 5 Min Logs"));
    // Keep EXTRA_TEXT safely below Android Binder's TransactionTooLarge limit.
    constexpr qsizetype kShareMaxChars = 160000;
    QString shareText = report;
    if (shareText.size() > kShareMaxChars) {
        shareText = QStringLiteral("[Truncated to latest %1 chars; full file saved at %2]\n\n")
                        .arg(kShareMaxChars)
                        .arg(savedPath) +
                    shareText.right(kShareMaxChars);
    }
    const QJniObject jContent = QJniObject::fromString(shareText);
    QJniObject::callStaticMethod<void>(
        "in/aevora/ruby/RubyActivity",
        "shareLogText",
        "(Ljava/lang/String;Ljava/lang/String;)V",
        jTitle.object<jstring>(),
        jContent.object<jstring>());
#else
    Q_UNUSED(savedPath);
    if (auto* cb = QGuiApplication::clipboard()) {
        cb->setText(report);
    }
#endif
}

} // namespace ruby::android::logs
