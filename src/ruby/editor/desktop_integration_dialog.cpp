// ============================================================================
// desktop_integration_dialog.cpp — OS Desktop Entry & File Associations Settings
// ============================================================================

#include "ruby/editor/desktop_integration_dialog.h"
#include "platform/desktop_integration.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileInfo>

namespace ruby::editor {

DesktopIntegrationPanel::DesktopIntegrationPanel(QWidget* parent)
    : QWidget(parent)
{
    setup_ui();
    refresh_status();
}

void DesktopIntegrationPanel::setup_ui() {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(12);

    auto* group_entry = new QGroupBox(QStringLiteral("Desktop Entry & Application Launcher"), this);
    auto* entry_layout = new QVBoxLayout(group_entry);
    entry_layout->setSpacing(8);

    auto* status_row = new QHBoxLayout();

    m_status_label = new QLabel(group_entry);
    m_status_label->setProperty("role", "settingHeading");
    status_row->addWidget(m_status_label, 1);

    m_btn_install_entry = new QPushButton(QStringLiteral("Install / Update Desktop Entry"), group_entry);
    connect(m_btn_install_entry, &QPushButton::clicked, this, &DesktopIntegrationPanel::onInstallDesktopEntry);
    status_row->addWidget(m_btn_install_entry);

    m_btn_uninstall_entry = new QPushButton(QStringLiteral("Uninstall Entry"), group_entry);
    connect(m_btn_uninstall_entry, &QPushButton::clicked, this, &DesktopIntegrationPanel::onUninstallDesktopEntry);
    status_row->addWidget(m_btn_uninstall_entry);

    entry_layout->addLayout(status_row);

    auto* path_info = new QLabel(
        tr("Executable: %1").arg(platform::DesktopIntegration::get_executable_path()),
        group_entry);
    path_info->setTextFormat(Qt::PlainText);
    path_info->setWordWrap(true);
    path_info->setProperty("role", "muted");
    entry_layout->addWidget(path_info);

    root_layout->addWidget(group_entry);

    // ── Group 2: File Associations ───────────────────────────────────────────
    auto* group_assoc = new QGroupBox(QStringLiteral("Registered File Types"), this);
    auto* assoc_layout = new QVBoxLayout(group_assoc);
    assoc_layout->setSpacing(8);

    m_formats_table = new QTableWidget(group_assoc);
    m_formats_table->setColumnCount(5);
    m_formats_table->setHorizontalHeaderLabels({
        QStringLiteral("Enable"),
        QStringLiteral("Format"),
        QStringLiteral("Description"),
        QStringLiteral("Category"),
        QStringLiteral("System Status")
    });
    m_formats_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_formats_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_formats_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_formats_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_formats_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_formats_table->verticalHeader()->setVisible(false);
    m_formats_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_formats_table->setAlternatingRowColors(true);
    const auto formats = platform::DesktopIntegration::supported_formats();
    m_formats_table->setRowCount(static_cast<int>(formats.size()));

    for (int row = 0; row < static_cast<int>(formats.size()); ++row) {
        const auto& fmt = formats[row];

        auto* chk = new QCheckBox(m_formats_table);
        chk->setChecked(fmt.default_checked);
        m_format_checkboxes.append(chk);

        auto* chk_widget = new QWidget(m_formats_table);
        auto* chk_layout = new QHBoxLayout(chk_widget);
        chk_layout->setAlignment(Qt::AlignCenter);
        chk_layout->setContentsMargins(0, 0, 0, 0);
        chk_layout->addWidget(chk);
        m_formats_table->setCellWidget(row, 0, chk_widget);

        auto* ext_item = new QTableWidgetItem(QStringLiteral(".%1").arg(fmt.ext));
        ext_item->setTextAlignment(Qt::AlignCenter);
        ext_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        ext_item->setFont(QFont("Monospace", 9, QFont::Bold));
        m_formats_table->setItem(row, 1, ext_item);

        auto* desc_item = new QTableWidgetItem(fmt.description);
        desc_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_formats_table->setItem(row, 2, desc_item);

        auto* cat_item = new QTableWidgetItem(fmt.category);
        cat_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_formats_table->setItem(row, 3, cat_item);

        auto* status_item = new QTableWidgetItem();
        status_item->setTextAlignment(Qt::AlignCenter);
        status_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_formats_table->setItem(row, 4, status_item);
    }

    assoc_layout->addWidget(m_formats_table);

    // Table controls row
    auto* ctrl_row = new QHBoxLayout();
    auto* btn_all = new QPushButton(QStringLiteral("Select All"), group_assoc);
    connect(btn_all, &QPushButton::clicked, this, [this]() { onSelectAll(true); });
    ctrl_row->addWidget(btn_all);

    auto* btn_none = new QPushButton(QStringLiteral("Deselect All"), group_assoc);
    connect(btn_none, &QPushButton::clicked, this, [this]() { onSelectAll(false); });
    ctrl_row->addWidget(btn_none);

    ctrl_row->addStretch();

    auto* btn_register = new QPushButton(QStringLiteral("Register Selected Formats"), group_assoc);
    connect(btn_register, &QPushButton::clicked, this, &DesktopIntegrationPanel::onRegisterSelected);
    ctrl_row->addWidget(btn_register);

    auto* btn_unregister = new QPushButton(QStringLiteral("Unregister Selected"), group_assoc);
    connect(btn_unregister, &QPushButton::clicked, this, &DesktopIntegrationPanel::onUnregisterSelected);
    ctrl_row->addWidget(btn_unregister);

    assoc_layout->addLayout(ctrl_row);
    root_layout->addWidget(group_assoc);

    // ── Bottom status / dismiss ──────────────────────────────────────────────
    m_info_label = new QLabel(this);
    m_info_label->setProperty("role", "muted");
    m_info_label->setWordWrap(true);
    root_layout->addWidget(m_info_label);


}

void DesktopIntegrationPanel::refresh_status() {
    bool installed = platform::DesktopIntegration::is_desktop_entry_installed();
    if (installed) {
        m_status_label->setText(QStringLiteral("Desktop Entry: Installed and Active"));
        m_btn_install_entry->setText(QStringLiteral("Update Desktop Entry"));
        m_btn_uninstall_entry->setEnabled(true);
    } else {
        m_status_label->setText(QStringLiteral("Desktop Entry: Not Installed"));
        m_btn_install_entry->setText(QStringLiteral("Install Desktop Entry"));
        m_btn_uninstall_entry->setEnabled(false);
    }

    const auto formats = platform::DesktopIntegration::supported_formats();
    for (int row = 0; row < static_cast<int>(formats.size()); ++row) {
        const auto& fmt = formats[row];
        bool is_assoc = platform::DesktopIntegration::is_format_associated(fmt.ext);
        auto* status_item = m_formats_table->item(row, 4);
        if (status_item) {
            if (is_assoc) {
                status_item->setText(QStringLiteral("Associated"));
            } else {
                status_item->setText(QStringLiteral("Not Associated"));
            }
        }
    }
}

void DesktopIntegrationPanel::onInstallDesktopEntry() {
    QString err;
    if (platform::DesktopIntegration::install_desktop_entry(&err)) {
        m_info_label->setText(QStringLiteral("Successfully installed desktop entry and system MIME definitions."));
        refresh_status();
    } else {
        QMessageBox::warning(this, QStringLiteral("Installation Failed"),
                             QStringLiteral("Could not install desktop entry:\n%1").arg(err));
    }
}

void DesktopIntegrationPanel::onUninstallDesktopEntry() {
    QString err;
    if (platform::DesktopIntegration::uninstall_desktop_entry(&err)) {
        m_info_label->setText(QStringLiteral("Desktop entry and MIME registrations removed."));
        refresh_status();
    } else {
        QMessageBox::warning(this, QStringLiteral("Uninstall Failed"),
                             QStringLiteral("Could not remove desktop entry:\n%1").arg(err));
    }
}

void DesktopIntegrationPanel::onSelectAll(bool select) {
    for (auto* chk : m_format_checkboxes) {
        if (chk) chk->setChecked(select);
    }
}

void DesktopIntegrationPanel::onRegisterSelected() {
    const auto formats = platform::DesktopIntegration::supported_formats();
    QStringList to_register;
    for (int i = 0; i < m_format_checkboxes.size() && i < static_cast<int>(formats.size()); ++i) {
        if (m_format_checkboxes[i]->isChecked()) {
            to_register.append(formats[i].ext);
        }
    }

    if (to_register.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Nothing Selected"),
                                QStringLiteral("Please check at least one file format to associate."));
        return;
    }

    QString err;
    if (platform::DesktopIntegration::register_file_associations(to_register, &err)) {
        m_info_label->setText(
            QStringLiteral("Registered %1 file extension(s) with Ruby Studio.").arg(to_register.size()));
        refresh_status();
    } else {
        QMessageBox::warning(this, QStringLiteral("Registration Failed"),
                             QStringLiteral("Failed to register file associations:\n%1").arg(err));
    }
}

void DesktopIntegrationPanel::onUnregisterSelected() {
    const auto formats = platform::DesktopIntegration::supported_formats();
    QStringList to_unregister;
    for (int i = 0; i < m_format_checkboxes.size() && i < static_cast<int>(formats.size()); ++i) {
        if (m_format_checkboxes[i]->isChecked()) {
            to_unregister.append(formats[i].ext);
        }
    }

    if (to_unregister.isEmpty()) return;

    QString err;
    if (platform::DesktopIntegration::unregister_file_associations(to_unregister, &err)) {
        m_info_label->setText(
            QStringLiteral("Unregistered %1 file extension(s).").arg(to_unregister.size()));
        refresh_status();
    } else {
        QMessageBox::warning(this, QStringLiteral("Unregister Failed"),
                             QStringLiteral("Failed to unregister associations:\n%1").arg(err));
    }
}

} // namespace ruby::editor
