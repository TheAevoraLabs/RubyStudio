// ============================================================================
// console_panel.cpp — Studio Console and ADB Logcat Panel
// ============================================================================

#include "console_panel.h"
#include "studio/studio_theme.h"
#include "adb/adb_manager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QClipboard>
#include <QApplication>
#include <QScrollBar>
#include <QDateTime>
#include <QFile>
#include <QDir>
#include <QMessageBox>

ConsolePanel::ConsolePanel(QWidget* parent) : QWidget(parent) {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    // Toolbar header
    auto* header = new QWidget;
    header->setFixedHeight(36);
    header->setStyleSheet("background: #2B2D30; border-bottom: 1px solid #4D5061;");
    auto* hl = new QHBoxLayout(header);
    hl->setContentsMargins(8, 0, 8, 0);
    hl->setSpacing(8);

    m_mode_combo = new QComboBox;
    m_mode_combo->addItem("Studio Console");
    m_mode_combo->addItem("Device Logcat");
    m_mode_combo->setStyleSheet(
        "QComboBox { background: #1E1F22; color: #BCBEC4; border: 1px solid #4D5061; border-radius: 3px; padding: 2px 6px; font-size: 11px; }"
    );
    connect(m_mode_combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ConsolePanel::on_mode_changed);
    hl->addWidget(m_mode_combo);

    hl->addSpacing(8);

    m_filter = new QComboBox;
    m_filter->addItems({"All Levels", "Info", "Success", "Warning", "Error"});
    m_filter->setStyleSheet(
        "QComboBox { background: #1E1F22; color: #BCBEC4; border: 1px solid #4D5061; border-radius: 3px; padding: 2px 6px; font-size: 11px; }"
    );
    connect(m_filter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ConsolePanel::on_filter_changed);
    hl->addWidget(m_filter);

    m_autoscroll = new QCheckBox("Auto-scroll");
    m_autoscroll->setChecked(true);
    m_autoscroll->setStyleSheet("color: #6E7681; font-size: 11px;");
    hl->addWidget(m_autoscroll);

    hl->addStretch();

    m_crash_btn = new QPushButton("Pull Crash Log");
    m_crash_btn->setToolTip("Fetch last native crash log from device (/sdcard/.../logs/last_crash.log)");
    m_crash_btn->setIcon(StudioTheme::fa_icon("\xef\x86\x88", QColor(0xE0, 0x6C, 0x75), 13));
    m_crash_btn->setStyleSheet(
        "QPushButton { background: #3C3F41; color: #BCBEC4; border: 1px solid #4D5061; border-radius: 3px; padding: 3px 8px; font-size: 11px; }"
        "QPushButton:hover { background: #4D5061; }"
    );
    connect(m_crash_btn, &QPushButton::clicked, this, &ConsolePanel::pull_crash_log);
    hl->addWidget(m_crash_btn);

    m_copy_btn = new QPushButton("Copy");
    m_copy_btn->setIcon(StudioTheme::fa_icon("\xef\x83\x85", QColor(0xBC, 0xBE, 0xC4), 13));
    m_copy_btn->setStyleSheet(
        "QPushButton { background: #3C3F41; color: #BCBEC4; border: 1px solid #4D5061; border-radius: 3px; padding: 3px 8px; font-size: 11px; }"
        "QPushButton:hover { background: #4D5061; }"
    );
    connect(m_copy_btn, &QPushButton::clicked, this, &ConsolePanel::on_copy);
    hl->addWidget(m_copy_btn);

    m_clear_btn = new QPushButton("Clear");
    m_clear_btn->setIcon(StudioTheme::fa_icon("\xef\x87\xb8", QColor(0xBC, 0xBE, 0xC4), 13));
    m_clear_btn->setStyleSheet(
        "QPushButton { background: #3C3F41; color: #BCBEC4; border: 1px solid #4D5061; border-radius: 3px; padding: 3px 8px; font-size: 11px; }"
        "QPushButton:hover { background: #4D5061; }"
    );
    connect(m_clear_btn, &QPushButton::clicked, this, &ConsolePanel::clear_log);
    hl->addWidget(m_clear_btn);

    root_layout->addWidget(header);

    // Monospace output text edit
    m_output = new QPlainTextEdit;
    m_output->setReadOnly(true);
    QFont monoFont("Monospace");
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPointSize(10);
    m_output->setFont(monoFont);
    m_output->setStyleSheet(
        "QPlainTextEdit { background: #080B10; color: #F0F6FC; border: none; padding: 6px; selection-background-color: #E94560; }"
    );
    root_layout->addWidget(m_output, 1);

    // Listen to AdbManager log lines
    connect(&AdbManager::instance(), &AdbManager::logLine, this, [this](const QString& line) {
        QString level = "info";
        if (line.contains("failed", Qt::CaseInsensitive) || line.contains("error", Qt::CaseInsensitive))
            level = "error";
        else if (line.contains("connected", Qt::CaseInsensitive) || line.contains("pushed", Qt::CaseInsensitive))
            level = "success";
        else if (line.contains("warn", Qt::CaseInsensitive))
            level = "warning";
        append_line(line, level);
    });

    append_line("Swordigo Studio Console initialized.", "info");
}

ConsolePanel::~ConsolePanel() {
    stop_logcat();
}

QString ConsolePanel::entry_html(const LogEntry& e) const {
    QString color = "#8B949E"; // slate for default
    if (e.level == "info") color = "#00D2FF"; // cyan neon
    else if (e.level == "success") color = "#22C55E"; // emerald green
    else if (e.level == "warning") color = "#F59E0B"; // amber gold
    else if (e.level == "error") color = "#EF4444"; // red danger

    QString safe = e.text.toHtmlEscaped();
    return QString("<span style=\"color: %1;\">%2</span><br>").arg(color, safe);
}

void ConsolePanel::append_line(const QString& text, const QString& level) {
    LogEntry e{text, level};
    if (m_is_logcat_mode) {
        m_logcat_entries.append(e);
        if (m_logcat_entries.size() > 5000) m_logcat_entries.removeFirst();
    } else {
        m_studio_entries.append(e);
        if (m_studio_entries.size() > 5000) m_studio_entries.removeFirst();
    }

    if (m_filter_level.isEmpty() || m_filter_level == "all" || level == m_filter_level) {
        m_output->appendHtml(entry_html(e));
        if (m_autoscroll->isChecked()) {
            m_output->verticalScrollBar()->setValue(m_output->verticalScrollBar()->maximum());
        }
    }
}

void ConsolePanel::clear_log() {
    if (m_is_logcat_mode) {
        m_logcat_entries.clear();
    } else {
        m_studio_entries.clear();
    }
    m_output->clear();
}

void ConsolePanel::on_copy() {
    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setText(m_output->toPlainText());
}

void ConsolePanel::on_filter_changed(int index) {
    switch (index) {
        case 1: m_filter_level = "info"; break;
        case 2: m_filter_level = "success"; break;
        case 3: m_filter_level = "warning"; break;
        case 4: m_filter_level = "error"; break;
        default: m_filter_level.clear(); break;
    }
    redraw();
}

void ConsolePanel::on_mode_changed(int index) {
    m_is_logcat_mode = (index == 1);
    if (m_is_logcat_mode) {
        start_logcat();
    } else {
        stop_logcat();
    }
    redraw();
}

void ConsolePanel::redraw() {
    m_output->clear();
    const auto& list = m_is_logcat_mode ? m_logcat_entries : m_studio_entries;
    QString html;
    for (const auto& e : list) {
        if (m_filter_level.isEmpty() || m_filter_level == "all" || e.level == m_filter_level) {
            html += entry_html(e);
        }
    }
    m_output->document()->setHtml(html);
    if (m_autoscroll->isChecked()) {
        m_output->verticalScrollBar()->setValue(m_output->verticalScrollBar()->maximum());
    }
}

void ConsolePanel::start_logcat() {
    if (m_logcat_proc) return;
    if (!AdbManager::instance().is_device_connected()) {
        append_line("Logcat: No ADB device connected.", "warning");
        return;
    }

    m_logcat_proc = new QProcess(this);
    QString adb = "adb";
    QString serial = AdbManager::instance().device_serial();
    QStringList args;
    if (!serial.isEmpty()) args << "-s" << serial;
    args << "logcat" << "-v" << "time"
         << "Launcher:V" << "AppLog:V" << "Mod:V" << "net.kiwi.launcher:V"
         << "LauncherMLUtils:V" << "LauncherJava:V" << "ProgramState:V" << "PathParser:V"
         << "Swordigo:V" << "*:S";

    m_logcat_proc->setProgram(adb);
    m_logcat_proc->setArguments(args);
    connect(m_logcat_proc, &QProcess::readyReadStandardOutput, this, &ConsolePanel::on_logcat_output);
    connect(m_logcat_proc, &QProcess::readyReadStandardError, this, &ConsolePanel::on_logcat_output);

    m_logcat_proc->start();
    append_line("--- Starting Device Logcat (Kiwi Launcher & Swordigo) ---", "info");
}

void ConsolePanel::stop_logcat() {
    if (m_logcat_proc) {
        m_logcat_proc->kill();
        m_logcat_proc->waitForFinished(1000);
        delete m_logcat_proc;
        m_logcat_proc = nullptr;
    }
}

void ConsolePanel::on_logcat_output() {
    if (!m_logcat_proc) return;
    QByteArray data = m_logcat_proc->readAllStandardOutput();
    if (data.isEmpty()) data = m_logcat_proc->readAllStandardError();

    QString text = QString::fromLocal8Bit(data);
    for (const QString& line : text.split('\n')) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;
        QString level = "info";
        if (trimmed.contains(" E/") || trimmed.contains(" F/")) level = "error";
        else if (trimmed.contains(" W/")) level = "warning";
        else if (trimmed.contains(" I/")) level = "info";
        append_line(trimmed, level);
    }
}

void ConsolePanel::pull_crash_log() {
    if (!AdbManager::instance().is_device_connected()) {
        append_line("Cannot pull crash log: No ADB device connected.", "error");
        return;
    }

    QString local_dir = QDir::homePath() + "/SwordigoStudio/crash_logs";
    QDir().mkpath(local_dir);
    QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString local_dest = QString("%1/crash_%2.log").arg(local_dir, stamp);

    // Primary crash log location from AppLog.java:
    // /sdcard/Android/data/net.kiwi.launcher/files/logs/last_crash.log
    QString remote_path = "/sdcard/Android/data/net.kiwi.launcher/files/logs/last_crash.log";
    bool ok = AdbManager::instance().pull_file(remote_path, local_dest);

    if (!ok) {
        // Fallback: /sdcard/Android/data/net.kiwi.launcher/files/last_crash.log
        remote_path = "/sdcard/Android/data/net.kiwi.launcher/files/last_crash.log";
        ok = AdbManager::instance().pull_file(remote_path, local_dest);
    }

    if (ok && QFile::exists(local_dest)) {
        QFile f(local_dest);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(f.readAll());
            f.close();
            append_line(QString("=== Crash Log Pulled: %1 ===").arg(local_dest), "warning");
            for (const QString& l : content.split('\n')) {
                if (!l.trimmed().isEmpty()) append_line(l, "error");
            }
            append_line("=== End of Crash Log ===", "warning");
            return;
        }
    }

    append_line("No crash log found on device (device hasn't recorded a native crash log).", "info");
}
