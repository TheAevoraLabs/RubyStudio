// ============================================================================
// project_structure_dialog.cpp — Project Structure & Mod Settings Dialog (Ctrl+Shift+S)
// ============================================================================

#include "project_structure_dialog.h"
#include "delete_mod_dialog.h"
#include "studio_theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QDir>
#include <QMessageBox>

ProjectStructureDialog::ProjectStructureDialog(QWidget* parent)
    : QDialog(parent)
{
    setup_ui();
}

void ProjectStructureDialog::setup_ui() {
    setWindowTitle("Project Structure");
    setFixedSize(540, 560);
    setStyleSheet(
        "QDialog { "
        "  background-color: #0D1117; "
        "  color: #F0F6FC; "
        "}"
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
        "QLineEdit, QTextEdit { "
        "  background-color: #0C1018; "
        "  color: #F0F6FC; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 4px; "
        "  padding: 6px 8px; "
        "  font-size: 12px; "
        "}"
        "QLineEdit:focus, QTextEdit:focus { "
        "  border: 1px solid #E94560; "
        "}"
    );

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    // Title / Header
    auto* header = new QHBoxLayout;
    auto* title = new QLabel("PROJECT STRUCTURE");
    title->setStyleSheet("font-size: 14px; font-weight: 800; letter-spacing: 1px; color: #F0F6FC;");
    header->addWidget(title);
    header->addStretch();
    root->addLayout(header);

    // Group 1: Mod Identity
    auto* grp_id = new QGroupBox("Mod Metadata (properties.toml)", this);
    auto* form = new QFormLayout(grp_id);
    form->setContentsMargins(10, 14, 10, 10);
    form->setSpacing(8);

    m_id_edit = new QLineEdit(grp_id);
    m_id_edit->setReadOnly(true);
    m_id_edit->setStyleSheet("background-color: #161D2A; color: #8B949E; border: 1px solid #1F2838;");
    form->addRow("Mod ID:", m_id_edit);

    m_name_edit = new QLineEdit(grp_id);
    m_name_edit->setPlaceholderText("Display name of your mod");
    form->addRow("Mod Name:", m_name_edit);

    m_version_edit = new QLineEdit(grp_id);
    m_version_edit->setPlaceholderText("1.0");
    form->addRow("Version:", m_version_edit);

    m_author_edit = new QLineEdit(grp_id);
    m_author_edit->setPlaceholderText("Author name");
    form->addRow("Author:", m_author_edit);

    root->addWidget(grp_id);

    // Group 2: Mod Icon
    auto* grp_icon = new QGroupBox("Mod Icon (icon.png)", this);
    auto* icon_layout = new QHBoxLayout(grp_icon);
    icon_layout->setContentsMargins(10, 14, 10, 10);
    icon_layout->setSpacing(14);

    m_icon_preview = new QLabel(grp_icon);
    m_icon_preview->setFixedSize(72, 72);
    m_icon_preview->setStyleSheet("background: #0C1018; border: 1px solid #1F2838; border-radius: 6px;");
    m_icon_preview->setAlignment(Qt::AlignCenter);
    icon_layout->addWidget(m_icon_preview);

    auto* icon_btn_box = new QVBoxLayout;
    auto* btn_browse = new QPushButton(" Change Icon…", grp_icon);
    btn_browse->setIcon(StudioTheme::fa_icon("\xef\x80\xbe", QColor(0xF0, 0xF6, 0xFC), 12));
    btn_browse->setFixedHeight(28);
    connect(btn_browse, &QPushButton::clicked, this, &ProjectStructureDialog::on_browse_icon);
    icon_btn_box->addWidget(btn_browse);

    auto* btn_reset = new QPushButton(" Reset to Default", grp_icon);
    btn_reset->setFixedHeight(28);
    connect(btn_reset, &QPushButton::clicked, this, &ProjectStructureDialog::on_reset_icon);
    icon_btn_box->addWidget(btn_reset);

    icon_layout->addLayout(icon_btn_box);
    icon_layout->addStretch();
    root->addWidget(grp_icon);

    // Group 3: Description
    auto* grp_desc = new QGroupBox("Description (Supports Custom Markdown)", this);
    auto* desc_layout = new QVBoxLayout(grp_desc);
    desc_layout->setContentsMargins(10, 14, 10, 10);

    m_desc_edit = new QTextEdit(grp_desc);
    m_desc_edit->setPlaceholderText("Write description for the Kiwi Launcher…");
    m_desc_edit->setMinimumHeight(80);
    desc_layout->addWidget(m_desc_edit);
    root->addWidget(grp_desc);

    // Status label
    m_status_label = new QLabel("", this);
    m_status_label->setStyleSheet("font-size: 11px; color: #22C55E;");
    root->addWidget(m_status_label);

    // Buttons
    auto* btn_box = new QHBoxLayout;

    auto* btn_delete = new QPushButton(" Delete Mod…", this);
    btn_delete->setIcon(StudioTheme::fa_icon("\xef\x8b\xad", QColor(0xFF, 0x6B, 0x6B), 12));
    btn_delete->setFixedHeight(32);
    btn_delete->setStyleSheet(
        "QPushButton { "
        "  background: #2D151B; color: #FF6B6B; border: 1px solid #5A202A; border-radius: 6px; padding: 6px 14px; font-weight: bold; font-size: 11px; "
        "} "
        "QPushButton:hover { "
        "  background: #4D1D26; color: #FFA0A0; border-color: #8C2C3C; "
        "}"
    );
    connect(btn_delete, &QPushButton::clicked, this, &ProjectStructureDialog::on_delete_clicked);
    btn_box->addWidget(btn_delete);

    btn_box->addStretch();

    auto* btn_cancel = new QPushButton("Cancel", this);
    btn_cancel->setFixedHeight(32);
    connect(btn_cancel, &QPushButton::clicked, this, &QDialog::reject);
    btn_box->addWidget(btn_cancel);

    auto* btn_save = new QPushButton(" Apply & Push to Device", this);
    btn_save->setIcon(StudioTheme::fa_icon("\xef\x80\x8c", QColor(0xFF, 0xFF, 0xFF), 12));
    btn_save->setFixedHeight(32);
    btn_save->setStyleSheet(
        "QPushButton { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "  color: #FFFFFF; font-weight: bold; border: none; border-radius: 6px; padding: 6px 16px; "
        "}"
        "QPushButton:hover { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); "
        "}"
    );
    connect(btn_save, &QPushButton::clicked, this, &ProjectStructureDialog::on_save_clicked);
    btn_box->addWidget(btn_save);

    root->addLayout(btn_box);
}

void ProjectStructureDialog::load_project(const ModProject& project) {
    m_project = project;
    m_icon_changed = false;
    m_icon_path.clear();

    m_id_edit->setText(project.id);
    m_name_edit->setText(project.name);
    m_version_edit->setText(project.version.isEmpty() ? "1.0" : project.version);
    m_author_edit->setText(project.author);
    m_desc_edit->setPlainText(project.description);

    QString icon_file = project.local_path + "icon.png";
    if (QFile::exists(icon_file)) {
        QPixmap pm(icon_file);
        if (!pm.isNull()) {
            m_icon_preview->setPixmap(pm.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            m_icon_preview->setPixmap(StudioTheme::app_logo(64));
        }
    } else {
        m_icon_preview->setPixmap(StudioTheme::app_logo(64));
    }
}

void ProjectStructureDialog::on_browse_icon() {
    QString path = QFileDialog::getOpenFileName(
        this, "Select Icon Image", QDir::homePath(),
        "Images (*.png *.jpg *.jpeg *.bmp *.svg)"
    );
    if (path.isEmpty()) return;

    QPixmap pm(path);
    if (!pm.isNull()) {
        m_icon_path = path;
        m_icon_changed = true;
        m_icon_preview->setPixmap(pm.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void ProjectStructureDialog::on_reset_icon() {
    m_icon_path.clear();
    m_icon_changed = true;
    m_icon_preview->setPixmap(StudioTheme::app_logo(64));
}

void ProjectStructureDialog::on_save_clicked() {
    QString name = m_name_edit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Mod Name cannot be empty.");
        return;
    }

    m_project.name = name;
    m_project.version = m_version_edit->text().trimmed();
    if (m_project.version.isEmpty()) m_project.version = "1.0";
    m_project.author = m_author_edit->text().trimmed();
    m_project.description = m_desc_edit->toPlainText().trimmed();

    // Handle icon update
    if (m_icon_changed) {
        QString dest_icon = m_project.local_path + "icon.png";
        if (!m_icon_path.isEmpty() && QFile::exists(m_icon_path)) {
            QPixmap pm(m_icon_path);
            if (!pm.isNull()) {
                QPixmap scaled = pm.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                scaled.save(dest_icon, "PNG");
            }
        } else {
            // Default app logo icon
            QPixmap logo = StudioTheme::app_logo(256);
            logo.save(dest_icon, "PNG");
        }
    }

    bool ok = ProjectManager::instance().update_project_metadata(m_project);
    if (ok) {
        emit projectUpdated(m_project);
        accept();
    } else {
        QMessageBox::critical(this, "Save Error", "Failed to write properties.toml.");
    }
}

void ProjectStructureDialog::on_delete_clicked() {
    DeleteModDialog dlg(this);
    dlg.set_selected_mod(m_project.id);
    if (dlg.exec() == QDialog::Accepted) {
        emit projectDeleted(m_project.id);
        reject();
    }
}
