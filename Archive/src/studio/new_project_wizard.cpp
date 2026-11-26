// ============================================================================
// new_project_wizard.cpp — Multi-step new project wizard dialog
// ============================================================================

#include "new_project_wizard.h"
#include "adb/adb_manager.h"
#include "studio_theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QMessageBox>

NewProjectWizard::NewProjectWizard(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("New Mod Project");
    setMinimumSize(540, 500);
    setModal(true);

    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    // Title bar
    auto* title_bar = new QWidget;
    title_bar->setFixedHeight(52);
    title_bar->setStyleSheet("background: #101520; border-bottom: 1px solid #1F2838;");
    auto* tbl = new QHBoxLayout(title_bar);
    tbl->setContentsMargins(16, 0, 16, 0);

    QLabel* title_icon = new QLabel;
    title_icon->setPixmap(StudioTheme::app_logo(28));
    auto* title_text = new QLabel("NEW MOD PROJECT");
    title_text->setStyleSheet("font-size: 13px; font-weight: 800; letter-spacing: 0.8px; color: #F0F6FC;");
    tbl->addWidget(title_icon);
    tbl->addSpacing(8);
    tbl->addWidget(title_text);
    tbl->addStretch();

    root_layout->addWidget(title_bar);

    // Stacked pages
    m_stack = new QStackedWidget;
    m_stack->setStyleSheet("QStackedWidget { background: #0D1117; }");

    // ── Page 1: Basic info ─────────────────────────────────────────────────
    auto* page1 = new QWidget;
    auto* p1l = new QVBoxLayout(page1);
    p1l->setContentsMargins(24, 16, 24, 16);
    p1l->setSpacing(10);

    // Extraction source indicator banner
    auto* source_card = new QWidget;
    source_card->setStyleSheet(
        "background: #161B22; border: 1px solid #30363D; border-radius: 6px; padding: 6px 10px;"
    );
    auto* scl = new QHBoxLayout(source_card);
    scl->setContentsMargins(8, 6, 8, 6);
    scl->setSpacing(8);

    auto* source_icon = new QLabel;
    bool dev_connected = AdbManager::instance().is_device_connected();
    source_icon->setText(dev_connected ? "🟢" : "💾");
    auto* source_text = new QLabel(dev_connected ?
        QString("Target Source: Swordigo Split APK on Device (%1)\nAll 928 vanilla game resources will be extracted via ADB.").arg(AdbManager::instance().device_serial()) :
        QString("Target Source: Local Vanilla Cache\nOffline mode: extracting from local cached Swordigo resources."));
    source_text->setStyleSheet("font-size: 11px; color: #8B949E;");
    scl->addWidget(source_icon);
    scl->addWidget(source_text, 1);
    p1l->addWidget(source_card);

    auto* step_label = new QLabel("Step 1 of 2 — Mod Identification & Details");
    step_label->setStyleSheet("color: #6E7681; font-size: 10px; font-weight: 600; text-transform: uppercase; letter-spacing: 0.5px;");
    p1l->addWidget(step_label);

    auto* form = new QFormLayout;
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QString input_style =
        "QLineEdit, QTextEdit { background: #111620; color: #F0F6FC; border: 1px solid #28344A; "
        "border-radius: 6px; padding: 4px 10px; font-size: 12px; }"
        "QLineEdit:focus, QTextEdit:focus { border: 1px solid #4D9DE0; background: #151C28; }";
    setStyleSheet(styleSheet() + input_style);

    m_id_edit = new QLineEdit;
    m_id_edit->setFixedHeight(32);
    m_id_edit->setPlaceholderText("com.yourname.modname");
    connect(m_id_edit, &QLineEdit::textChanged, this, &NewProjectWizard::on_id_changed);

    m_id_status = new QLabel;
    m_id_status->setStyleSheet("font-size: 10px; color: #6E7681;");

    auto* id_box = new QVBoxLayout;
    id_box->setSpacing(3);
    id_box->addWidget(m_id_edit);
    id_box->addWidget(m_id_status);

    m_name_edit = new QLineEdit;
    m_name_edit->setFixedHeight(32);
    m_name_edit->setPlaceholderText("My Awesome Mod");

    m_version_edit = new QLineEdit("1.0");
    m_version_edit->setFixedHeight(32);
    m_version_edit->setPlaceholderText("1.0");

    m_desc_edit = new QTextEdit;
    m_desc_edit->setPlaceholderText("Description of your mod (supports custom Kiwi MD)...");
    m_desc_edit->setFixedHeight(72);

    m_author_edit = new QLineEdit;
    m_author_edit->setFixedHeight(32);
    m_author_edit->setPlaceholderText("Your name or team (optional)");

    form->addRow("Mod ID *", id_box);
    form->addRow("Mod Name *", m_name_edit);
    form->addRow("Version", m_version_edit);
    form->addRow("Description", m_desc_edit);
    form->addRow("Author", m_author_edit);

    p1l->addLayout(form);

    m_error_label = new QLabel;
    m_error_label->setStyleSheet("color: #E06C75; font-size: 11px;");
    m_error_label->setWordWrap(true);
    m_error_label->hide();
    p1l->addWidget(m_error_label);
    p1l->addStretch();

    m_stack->addWidget(page1);

    // ── Page 2: Icon ───────────────────────────────────────────────────────
    auto* page2 = new QWidget;
    auto* p2l = new QVBoxLayout(page2);
    p2l->setContentsMargins(24, 20, 24, 16);
    p2l->setSpacing(16);

    auto* step2_label = new QLabel("Step 2 of 2 — Mod Icon (Optional)");
    step2_label->setStyleSheet("color: #6E7681; font-size: 10px;");
    p2l->addWidget(step2_label);

    auto* icon_box = new QHBoxLayout;
    m_icon_preview = new QLabel;
    m_icon_preview->setFixedSize(80, 80);
    m_icon_preview->setStyleSheet(
        "border: 2px dashed #4D5061; border-radius: 8px; background: #1E1F22;"
    );
    m_icon_preview->setAlignment(Qt::AlignCenter);
    m_icon_preview->setText("No Icon");

    auto* browse_btn = new QPushButton("Browse Image…");
    connect(browse_btn, &QPushButton::clicked, this, &NewProjectWizard::on_browse_icon);

    auto* default_btn = new QPushButton("Use Default");
    connect(default_btn, &QPushButton::clicked, this, [this]() {
        m_icon_path.clear();
        m_icon_preview->setPixmap(StudioTheme::app_logo(72));
        m_icon_preview->setText(QString());
    });

    auto* icon_btn_col = new QVBoxLayout;
    icon_btn_col->addWidget(browse_btn);
    icon_btn_col->addWidget(default_btn);
    icon_btn_col->addStretch();

    icon_box->addWidget(m_icon_preview);
    icon_box->addSpacing(16);
    icon_box->addLayout(icon_btn_col);
    icon_box->addStretch();
    p2l->addLayout(icon_box);

    auto* hint = new QLabel("Saved as icon.png (256×256 recommended)");
    hint->setStyleSheet("color: #6E7681; font-size: 10px;");
    p2l->addWidget(hint);
    p2l->addStretch();

    m_stack->addWidget(page2);

    root_layout->addWidget(m_stack, 1);

    // ── Bottom button bar ──────────────────────────────────────────────────
    auto* btn_bar = new QWidget;
    btn_bar->setFixedHeight(52);
    btn_bar->setStyleSheet("background: #101520; border-top: 1px solid #1F2838;");
    auto* bbl = new QHBoxLayout(btn_bar);
    bbl->setContentsMargins(16, 0, 16, 0);

    QString secondary_btn_style =
        "QPushButton { background: #161D2A; color: #F0F6FC; border: 1px solid #28344A; border-radius: 6px; padding: 6px 16px; font-weight: 600; font-size: 11px; }"
        "QPushButton:hover { background: #222B3D; border-color: #4D9DE0; color: #FFFFFF; }"
        "QPushButton:pressed { background: #121824; }";

    m_btn_back   = new QPushButton("Back");
    m_btn_back->setFixedHeight(34);
    m_btn_back->setCursor(Qt::PointingHandCursor);
    m_btn_back->setStyleSheet(secondary_btn_style);

    m_btn_next   = new QPushButton("Next →");
    m_btn_next->setFixedHeight(34);
    m_btn_next->setCursor(Qt::PointingHandCursor);
    m_btn_next->setStyleSheet(
        "QPushButton { background: #1C2535; color: #FFFFFF; border: 1px solid #2B3A52; border-radius: 6px; padding: 6px 20px; font-weight: 700; font-size: 11px; }"
        "QPushButton:hover { background: #4D9DE0; border-color: #6CB6FF; color: #FFFFFF; }"
    );

    m_btn_create = new QPushButton("Create Project");
    m_btn_create->setFixedHeight(34);
    m_btn_create->setCursor(Qt::PointingHandCursor);
    m_btn_create->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "color: #FFFFFF; border: none; font-weight: bold; border-radius: 6px; padding: 6px 20px; font-size: 12px; }"
        "QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); }"
        "QPushButton:pressed { background: #D63447; }"
    );

    auto* cancel_btn = new QPushButton("Cancel");
    cancel_btn->setFixedHeight(34);
    cancel_btn->setCursor(Qt::PointingHandCursor);
    cancel_btn->setStyleSheet(secondary_btn_style);
    connect(cancel_btn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btn_back,   &QPushButton::clicked, this, &NewProjectWizard::on_back);
    connect(m_btn_next,   &QPushButton::clicked, this, &NewProjectWizard::on_next);
    connect(m_btn_create, &QPushButton::clicked, this, &NewProjectWizard::on_create);

    bbl->addWidget(cancel_btn);
    bbl->addStretch();
    bbl->addWidget(m_btn_back);
    bbl->addSpacing(8);
    bbl->addWidget(m_btn_next);
    bbl->addWidget(m_btn_create);

    root_layout->addWidget(btn_bar);

    update_buttons();
}

void NewProjectWizard::update_buttons() {
    int page = m_stack->currentIndex();
    m_btn_back->setVisible(page > 0);
    m_btn_next->setVisible(page < m_stack->count() - 1);
    m_btn_create->setVisible(page == m_stack->count() - 1);
}

void NewProjectWizard::on_id_changed(const QString& text) {
    QString base = QDir::homePath() + "/SwordigoStudio/projects/" + text;
    if (QDir(base).exists()) {
        m_id_status->setText("⚠ ID already exists");
        m_id_status->setStyleSheet("font-size: 10px; color: #E5A43A;");
    } else if (text.isEmpty()) {
        m_id_status->setText("Letters, numbers, dots, dashes, underscores");
        m_id_status->setStyleSheet("font-size: 10px; color: #6E7681;");
    } else {
        static QRegularExpression re("^[a-zA-Z0-9._-]+$");
        if (re.match(text).hasMatch()) {
            m_id_status->setText("✓ Valid ID");
            m_id_status->setStyleSheet("font-size: 10px; color: #5C9E5C;");
        } else {
            m_id_status->setText("Format: com.yourname.modname (alphanumeric, dots, dashes)");
            m_id_status->setStyleSheet("font-size: 10px; color: #E06C75;");
        }
    }
}

void NewProjectWizard::on_next() {
    if (m_stack->currentIndex() == 0 && !validate_page1()) return;
    m_stack->setCurrentIndex(m_stack->currentIndex() + 1);
    update_buttons();
}

void NewProjectWizard::on_back() {
    m_stack->setCurrentIndex(m_stack->currentIndex() - 1);
    update_buttons();
}

void NewProjectWizard::on_create() {
    if (!validate_page1()) {
        m_stack->setCurrentIndex(0);
        update_buttons();
        return;
    }

    QString reason;
    if (!ProjectManager::instance().can_create_new_project(&reason)) {
        QMessageBox::critical(this, "Requirements Not Met", reason);
        return;
    }

    m_project.id          = m_id_edit->text().trimmed();
    m_project.name        = m_name_edit->text().trimmed();
    m_project.version     = m_version_edit->text().trimmed();
    if (m_project.version.isEmpty()) m_project.version = "1.0";
    m_project.description = m_desc_edit->toPlainText().trimmed();
    m_project.author      = m_author_edit->text().trimmed();
    m_project.icon_path   = m_icon_path;
    m_project.local_path  = ProjectManager::instance().projects_base_dir() + "/" + m_project.id + "/";

    accept();
}

void NewProjectWizard::on_browse_icon() {
    QString path = QFileDialog::getOpenFileName(
        this, "Select Icon Image", QDir::homePath(),
        "Images (*.png *.jpg *.jpeg *.bmp *.svg)"
    );
    if (path.isEmpty()) return;
    m_icon_path = path;
    QPixmap pm(path);
    if (!pm.isNull()) {
        m_icon_preview->setPixmap(pm.scaled(76, 76, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_icon_preview->setText(QString());
    }
}

bool NewProjectWizard::validate_page1() {
    m_error_label->hide();

    QString id   = m_id_edit->text().trimmed();
    QString name = m_name_edit->text().trimmed();

    if (id.isEmpty() || name.isEmpty()) {
        show_error("Mod ID and Mod Name are required.");
        return false;
    }

    static QRegularExpression re("^[a-zA-Z0-9._-]+$");
    if (!re.match(id).hasMatch()) {
        show_error("Mod ID can only contain letters, digits, dots, dashes, and underscores.");
        return false;
    }

    QString base = QDir::homePath() + "/SwordigoStudio/projects/" + id;
    if (QDir(base).exists()) {
        show_error(QString("A project with ID '%1' already exists.").arg(id));
        return false;
    }

    return true;
}

bool NewProjectWizard::validate_page2() {
    return true; // icon is optional
}

void NewProjectWizard::show_error(const QString& msg) {
    m_error_label->setText(msg);
    m_error_label->show();
}

ModProject NewProjectWizard::get_project() const {
    return m_project;
}
