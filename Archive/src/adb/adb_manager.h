#pragma once
// ============================================================================
// adb_manager.h — ADB Device Communication Manager
// ============================================================================

#include <QObject>
#include <QString>
#include <QTimer>
#include <QProcess>
#include <QStringList>

class AdbManager : public QObject {
    Q_OBJECT

public:
    static AdbManager& instance();

    bool is_device_connected() const;
    QString device_serial() const;

    void start_device_poll();

    // Synchronous: runs adb, returns stdout
    QString run_sync(QStringList args, int timeout_ms = 5000);
    // Asynchronous: emits commandFinished when done
    void run_async(QStringList args);

    bool push_file(const QString& local, const QString& remote);
    bool pull_file(const QString& remote, const QString& local);
    bool shell(const QString& cmd, QString* out = nullptr);

    void launch_scrcpy(const QString& package = QString());

    bool is_launcher_installed();

signals:
    void deviceConnected(QString serial);
    void deviceDisconnected();
    void logLine(QString line);
    void commandFinished(QString cmd, int exitCode, QString output);

private:
    explicit AdbManager(QObject* parent = nullptr);

    void poll_devices();
    QString find_adb() const;

    QTimer* m_poll_timer = nullptr;
    bool    m_connected  = false;
    QString m_serial;
    QString m_adb_path;
};
