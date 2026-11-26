// ============================================================================
// delete_mod_dialog.cpp — Delete Mod Project Dialog (PC + Android /Android/data)
// ============================================================================

#include "delete_mod_dialog.h"
#include "studio_theme.h"
#include "adb/adb_manager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>

DeleteModDialog::DeleteModDialog(QWidget* parent)
    : QDialog(parent)
{
    setup_ui();
    refresh_mod_list();
}

void DeleteModDialog::setup_ui() {
    setWindowTitle("Delete Mod Project");
    setFixedSize(540, 520);
    setStyleSheet(
        "QDialog { background-color: #0D1117; color: #F0F6FC; }"
        "QGroupBox { "
        "  background-color: #101520; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 6px; "
        "  margin-top: 14px; "
        "  padding: 12px; "
        "  font-weight: bold; "
        "  font-size: 11px; "
        "}"
        "QGroupBox::title { "
        "  subcontrol-origin: margin; "
        "  subcontrol-position: top left; "
        "  left: 10px; "
        "  top: 2px; "
        "  color: #8B949E; "
        "  font-size: 10px; "
        "  text-transform: uppercase; "
        "  letter-spacing: 0.8px; "
        "}"
        "QComboBox { "
        "  background-color: #0C1018; "
        "  color: #F0F6FC; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 4px; "
        "  padding: 6px 10px; "
        "  font-size: 12px; "
        "}"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { "
        "  background-color: #101520; "
        "  color: #F0F6FC; "
        "  selection-background-color: #E94560; "
        "  selection-color: #FFFFFF; "
        "  border: 1px solid #1F2838; "
        "}"
        "QCheckBox { "
        "  color: #F0F6FC; "
        "  font-size: 12px; "
        "  spacing: 8px; "
        "}"
        "QCheckBox::indicator { "
        "  width: 16px; height: 16px; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 3px; "
        "  background: #0C1018; "
        "}"
        "QCheckBox::indicator:checked { "
        "  background: #E94560; "
        "  border-color: #FF5778; "
        "}"
    );

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(14);

    // Title / Header
    auto* header = new QHBoxLayout;
    auto* title_icon = new QLabel(this);
    title_icon->setPixmap(StudioTheme::fa_icon("\xef\x8b\xad", QColor(0xE9, 0x45, 0x60), 16).pixmap(20, 20));
    header->addWidget(title_icon);

    auto* title = new QLabel("DELETE MOD PROJECT", this);
    title->setStyleSheet("font-size: 14px; font-weight: 800; letter-spacing: 1px; color: #F0F6FC;");
    header->addWidget(title);
    header->addStretch();
    root->addLayout(header);

    // Mod Selector
    auto* grp_select = new QGroupBox("Select Mod to Delete", this);
    auto* select_layout = new QVBoxLayout(grp_select);
    select_layout->setContentsMargins(10, 14, 10, 10);

    m_combo_mods = new QComboBox(grp_select);
    connect(m_combo_mods, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DeleteModDialog::on_mod_selected);
    select_layout->addWidget(m_combo_mods);
    root->addWidget(grp_select);

    // Mod Details
    auto* grp_info = new QGroupBox("Mod Information & Storage", this);
    auto* form = new QFormLayout(grp_info);
    form->setContentsMargins(10, 14, 10, 10);
    form->setSpacing(8);

    m_lbl_name = new QLabel(grp_info);
    m_lbl_name->setStyleSheet("color: #F0F6FC; font-weight: bold;");
    form->addRow("Mod Name:", m_lbl_name);

    m_lbl_id = new QLabel(grp_info);
    m_lbl_id->setStyleSheet("color: #8B949E; font-family: monospace;");
    form->addRow("Mod ID:", m_lbl_id);

    m_lbl_local_path = new QLabel(grp_info);
    m_lbl_local_path->setStyleSheet("color: #8B949E; font-family: monospace; font-size: 11px;");
    m_lbl_local_path->setWordWrap(true);
    form->addRow("PC Location:", m_lbl_local_path);

    m_lbl_device_path = new QLabel(grp_info);
    m_lbl_device_path->setStyleSheet("color: #8B949E; font-family: monospace; font-size: 11px;");
    m_lbl_device_path->setWordWrap(true);
    form->addRow("Android Location:", m_lbl_device_path);

    m_lbl_device_state = new QLabel(grp_info);
    m_lbl_device_state->setStyleSheet("color: #00D26A; font-size: 11px; font-weight: bold;");
    form->addRow("Device Status:", m_lbl_device_state);

    root->addWidget(grp_info);

    // Deletion Options
    auto* grp_opts = new QGroupBox("Deletion Targets", this);
    auto* opts_layout = new QVBoxLayout(grp_opts);
    opts_layout->setContentsMargins(10, 14, 10, 10);
    opts_layout->setSpacing(8);

    m_chk_delete_local = new QCheckBox("Delete from local PC disk", grp_opts);
    m_chk_delete_local->setChecked(true);
    opts_layout->addWidget(m_chk_delete_local);

    m_chk_delete_device = new QCheckBox("Delete from Android device (/sdcard/Android/data/net.kiwi.launcher/files/mods/)", grp_opts);
    m_chk_delete_device->setChecked(true);
    opts_layout->addWidget(m_chk_delete_device);

    m_chk_preserve_saves = new QCheckBox("Preserve player saves and data on device (recommended)", grp_opts);
    m_chk_preserve_saves->setChecked(true);
    m_chk_preserve_saves->setStyleSheet("color: #8B949E; margin-left: 20px; font-size: 11px;");
    opts_layout->addWidget(m_chk_preserve_saves);

    connect(m_chk_delete_device, &QCheckBox::toggled, m_chk_preserve_saves, &QCheckBox::setEnabled);

    root->addWidget(grp_opts);

    // Warning
    auto* warn_box = new QHBoxLayout;
    auto* warn_icon = new QLabel(this);
    warn_icon->setPixmap(StudioTheme::fa_icon("\xef\x81\xb1", QColor(0xE9, 0x45, 0x60), 12).pixmap(16, 16));
    warn_box->addWidget(warn_icon);
    auto* warn_lbl = new QLabel("Permanently removes the selected mod files. This cannot be undone.", this);
    warn_lbl->setStyleSheet("color: #E94560; font-size: 11px; font-weight: bold;");
    warn_box->addWidget(warn_lbl);
    warn_box->addStretch();
    root->addLayout(warn_box);

    // Buttons
    auto* btn_box = new QHBoxLayout;
    btn_box->addStretch();

    auto* btn_cancel = new QPushButton("Cancel", this);
    btn_cancel->setFixedHeight(32);
    btn_cancel->setStyleSheet(
        "QPushButton { background: #161D2A; color: #C9D1D9; border: 1px solid #1F2838; border-radius: 6px; padding: 6px 16px; } "
        "QPushButton:hover { background: #1F2838; }"
    );
    connect(btn_cancel, &QPushButton::clicked, this, &QDialog::reject);
    btn_box->addWidget(btn_cancel);

    m_btn_delete = new QPushButton(" Delete Mod Project", this);
    m_btn_delete->setIcon(StudioTheme::fa_icon("\xef\x8b\xad", QColor(0xFF, 0xFF, 0xFF), 12));
    m_btn_delete->setFixedHeight(32);
    m_btn_delete->setStyleSheet(
        "QPushButton { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "  color: #FFFFFF; font-weight: bold; border: none; border-radius: 6px; padding: 6px 18px; "
        "} "
        "QPushButton:hover { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); "
        "}"
    );
    connect(m_btn_delete, &QPushButton::clicked, this, &DeleteModDialog::on_delete_clicked);
    btn_box->addWidget(m_btn_delete);

    root->addLayout(btn_box);
}

void DeleteModDialog::refresh_mod_list() {
    m_items.clear();
    m_combo_mods->clear();

    QMap<QString, ModItem> map;

    // 1. Gather all PC mods
    auto recents = ProjectManager::instance().list_recent_projects();
    for (const auto& p : recents) {
        ModItem item;
        item.id = p.id;
        item.name = p.name.isEmpty() ? p.id : p.name;
        item.version = p.version;
        item.local_path = p.local_path;
        item.exists_on_pc = true;
        map[p.id] = item;
    }

    // Scan projects_base_dir
    QString base = ProjectManager::instance().projects_base_dir();
    QDir bdir(base);
    for (const QString& sub : bdir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!map.contains(sub)) {
            QString p = base + "/" + sub;
            ModItem item;
            item.id = sub;
            item.name = sub;
            item.local_path = p;
            item.exists_on_pc = true;
            map[sub] = item;
        }
    }

    // 2. Gather all device mods
    QStringList dev_mods = ProjectManager::instance().list_device_mod_ids();
    for (const QString& d_id : dev_mods) {
        if (map.contains(d_id)) {
            map[d_id].exists_on_device = true;
        } else {
            ModItem item;
            item.id = d_id;
            item.name = d_id;
            item.exists_on_pc = false;
            item.exists_on_device = true;
            map[d_id] = item;
        }
    }

    // Sort and fill
    for (auto it = map.begin(); it != map.end(); ++it) {
        m_items.append(it.value());
    }

    for (const auto& item : m_items) {
        QString tag;
        if (item.exists_on_pc && item.exists_on_device) tag = " [PC + Device]";
        else if (item.exists_on_pc) tag = " [PC Only]";
        else tag = " [Device Only]";

        m_combo_mods->addItem(QString("%1 (%2)%3").arg(item.name, item.id, tag));
    }

    // Default select active project if available
    if (ProjectManager::instance().has_project()) {
        set_selected_mod(ProjectManager::instance().current_project().id);
    } else if (!m_items.isEmpty()) {
        on_mod_selected(0);
    }
}

void DeleteModDialog::set_selected_mod(const QString& mod_id_or_path) {
    QString target_id = ProjectManager::instance().sanitize_id(mod_id_or_path);
    if (QDir(mod_id_or_path).exists()) {
        target_id = QFileInfo(QDir::cleanPath(mod_id_or_path)).fileName();
    }
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].id == target_id || m_items[i].local_path == mod_id_or_path) {
            m_combo_mods->setCurrentIndex(i);
            on_mod_selected(i);
            return;
        }
    }
}

void DeleteModDialog::on_mod_selected(int index) {
    if (index < 0 || index >= m_items.size()) {
        m_btn_delete->setEnabled(false);
        return;
    }
    m_btn_delete->setEnabled(true);
    update_info_display(m_items[index]);
}

void DeleteModDialog::update_info_display(const ModItem& item) {
    m_lbl_name->setText(item.name);
    m_lbl_id->setText(item.id);

    if (item.exists_on_pc) {
        m_lbl_local_path->setText(item.local_path);
        m_chk_delete_local->setEnabled(true);
        m_chk_delete_local->setChecked(true);
    } else {
        m_lbl_local_path->setText("<Not installed on PC>");
        m_chk_delete_local->setEnabled(false);
        m_chk_delete_local->setChecked(false);
    }

    QString dev_target = ProjectManager::instance().device_mod_path(item.id);
    m_lbl_device_path->setText(dev_target);

    bool dev_connected = AdbManager::instance().is_device_connected();
    if (dev_connected) {
        if (item.exists_on_device) {
            m_lbl_device_state->setText("Connected (Mod present on device)");
            m_lbl_device_state->setStyleSheet("color: #00D26A; font-weight: bold; font-size: 11px;");
            m_chk_delete_device->setEnabled(true);
            m_chk_delete_device->setChecked(true);
            m_chk_preserve_saves->setEnabled(true);
        } else {
            m_lbl_device_state->setText("Connected (Mod not present on device)");
            m_lbl_device_state->setStyleSheet("color: #8B949E; font-size: 11px;");
            m_chk_delete_device->setEnabled(false);
            m_chk_delete_device->setChecked(false);
            m_chk_preserve_saves->setEnabled(false);
        }
    } else {
        m_lbl_device_state->setText("Device Disconnected");
        m_lbl_device_state->setStyleSheet("color: #F85149; font-weight: bold; font-size: 11px;");
        m_chk_delete_device->setEnabled(false);
        m_chk_delete_device->setChecked(false);
        m_chk_preserve_saves->setEnabled(false);
    }
}

void DeleteModDialog::on_delete_clicked() {
    int idx = m_combo_mods->currentIndex();
    if (idx < 0 || idx >= m_items.size()) return;
    const ModItem item = m_items[idx];

    const bool del_local = m_chk_delete_local->isChecked() && m_chk_delete_local->isEnabled();
    const bool del_device = m_chk_delete_device->isChecked() && m_chk_delete_device->isEnabled();
    const bool preserve_saves = m_chk_preserve_saves->isChecked();

    if (!del_local && !del_device) {
        QMessageBox::warning(this, "No Targets Selected", "Please select at least one deletion target (PC or Android device).");
        return;
    }

    QString msg = QString("Are you sure you want to permanently delete mod '%1' (%2)?\n\n").arg(item.name, item.id);
    if (del_local) msg += "• Local PC project files will be deleted.\n";
    if (del_device) {
        if (preserve_saves) {
            msg += "• Mod files on Android device will be deleted (/Android/data/net.kiwi.launcher/files/mods/),\n  preserving your saves and player data.\n";
        } else {
            msg += "• Entire mod folder on Android device will be deleted (/Android/data/net.kiwi.launcher/files/mods/).\n";
        }
    }

    auto reply = QMessageBox::question(
        this, "Confirm Mod Deletion",
        msg,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (reply != QMessageBox::Yes) return;

    QString err;
    bool ok = ProjectManager::instance().delete_mod(item.id, del_local, del_device, preserve_saves, &err);
    if (!ok) {
        QMessageBox::critical(this, "Deletion Error", QString("Failed to delete mod: %1").arg(err));
        return;
    }

    emit modDeleted(item.id);
    accept();
}
