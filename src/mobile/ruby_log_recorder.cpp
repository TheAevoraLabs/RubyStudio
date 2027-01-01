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

#include <cstdint>
#include <cstring>
#include <deque>

#if defined(Q_OS_ANDROID)
#include <QJniObject>
#include <android/log.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#elif defined(Q_OS_UNIX)
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#endif

namespace ruby::android::logs {

namespace {

constexpr qint64 kRetentionMs = 5 * 60 * 1000; // 5 minutes
constexpr qsizetype kMaxRingBytes = 512 * 1024;
constexpr qsizetype kMaxLogcatBytes = 256 * 1024;
constexpr qsizetype kMaxPrevSessionBytes = 32 * 1024;
constexpr qsizetype kMaxVkTraceBytes = 64 * 1024;

#if defined(Q_OS_UNIX)
// Async-signal-safe state populated strictly before installing signal handlers.
int s_vkTraceFd = -1;
int s_nativeCrashFd = -1;
volatile sig_atomic_t s_inCrashHandler = 0;
struct sigaction s_prevActions[4]{};
bool s_crashHandlersInstalled = false;

constexpr int kCrashSignals[4] = { SIGSEGV, SIGABRT, SIGBUS, SIGFPE };

const char* signalName(int sig) {
    switch (sig) {
    case SIGSEGV: return "SIGSEGV";
    case SIGABRT: return "SIGABRT";
    case SIGBUS:  return "SIGBUS";
    case SIGFPE:  return "SIGFPE";
    default:      return "UNKNOWN";
    }
}

void writeAllSafe(int fd, const char* data, size_t len) {
    if (fd < 0 || !data || len == 0) return;
    while (len > 0) {
        const ssize_t n = ::write(fd, data, len);
        if (n <= 0) break;
        data += n;
        len -= size_t(n);
    }
}

size_t appendStr(char* buf, size_t pos, size_t cap, const char* s) {
    if (!s) return pos;
    while (*s && pos + 1 < cap) {
        buf[pos++] = *s++;
    }
    return pos;
}

size_t appendDec(char* buf, size_t pos, size_t cap, unsigned long val) {
    char tmp[32];
    size_t n = 0;
    if (val == 0) {
        tmp[n++] = '0';
    } else {
        while (val > 0 && n < sizeof(tmp)) {
            tmp[n++] = char('0' + (val % 10));
            val /= 10;
        }
    }
    while (n > 0 && pos + 1 < cap) {
        buf[pos++] = tmp[--n];
    }
    return pos;
}

size_t appendHex(char* buf, size_t pos, size_t cap, uintptr_t val) {
    static const char kHex[] = "0123456789abcdef";
    pos = appendStr(buf, pos, cap, "0x");
    char tmp[2 * sizeof(uintptr_t)];
    size_t n = 0;
    if (val == 0) {
        tmp[n++] = '0';
    } else {
        while (val > 0 && n < sizeof(tmp)) {
            tmp[n++] = kHex[val & 0xFu];
            val >>= 4;
        }
    }
    while (n > 0 && pos + 1 < cap) {
        buf[pos++] = tmp[--n];
    }
    return pos;
}

void crashSignalHandler(int sig, siginfo_t* info, void* /*ucontext*/) {
    if (s_inCrashHandler) {
        ::_exit(128 + sig);
    }
    s_inCrashHandler = 1;

    char msg[256];
    size_t pos = 0;
    pos = appendStr(msg, pos, sizeof(msg), "\n=== NATIVE CRASH SIGNAL ===\nsignal=");
    pos = appendStr(msg, pos, sizeof(msg), signalName(sig));
    pos = appendStr(msg, pos, sizeof(msg), " (");
    pos = appendDec(msg, pos, sizeof(msg), static_cast<unsigned long>(sig));
    pos = appendStr(msg, pos, sizeof(msg), ") pid=");
    pos = appendDec(msg, pos, sizeof(msg), static_cast<unsigned long>(::getpid()));
    if (info) {
        pos = appendStr(msg, pos, sizeof(msg), " code=");
        pos = appendDec(msg, pos, sizeof(msg), static_cast<unsigned long>(info->si_code));
        pos = appendStr(msg, pos, sizeof(msg), " addr=");
        pos = appendHex(msg, pos, sizeof(msg), reinterpret_cast<uintptr_t>(info->si_addr));
    }
    pos = appendStr(msg, pos, sizeof(msg), "\n");

    if (s_vkTraceFd >= 0) {
        writeAllSafe(s_vkTraceFd, msg, pos);
        ::fsync(s_vkTraceFd);
    }
    if (s_nativeCrashFd >= 0) {
        writeAllSafe(s_nativeCrashFd, msg, pos);
        ::fsync(s_nativeCrashFd);
    }

    int idx = -1;
    for (int i = 0; i < 4; ++i) {
        if (kCrashSignals[i] == sig) {
            idx = i;
            break;
        }
    }
    if (idx >= 0) {
        ::sigaction(sig, &s_prevActions[idx], nullptr);
    } else {
        ::signal(sig, SIG_DFL);
    }

    s_inCrashHandler = 0;
    if (sig == SIGABRT) {
        ::raise(sig);
    }
    // For synchronous fault signals (SIGSEGV/SIGBUS/SIGFPE), returning re-executes
    // the faulting instruction so debuggerd/ART captures the exact original PC.
}

void installCrashHandlersLocked() {
    if (s_crashHandlersInstalled) return;
    s_crashHandlersInstalled = true;
    struct sigaction sa{};
    sa.sa_sigaction = crashSignalHandler;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigemptyset(&sa.sa_mask);
    for (int i = 0; i < 4; ++i) {
        ::sigaction(kCrashSignals[i], &sa, &s_prevActions[i]);
    }
}
#endif

struct Entry {
    qint64 epochMs = 0;
    QString line;
};

struct State {
    QMutex mutex;
    std::deque<Entry> entries;
    qsizetype totalBytes = 0;
    QMap<QString, QString> headers;
    QString persistDir;
    QString liveLogPath;
    QString prevSessionLogPath;
    QString vkTracePath;
    QString vkPrevTracePath;
    QString nativeCrashPath;
    bool persistenceInitialized = false;
    bool vkTraceActive = false;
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

QString resolvePersistDir() {
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#if defined(Q_OS_ANDROID)
    if (base.isEmpty()) {
        const QJniObject pathObj = QJniObject::callStaticObjectMethod(
            "in/aevora/ruby/RubyActivity",
            "getExternalFilesPathSafe",
            "()Ljava/lang/String;");
        if (pathObj.isValid() && !pathObj.toString().isEmpty()) {
            base = pathObj.toString();
        }
    }
#endif
    if (!base.isEmpty()) {
        QDir().mkpath(base);
    }
    return base;
}

void populatePathsLocked(State& st, const QString& base) {
    st.persistDir = base;
    st.liveLogPath = base + QStringLiteral("/rubytouch_runtime.log");
    st.prevSessionLogPath = base + QStringLiteral("/rubytouch_prev_session.log");
    st.vkTracePath = base + QStringLiteral("/vulkan_boot_trace.log");
    st.vkPrevTracePath = base + QStringLiteral("/vulkan_boot_prev.log");
    st.nativeCrashPath = base + QStringLiteral("/last_native_crash.txt");
}

bool rotateFile(const QString& src, const QString& dst) {
    if (!QFile::exists(src)) return false;
    QFile::remove(dst);
    return QFile::rename(src, dst);
}

void ensurePersistenceLocked(State& st) {
    if (st.persistenceInitialized) return;
    const QString base = resolvePersistDir();
    if (base.isEmpty()) return;

    populatePathsLocked(st, base);
    st.persistenceInitialized = true;

    // Preserve the prior process's runtime log before starting a fresh one.
    rotateFile(st.liveLogPath, st.prevSessionLogPath);

    QFile f(st.liveLogPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        const QString hdr = QStringLiteral("=== SESSION START pid=%1 time=%2 ===\n")
            .arg(qint64(
#if defined(Q_OS_UNIX)
                ::getpid()
#else
                0
#endif
                ))
            .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs));
        f.write(hdr.toUtf8());
        for (const auto& e : st.entries) {
            f.write(e.line.toUtf8());
            f.write("\n", 1);
        }
    }
}

void appendVkTraceRawLocked(const State& st, const QString& line, bool doFsync) {
    if (!st.vkTraceActive) return;
#if defined(Q_OS_UNIX)
    if (s_vkTraceFd >= 0) {
        QByteArray utf8 = line.toUtf8();
        utf8.append('\n');
        writeAllSafe(s_vkTraceFd, utf8.constData(), size_t(utf8.size()));
        if (doFsync) {
            ::fsync(s_vkTraceFd);
        }
    }
#else
    Q_UNUSED(doFsync);
    if (!st.vkTracePath.isEmpty()) {
        QFile f(st.vkTracePath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            f.write(line.toUtf8());
            f.write("\n", 1);
            f.flush();
        }
    }
#endif
}

bool shouldMirrorToVkTrace(const QString& line, int androidPriority) {
    if (line.contains(QLatin1String("[VK-BOOT]")) ||
        line.contains(QLatin1String("[VK-VP]")) ||
        line.contains(QLatin1String("qt.rhi")) ||
        line.contains(QLatin1String("qt.scenegraph")) ||
        line.contains(QLatin1String("qt.vulkan")) ||
        line.contains(QLatin1String("Vulkan")) ||
        line.contains(QLatin1String("SceneGraph")) ||
        line.contains(QLatin1String("QRhi")) ||
        line.contains(QLatin1String("swapchain")) ||
        line.contains(QLatin1String("AdrenoVK"))) {
        return true;
    }
#if defined(Q_OS_ANDROID)
    return androidPriority >= ANDROID_LOG_WARN;
#else
    return androidPriority >= 5;
#endif
}

void recordLine(const QString& formatted, int androidPriority, const char* tag) {
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        st.entries.push_back(Entry{nowMs, formatted});
        st.totalBytes += formatted.size() * 2;
        pruneLocked(st, nowMs);

        if (st.persistenceInitialized && !st.liveLogPath.isEmpty()) {
            QFile f(st.liveLogPath);
            if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                f.write(formatted.toUtf8());
                f.write("\n", 1);
            }
        }
        if (st.vkTraceActive && shouldMirrorToVkTrace(formatted, androidPriority)) {
            const bool urgent =
                formatted.contains(QLatin1String("[VK-BOOT]")) ||
                formatted.contains(QLatin1String("[VK-VP]")) ||
                formatted.contains(QLatin1String("qt.rhi")) ||
                formatted.contains(QLatin1String("qt.vulkan")) ||
                formatted.contains(QLatin1String("swapchain")) ||
#if defined(Q_OS_ANDROID)
                androidPriority >= ANDROID_LOG_ERROR;
#else
                androidPriority >= 6;
#endif
            appendVkTraceRawLocked(st, formatted, urgent);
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

QString readTextFileTail(const QString& path, qsizetype maxBytes) {
    if (path.isEmpty()) return {};
    QFile f(path);
    if (!f.exists() || !f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    const qint64 sz = f.size();
    bool truncated = false;
    if (sz > maxBytes) {
        f.seek(sz - maxBytes);
        truncated = true;
    }
    QByteArray data = f.readAll();
    if (data.isEmpty()) return {};
    QString text = QString::fromUtf8(data);
    if (truncated) {
        text = QStringLiteral("[...truncated to last %1 bytes of %2...]\n").arg(maxBytes).arg(sz) + text;
    }
    return text;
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
                QStringLiteral("--pid=") + pid,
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
    if (pathObj.isValid() && !pathObj.toString().isEmpty()) {
        candidates << (pathObj.toString() + QStringLiteral("/last_crash.txt"));
    }
#endif
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!appData.isEmpty())
        candidates << (appData + QStringLiteral("/last_crash.txt"));

    for (const QString& p : candidates) {
        const QString text = readTextFileTail(p, kMaxVkTraceBytes);
        if (!text.isEmpty()) return text;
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

void initPersistence() {
    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        ensurePersistenceLocked(st);
    }
    const QString base = resolvePersistDir();
    if (!base.isEmpty()) {
        setHeaderContext(QStringLiteral("logPersistDir"), base);
    }
}

void beginVulkanBootTrace(const QString& reason) {
    QString tracePath;
    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        ensurePersistenceLocked(st);
        if (st.vkTracePath.isEmpty()) return;

        // Rotate the prior Vulkan trace so even consecutive Vulkan attempts retain history.
        rotateFile(st.vkTracePath, st.vkPrevTracePath);
        // Clear any stale native crash record only when starting a fresh Vulkan probe
        // (wait: keep previous crash readable by moving it? Append is clearer via header).
        tracePath = st.vkTracePath;

#if defined(Q_OS_UNIX)
        if (s_vkTraceFd >= 0) {
            ::close(s_vkTraceFd);
            s_vkTraceFd = -1;
        }
        const QByteArray tracePathUtf8 = st.vkTracePath.toUtf8();
        s_vkTraceFd = ::open(tracePathUtf8.constData(),
                             O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC,
                             0600);

        if (s_nativeCrashFd < 0 && !st.nativeCrashPath.isEmpty()) {
            const QByteArray crashPathUtf8 = st.nativeCrashPath.toUtf8();
            s_nativeCrashFd = ::open(crashPathUtf8.constData(),
                                     O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
                                     0600);
        }
        installCrashHandlersLocked();
#endif
        st.vkTraceActive = true;

        const QString hdr = QStringLiteral("=== VULKAN BOOT TRACE pid=%1 start=%2 reason=%3 ===")
            .arg(qint64(
#if defined(Q_OS_UNIX)
                ::getpid()
#else
                0
#endif
                ))
            .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs))
            .arg(reason);
        appendVkTraceRawLocked(st, hdr, true);

        // Flush any already-buffered [VK-BOOT] lines from early main().
        for (const auto& e : st.entries) {
            if (shouldMirrorToVkTrace(e.line, 4)) {
                appendVkTraceRawLocked(st, e.line, false);
            }
        }
#if defined(Q_OS_UNIX)
        if (s_vkTraceFd >= 0) {
            ::fsync(s_vkTraceFd);
        }
#endif
    }
    setHeaderContext(QStringLiteral("vulkanTraceFile"), tracePath);
    append(QStringLiteral("VK-BOOT"),
           QStringLiteral("Persistent Vulkan boot trace started: %1").arg(tracePath));
}

void writeVulkanTraceLine(const QString& line) {
    auto& st = state();
    QMutexLocker lock(&st.mutex);
    if (!st.vkTraceActive) return;
    appendVkTraceRawLocked(st, line, true);
}

void markVulkanBootSucceeded() {
    auto& st = state();
    QMutexLocker lock(&st.mutex);
    if (!st.vkTraceActive) return;
    const QString line = QStringLiteral("%1 [I] [VK-BOOT] MARKER: FIRST_VULKAN_FRAME_SWAPPED (boot succeeded)")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")));
    appendVkTraceRawLocked(st, line, true);
}

bool hasPersistedVulkanTrace() {
    QString latestPath;
    QString prevPath;
    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        ensurePersistenceLocked(st);
        latestPath = st.vkTracePath;
        prevPath = st.vkPrevTracePath;
    }
    auto nonEmpty = [](const QString& p) {
        if (p.isEmpty()) return false;
        QFile f(p);
        return f.exists() && f.size() > 0;
    };
    return nonEmpty(latestPath) || nonEmpty(prevPath);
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
    out.reserve(96 * 1024);
    out += QStringLiteral("=== RUBY TOUCH LAST 5 MINUTES DIAGNOSTIC LOG ===\n");
    out += QStringLiteral("Captured: %1\n")
               .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs));

    QString vkTracePath;
    QString vkPrevTracePath;
    QString nativeCrashPath;
    QString prevSessionPath;
    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        ensurePersistenceLocked(st);
        vkTracePath = st.vkTracePath;
        vkPrevTracePath = st.vkPrevTracePath;
        nativeCrashPath = st.nativeCrashPath;
        prevSessionPath = st.prevSessionLogPath;

        pruneLocked(st, QDateTime::currentMSecsSinceEpoch());
        out += QStringLiteral("\n--- CONTEXT ---\n");
        for (auto it = st.headers.constBegin(); it != st.headers.constEnd(); ++it) {
            out += it.key() + QStringLiteral(": ") + it.value() + QLatin1Char('\n');
        }
    }

    // Persisted Vulkan boot traces survive process death & auto-recovery restarts.
    const QString vkLatest = readTextFileTail(vkTracePath, kMaxVkTraceBytes);
    if (!vkLatest.isEmpty()) {
        out += QStringLiteral("\n--- LATEST VULKAN BOOT TRACE (vulkan_boot_trace.log) ---\n");
        out += vkLatest;
        if (!vkLatest.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    } else {
        out += QStringLiteral("\n--- LATEST VULKAN BOOT TRACE (vulkan_boot_trace.log) ---\n(none recorded yet)\n");
    }

    const QString vkPrev = readTextFileTail(vkPrevTracePath, kMaxVkTraceBytes);
    if (!vkPrev.isEmpty()) {
        out += QStringLiteral("\n--- PREVIOUS VULKAN BOOT TRACE (vulkan_boot_prev.log) ---\n");
        out += vkPrev;
        if (!vkPrev.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    }

    const QString nativeCrash = readTextFileTail(nativeCrashPath, kMaxVkTraceBytes);
    if (!nativeCrash.isEmpty()) {
        out += QStringLiteral("\n--- LAST NATIVE CRASH (last_native_crash.txt) ---\n");
        out += nativeCrash;
        if (!nativeCrash.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    }

    const QString crash = readLastCrashFile();
    if (!crash.isEmpty()) {
        out += QStringLiteral("\n--- LAST_CRASH.TXT (JAVA) ---\n");
        out += crash;
        if (!crash.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    }

    const QString prevSession = readTextFileTail(prevSessionPath, kMaxPrevSessionBytes);
    if (!prevSession.isEmpty()) {
        out += QStringLiteral("\n--- PREVIOUS SESSION LOG TAIL (rubytouch_prev_session.log) ---\n");
        out += prevSession;
        if (!prevSession.endsWith(QLatin1Char('\n'))) out += QLatin1Char('\n');
    }

    {
        auto& st = state();
        QMutexLocker lock(&st.mutex);
        pruneLocked(st, QDateTime::currentMSecsSinceEpoch());
        out += QStringLiteral("\n--- QT/QML/VULKAN RING BUFFER (CURRENT PID, %1 entries) ---\n")
                   .arg(st.entries.size());
        for (const auto& e : st.entries) {
            out += e.line;
            out += QLatin1Char('\n');
        }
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
