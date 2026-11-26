#pragma once
// ============================================================================
// console_panel.h — Studio Console and ADB Logcat Panel
// ============================================================================

#include <QWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QCheckBox>
#include <QProcess>

class ConsolePanel : public QWidget {
    Q_OBJECT

public:
    explicit ConsolePanel(QWidget* parent = nullptr);
    ~ConsolePanel() override;

    void append_line(const QString& text, const QString& level = "info");
    void clear_log();

public slots:
    void pull_crash_log();
    void start_logcat();
    void stop_logcat();

private slots:
    void on_mode_changed(int index);
    void on_filter_changed(int index);
    void on_copy();
    void on_logcat_output();

private:
    struct LogEntry {
        QString text;
        QString level; // "info", "success", "warning", "error"
    };

    void redraw();
    QString entry_html(const LogEntry& e) const;

    QPlainTextEdit* m_output       = nullptr;
    QComboBox*      m_mode_combo   = nullptr; // "Studio Console" vs "Device Logcat"
    QComboBox*      m_filter       = nullptr;
    QPushButton*    m_clear_btn    = nullptr;
    QPushButton*    m_copy_btn     = nullptr;
    QPushButton*    m_crash_btn    = nullptr;
    QCheckBox*      m_autoscroll   = nullptr;
    QLabel*         m_status       = nullptr;

    QList<LogEntry> m_studio_entries;
    QList<LogEntry> m_logcat_entries;
    QString         m_filter_level;
    bool            m_is_logcat_mode = false;
    QProcess*       m_logcat_proc   = nullptr;
};
