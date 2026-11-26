// ============================================================================
// adb_manager.cpp — ADB Device Communication Manager
// ============================================================================

#include "adb_manager.h"
#include <QProcess>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>
#include <QMetaObject>
#include <QRegularExpression>

AdbManager& AdbManager::instance() {
    static AdbManager inst;
    return inst;
}

AdbManager::AdbManager(QObject* parent) : QObject(parent) {
    m_adb_path = find_adb();
    m_poll_timer = new QTimer(this);
    m_poll_timer->setInterval(3000);
    connect(m_poll_timer, &QTimer::timeout, this, &AdbManager::poll_devices);
}

QString AdbManager::find_adb() const {
    // Check standard paths
    QStringList candidates = {
        "/usr/bin/adb",
        "/usr/local/bin/adb",
        QDir::homePath() + "/Android/Sdk/platform-tools/adb",
        QDir::homePath() + "/.local/share/android-sdk/platform-tools/adb",
        QStandardPaths::findExecutable("adb"),
    };
    for (const QString& c : candidates) {
        if (!c.isEmpty() && QFileInfo::exists(c))
            return c;
    }
    return "adb"; // hope it's in PATH
}

bool AdbManager::is_device_connected() const {
    return m_connected;
}

QString AdbManager::device_serial() const {
    return m_serial;
}

void AdbManager::start_device_poll() {
    m_poll_timer->start();
    poll_devices(); // immediate first check
}

void AdbManager::poll_devices() {
    QString out = run_sync({"devices"}, 4000);
    QStringList lines = out.split(QRegularExpression("[\r\n]+"), Qt::SkipEmptyParts);

    QString new_serial;
    for (int i = 1; i < lines.size(); ++i) {
        QString line = lines[i].trimmed();
        if (line.isEmpty()) continue;
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() >= 2 && parts[1].trimmed() == "device") {
            new_serial = parts[0].trimmed();
            break;
        }
    }

    bool now_connected = !new_serial.isEmpty();

    if (now_connected && (!m_connected || m_serial != new_serial)) {
        m_connected = true;
        m_serial    = new_serial;
        emit deviceConnected(m_serial);
        emit logLine(QString("Device connected: %1").arg(m_serial));
    } else if (!now_connected && m_connected) {
        m_connected = false;
        m_serial.clear();
        emit deviceDisconnected();
        emit logLine("Device disconnected");
    }
}

QString AdbManager::run_sync(QStringList args, int timeout_ms) {
    QProcess proc;
    proc.setProgram(m_adb_path);
    if (!m_serial.isEmpty() && args.first() != "devices") {
        args.prepend(m_serial);
        args.prepend("-s");
    }
    proc.setArguments(args);
    proc.setProcessChannelMode(QProcess::MergedChannels);
    proc.start();
    if (!proc.waitForFinished(timeout_ms)) {
        proc.kill();
        return QString();
    }
    return QString::fromLocal8Bit(proc.readAll());
}

void AdbManager::run_async(QStringList args) {
    QProcess* proc = new QProcess(this);
    proc->setProgram(m_adb_path);
    if (!m_serial.isEmpty()) {
        QStringList prefixed;
        prefixed << "-s" << m_serial;
        prefixed << args;
        args = prefixed;
    }
    proc->setArguments(args);

    QString cmd_str = m_adb_path + " " + args.join(" ");

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, cmd_str](int exitCode, QProcess::ExitStatus) {
        QString out = QString::fromLocal8Bit(proc->readAllStandardOutput());
        emit commandFinished(cmd_str, exitCode, out);
        proc->deleteLater();
    });

    connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc]() {
        QString text = QString::fromLocal8Bit(proc->readAllStandardOutput());
        for (const QString& line : text.split('\n')) {
            if (!line.trimmed().isEmpty())
                emit logLine(line.trimmed());
        }
    });

    proc->start();
    emit logLine(QString("Running: adb %1").arg(args.join(" ")));
}

bool AdbManager::push_file(const QString& local, const QString& remote) {
    QString out = run_sync({"push", local, remote}, 60000);
    bool ok = out.contains("pushed") || out.contains("file pushed") || out.contains("bytes in");
    emit logLine(ok ? QString("Pushed %1 → %2").arg(local, remote)
                    : QString("Push failed: %1").arg(out));
    return ok;
}

bool AdbManager::pull_file(const QString& remote, const QString& local) {
    QString out = run_sync({"pull", remote, local}, 60000);
    bool ok = (QFile::exists(local) && QFileInfo(local).size() > 0) ||
              out.contains("pulled") || out.contains("1 file pulled");
    emit logLine(ok ? QString("Pulled %1 → %2 (%3 bytes)").arg(remote, local).arg(QFileInfo(local).size())
                    : QString("Pull failed: %1").arg(out));
    return ok;
}

bool AdbManager::shell(const QString& cmd, QString* out) {
    QString result = run_sync({"shell", cmd}, 10000);
    if (out) *out = result;
    return !result.isNull();
}

void AdbManager::launch_scrcpy(const QString& package) {
    QString pkg = package.isEmpty() ? "net.kiwi.launcher" : package;

    // Launch scrcpy detached
    QProcess* scrcpy = new QProcess(this);
    scrcpy->setProgram("scrcpy");
    QStringList scrcpy_args;
    if (!m_serial.isEmpty()) {
        scrcpy_args << "-s" << m_serial;
    }
    scrcpy->setArguments(scrcpy_args);
    bool scrcpy_ok = scrcpy->startDetached();
    if (scrcpy_ok) {
        emit logLine("scrcpy phone mirror launched.");
    } else {
        emit logLine("Notice: system scrcpy not found or failed to start.");
    }

    // Launch Kiwi Launcher via monkey
    QProcess* monkey = new QProcess(this);
    monkey->setProgram(m_adb_path);
    QStringList monkey_args;
    if (!m_serial.isEmpty()) monkey_args << "-s" << m_serial;
    monkey_args << "shell" << "monkey" << "-p" << pkg << "-c" << "android.intent.category.LAUNCHER" << "1";
    monkey->setArguments(monkey_args);
    monkey->startDetached();

    emit logLine(QString("Launching %1 on device...").arg(pkg));
    emit logLine("Mod launcher started on device. Select mod on phone.");
}

bool AdbManager::is_launcher_installed() {
    QString out;
    shell("pm list packages net.kiwi.launcher", &out);
    return out.contains("net.kiwi.launcher");
}
