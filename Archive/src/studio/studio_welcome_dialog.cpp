// ============================================================================
// studio_welcome_dialog.cpp — Android Studio-Style Welcome & Project Hub Window
// ============================================================================

#include "studio_welcome_dialog.h"
#include "studio_theme.h"
#include "new_project_wizard.h"
#include "delete_mod_dialog.h"
#include "adb/adb_manager.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QMouseEvent>
#include <QGraphicsDropShadowEffect>
#include <QDateTime>
#include <QFontMetrics>
#include <functional>

namespace ruby::editor {

class ProjectCardFrame : public QFrame {
public:
    ProjectCardFrame(QString path, std::function<void()> on_open, QWidget* parent = nullptr)
        : QFrame(parent), m_path(std::move(path)), m_on_open(std::move(on_open)) {
        setObjectName("projectRow");
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(68);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setStyleSheet(
            "QFrame#projectRow { background: #111620; border: 1px solid #1F2838; border-radius: 8px; }"
            "QFrame#projectRow:hover { background: #161D2A; border-color: #4D9DE0; }"
        );
    }

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && m_on_open) {
            m_on_open();
            event->accept();
            return;
        }
        QFrame::mouseDoubleClickEvent(event);
    }

private:
    QString m_path;
    std::function<void()> m_on_open;
};

StudioWelcomeDialog::StudioWelcomeDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, false);
    resize(860, 560);
    setWindowTitle("Welcome to Swordigo Studio");

    setup_ui();

    // React to ADB connection changes live
    auto& adb = AdbManager::instance();
    connect(&adb, &AdbManager::deviceConnected, this, [this](const QString&) { refresh_device_status(); });
    connect(&adb, &AdbManager::deviceDisconnected, this, [this]() { refresh_device_status(); });

    refresh();
}

void StudioWelcomeDialog::setup_ui() {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    // ── Custom Title Bar ─────────────────────────────────────────────────────
    auto* title_bar = new QWidget(this);
    title_bar->setFixedHeight(36);
    title_bar->setStyleSheet("background: #0D1117; border-bottom: 1px solid #1F2838;");
    auto* tbl = new QHBoxLayout(title_bar);
    tbl->setContentsMargins(12, 0, 8, 0);
    tbl->setSpacing(8);

    auto* logo = new QLabel;
    logo->setPixmap(StudioTheme::app_logo(18));
    auto* title_text = new QLabel("SWORDIGO STUDIO");
    title_text->setStyleSheet("font-size: 11px; font-weight: 800; letter-spacing: 0.8px; color: #F0F6FC;");

    auto* close_btn = new QPushButton("✕");
    close_btn->setFixedSize(28, 24);
    close_btn->setCursor(Qt::PointingHandCursor);
    close_btn->setStyleSheet(
        "QPushButton { background: transparent; color: #8B949E; border: none; font-size: 13px; font-weight: bold; border-radius: 4px; }"
        "QPushButton:hover { background: #E81123; color: #FFFFFF; }"
    );
    connect(close_btn, &QPushButton::clicked, this, &QDialog::reject);

    tbl->addWidget(logo);
    tbl->addWidget(title_text);
    tbl->addStretch();
    tbl->addWidget(close_btn);
    root_layout->addWidget(title_bar);

    // ── Main Body: Sidebar + Stacked Content ─────────────────────────────────
    auto* body = new QWidget(this);
    body->setStyleSheet("background: #0A0D14;");
    auto* body_layout = new QHBoxLayout(body);
    body_layout->setContentsMargins(0, 0, 0, 0);
    body_layout->setSpacing(0);

    body_layout->addWidget(create_sidebar());

    m_pages_stack = new QStackedWidget(this);
    m_pages_stack->addWidget(create_projects_page());
    m_pages_stack->addWidget(create_docs_page());
    m_pages_stack->addWidget(create_settings_page());
    m_pages_stack->setCurrentIndex(0);

    body_layout->addWidget(m_pages_stack, 1);
    root_layout->addWidget(body, 1);
}

QWidget* StudioWelcomeDialog::create_sidebar() {
    auto* sidebar = new QWidget(this);
    sidebar->setFixedWidth(240);
    sidebar->setStyleSheet(
        "QWidget { background: #0E131C; border-right: 1px solid #1F2838; }"
    );

    auto* sbl = new QVBoxLayout(sidebar);
    sbl->setContentsMargins(16, 24, 16, 16);
    sbl->setSpacing(12);

    // Brand header
    auto* brand_layout = new QVBoxLayout;
    brand_layout->setSpacing(6);

    auto* logo_large = new QLabel;
    logo_large->setPixmap(StudioTheme::app_logo(42));
    logo_large->setAlignment(Qt::AlignLeft);

    auto* app_name = new QLabel("Swordigo Studio");
    app_name->setStyleSheet("font-size: 16px; font-weight: 800; color: #F0F6FC; letter-spacing: 0.5px; border: none;");

    auto* app_ver = new QLabel("v2.4.0 • Android Modding Suite");
    app_ver->setStyleSheet("font-size: 10px; color: #6E7681; border: none;");

    brand_layout->addWidget(logo_large);
    brand_layout->addWidget(app_name);
    brand_layout->addWidget(app_ver);
    sbl->addLayout(brand_layout);
    sbl->addSpacing(16);

    // Navigation buttons
    auto make_nav_btn = [](const QString& text) {
        auto* btn = new QPushButton(text);
        btn->setCheckable(true);
        btn->setFixedHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            "QPushButton { text-align: left; padding: 0 12px; font-size: 12px; font-weight: 600; color: #8B949E; "
            "border: 1px solid transparent; border-radius: 6px; background: transparent; }"
            "QPushButton:hover { background: #161D2A; color: #F0F6FC; }"
            "QPushButton:checked { background: #1C2535; color: #FFFFFF; border: 1px solid #2B3A52; font-weight: 700; }"
        );
        return btn;
    };

    m_btn_nav_projects = make_nav_btn("📁  Projects");
    m_btn_nav_docs     = make_nav_btn("📚  Documentation");
    m_btn_nav_settings = make_nav_btn("⚙  Device & Settings");

    m_btn_nav_projects->setChecked(true);

    connect(m_btn_nav_projects, &QPushButton::clicked, this, [this]() {
        m_btn_nav_projects->setChecked(true);
        m_btn_nav_docs->setChecked(false);
        m_btn_nav_settings->setChecked(false);
        m_pages_stack->setCurrentIndex(0);
    });
    connect(m_btn_nav_docs, &QPushButton::clicked, this, [this]() {
        m_btn_nav_projects->setChecked(false);
        m_btn_nav_docs->setChecked(true);
        m_btn_nav_settings->setChecked(false);
        m_pages_stack->setCurrentIndex(1);
    });
    connect(m_btn_nav_settings, &QPushButton::clicked, this, [this]() {
        m_btn_nav_projects->setChecked(false);
        m_btn_nav_docs->setChecked(false);
        m_btn_nav_settings->setChecked(true);
        m_pages_stack->setCurrentIndex(2);
    });

    sbl->addWidget(m_btn_nav_projects);
    sbl->addWidget(m_btn_nav_docs);
    sbl->addWidget(m_btn_nav_settings);
    sbl->addStretch();

    // Device status card at bottom
    auto* dev_card = new QWidget;
    dev_card->setStyleSheet(
        "QWidget { background: #111722; border: 1px solid #1F2838; border-radius: 6px; padding: 4px; }"
    );
    auto* dcl = new QVBoxLayout(dev_card);
    dcl->setContentsMargins(8, 8, 8, 8);
    dcl->setSpacing(4);

    m_device_pill = new QLabel("Checking Device...");
    m_device_pill->setStyleSheet("font-size: 11px; font-weight: bold; color: #F0F6FC; border: none;");

    m_device_status_lbl = new QLabel("Querying ADB...");
    m_device_status_lbl->setStyleSheet("font-size: 10px; color: #8B949E; border: none;");
    m_device_status_lbl->setWordWrap(true);

    auto* refresh_adb_btn = new QPushButton("Refresh ADB");
    refresh_adb_btn->setFixedHeight(22);
    refresh_adb_btn->setCursor(Qt::PointingHandCursor);
    refresh_adb_btn->setStyleSheet(
        "QPushButton { background: #1C2535; color: #8B949E; border: 1px solid #28344A; border-radius: 4px; font-size: 10px; font-weight: 600; }"
        "QPushButton:hover { background: #28344A; color: #F0F6FC; }"
    );
    connect(refresh_adb_btn, &QPushButton::clicked, this, [this]() {
        AdbManager::instance().start_device_poll();
        refresh_device_status();
    });

    dcl->addWidget(m_device_pill);
    dcl->addWidget(m_device_status_lbl);
    dcl->addWidget(refresh_adb_btn);
    sbl->addWidget(dev_card);

    return sidebar;
}

QWidget* StudioWelcomeDialog::create_projects_page() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // Top action row (Search bar + New Project + Open)
    auto* top_row = new QHBoxLayout;
    top_row->setSpacing(10);

    m_search_edit = new QLineEdit;
    m_search_edit->setPlaceholderText("Search recent projects...");
    m_search_edit->setFixedHeight(36);
    m_search_edit->setStyleSheet(
        "QLineEdit { background: #111620; color: #F0F6FC; border: 1px solid #28344A; border-radius: 6px; padding: 0 12px; font-size: 12px; }"
        "QLineEdit:focus { border: 1px solid #E94560; background: #161D2A; }"
    );
    connect(m_search_edit, &QLineEdit::textChanged, this, &StudioWelcomeDialog::on_search_text_changed);

    auto* btn_new = new QPushButton("+ New Project");
    btn_new->setFixedHeight(36);
    btn_new->setCursor(Qt::PointingHandCursor);
    btn_new->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "color: #FFFFFF; font-size: 12px; font-weight: 700; border-radius: 6px; padding: 0 16px; border: none; }"
        "QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); }"
        "QPushButton:pressed { background: #D63447; }"
    );
    connect(btn_new, &QPushButton::clicked, this, &StudioWelcomeDialog::on_new_project_clicked);

    auto* btn_open = new QPushButton("📂 Open");
    btn_open->setFixedHeight(36);
    btn_open->setCursor(Qt::PointingHandCursor);
    btn_open->setStyleSheet(
        "QPushButton { background: #161B22; color: #F0F6FC; font-size: 12px; font-weight: 600; border: 1px solid #30363D; border-radius: 6px; padding: 0 16px; }"
        "QPushButton:hover { background: #21262D; border-color: #8B949E; }"
    );
    connect(btn_open, &QPushButton::clicked, this, &StudioWelcomeDialog::on_open_project_clicked);

    top_row->addWidget(m_search_edit, 1);
    top_row->addWidget(btn_new);
    top_row->addWidget(btn_open);
    layout->addLayout(top_row);

    // Header label
    auto* recents_lbl = new QLabel("RECENT PROJECTS");
    recents_lbl->setStyleSheet("font-size: 11px; font-weight: 700; color: #8B949E; letter-spacing: 0.8px;");
    layout->addWidget(recents_lbl);

    // Scrollable Recent Projects list
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet(
        "QScrollArea { background: transparent; border: none; } "
        "QScrollBar:vertical { background: #0D1117; width: 6px; margin: 0; border-radius: 3px; } "
        "QScrollBar::handle:vertical { background: #30363D; border-radius: 3px; min-height: 20px; } "
        "QScrollBar::handle:vertical:hover { background: #484F58; } "
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
    );

    auto* container = new QWidget;
    container->setStyleSheet("background: transparent;");
    m_recent_list_layout = new QVBoxLayout(container);
    m_recent_list_layout->setContentsMargins(0, 0, 0, 0);
    m_recent_list_layout->setSpacing(8);
    m_recent_list_layout->setAlignment(Qt::AlignTop);

    scroll->setWidget(container);
    layout->addWidget(scroll, 1);

    return page;
}

QWidget* StudioWelcomeDialog::create_docs_page() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Documentation & Reference Guides");
    title->setStyleSheet("font-size: 15px; font-weight: 700; color: #F0F6FC;");
    layout->addWidget(title);

    auto add_doc_card = [layout](const QString& title_text, const QString& desc) {
        auto* card = new QWidget;
        card->setStyleSheet("background: #111620; border: 1px solid #1F2838; border-radius: 6px; padding: 10px;");
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(12, 10, 12, 10);
        cl->setSpacing(4);

        auto* t = new QLabel(title_text);
        t->setStyleSheet("font-size: 13px; font-weight: 700; color: #58A6FF; border: none;");
        auto* d = new QLabel(desc);
        d->setStyleSheet("font-size: 11px; color: #8B949E; border: none;");
        d->setWordWrap(true);

        cl->addWidget(t);
        cl->addWidget(d);
        layout->addWidget(card);
    };

    add_doc_card("⚔  Zypher Gen 3 Terrain Engine", "Procedural 3D computational geometry engine with smooth fillet bevels, hats, noise relief, and material mapping.");
    add_doc_card("🗺  Scene Graph & .scene Architecture", "Protobuf-encoded entity component system containing lights, ground meshes, spawn points, dimensions, and dynamic portals.");
    add_doc_card("📜  SCL Scripting & Triggers", "Bytecode and high-level gameplay event triggers, custom camera regions, cutscenes, and NPC dialogues.");
    add_doc_card("🎨  PVR & Texture Pipelines", "PowerVR compressed textures, texture atlas manifests, and real-time PVR to RGBA decompression.");

    layout->addStretch();
    return page;
}

QWidget* StudioWelcomeDialog::create_settings_page() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto* title = new QLabel("Device & ADB Integration");
    title->setStyleSheet("font-size: 15px; font-weight: 700; color: #F0F6FC;");
    layout->addWidget(title);

    auto* card = new QWidget;
    card->setStyleSheet("background: #111620; border: 1px solid #1F2838; border-radius: 6px; padding: 14px;");
    auto* cl = new QVBoxLayout(card);
    cl->setContentsMargins(14, 12, 14, 12);
    cl->setSpacing(10);

    auto* dev_head = new QLabel("Connected Android Target");
    dev_head->setStyleSheet("font-size: 13px; font-weight: 700; color: #F0F6FC; border: none;");
    cl->addWidget(dev_head);

    auto& adb = AdbManager::instance();
    bool dev = adb.is_device_connected();

    auto* dev_info = new QLabel(dev ?
        QString("Device Serial: %1\nADB Status: Authorized & Online\nKiwi Launcher Path: /sdcard/Android/data/net.kiwi.launcher/files/mods/").arg(adb.device_serial()) :
        QString("No Android device detected over USB.\nConnect your phone and verify 'adb devices' in terminal."));
    dev_info->setStyleSheet("font-size: 11px; color: #8B949E; line-height: 1.5; border: none;");
    cl->addWidget(dev_info);

    auto* btn_row = new QHBoxLayout;
    auto* mirror_btn = new QPushButton("Launch Screen Mirror (scrcpy)");
    mirror_btn->setEnabled(dev);
    mirror_btn->setCursor(Qt::PointingHandCursor);
    mirror_btn->setStyleSheet(
        "QPushButton { background: #1C2535; color: #F0F6FC; border: 1px solid #28344A; border-radius: 5px; padding: 6px 14px; font-size: 11px; font-weight: 600; }"
        "QPushButton:hover { background: #28344A; }"
    );
    connect(mirror_btn, &QPushButton::clicked, this, []() {
        AdbManager::instance().launch_scrcpy("net.kiwi.launcher");
    });
    btn_row->addWidget(mirror_btn);
    btn_row->addStretch();
    cl->addLayout(btn_row);

    layout->addWidget(card);
    layout->addStretch();
    return page;
}

void StudioWelcomeDialog::refresh() {
    refresh_device_status();
    refresh_recent_projects();
}

void StudioWelcomeDialog::refresh_device_status() {
    auto& adb = AdbManager::instance();
    bool dev_connected = adb.is_device_connected();

    if (dev_connected) {
        QString serial = adb.device_serial();
        QString out;
        adb.shell("pm list packages", &out);

        bool has_swordigo = out.contains("com.touchfoo.swordigo");
        bool has_kiwi     = out.contains("net.kiwi.launcher");

        m_device_pill->setText(QString("🟢 %1 (Online)").arg(serial));
        if (has_swordigo && has_kiwi) {
            m_device_status_lbl->setText("Swordigo Split APK & Kiwi Launcher Ready");
        } else if (!has_swordigo) {
            m_device_status_lbl->setText("Swordigo APK missing on device");
        } else {
            m_device_status_lbl->setText("Kiwi Launcher missing on device");
        }
    } else {
        bool has_local = ProjectManager::instance().has_local_vanilla_resources();
        if (has_local) {
            m_device_pill->setText("💾 Offline Cache");
            m_device_status_lbl->setText("Local vanilla cache ready");
        } else {
            m_device_pill->setText("⚪ No Device");
            m_device_status_lbl->setText("Connect phone via USB");
        }
    }
}

void StudioWelcomeDialog::refresh_recent_projects() {
    m_all_projects = ProjectManager::instance().list_recent_projects();
    on_search_text_changed(m_search_edit ? m_search_edit->text() : QString());
}

void StudioWelcomeDialog::on_search_text_changed(const QString& query) {
    if (!m_recent_list_layout) return;

    QLayoutItem* child;
    while ((child = m_recent_list_layout->takeAt(0)) != nullptr) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }

    QList<ModProject> filtered;
    for (const auto& pr : m_all_projects) {
        if (query.isEmpty() ||
            pr.name.contains(query, Qt::CaseInsensitive) ||
            pr.id.contains(query, Qt::CaseInsensitive) ||
            pr.author.contains(query, Qt::CaseInsensitive)) {
            filtered.append(pr);
        }
    }

    if (filtered.isEmpty()) {
        auto* empty_lbl = new QLabel(m_all_projects.isEmpty() ?
            "No mod projects yet.\nClick \"+ New Project\" above to extract vanilla resources and begin modding!" :
            "No projects matching your search filter.");
        empty_lbl->setAlignment(Qt::AlignCenter);
        empty_lbl->setStyleSheet("color: #6E7681; font-size: 12px; padding: 24px; border: 1px dashed #21262D; border-radius: 8px; line-height: 1.5;");
        m_recent_list_layout->addWidget(empty_lbl);
        return;
    }

    for (const auto& proj : filtered) {
        auto open_action = [this, path = proj.local_path]() {
            m_selected_project_path = path;
            accept();
        };

        auto* card = new ProjectCardFrame(proj.local_path, open_action);

        auto* row = new QHBoxLayout(card);
        row->setContentsMargins(14, 8, 14, 8);
        row->setSpacing(14);
        row->setAlignment(Qt::AlignVCenter);

        // Icon (44x44)
        auto* icon_lbl = new QLabel;
        icon_lbl->setFixedSize(44, 44);
        icon_lbl->setAlignment(Qt::AlignCenter);
        icon_lbl->setStyleSheet("background: #0E131C; border: 1px solid #1F2838; border-radius: 6px; padding: 2px;");

        if (!proj.icon_path.isEmpty() && QFile::exists(proj.icon_path)) {
            QPixmap pm(proj.icon_path);
            if (!pm.isNull()) {
                icon_lbl->setPixmap(pm.scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                icon_lbl->setPixmap(StudioTheme::app_logo(36));
            }
        } else {
            icon_lbl->setPixmap(StudioTheme::app_logo(36));
        }

        // Info Column
        auto* info_col = new QVBoxLayout;
        info_col->setSpacing(2);
        info_col->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

        auto* name_lbl = new QLabel(proj.name.isEmpty() ? proj.id : proj.name);
        name_lbl->setStyleSheet("font-size: 13px; font-weight: 700; color: #FFFFFF; border: none;");

        QString sub = QString("%1 • v%2").arg(proj.id, proj.version.isEmpty() ? "1.0" : proj.version);
        if (!proj.author.isEmpty()) sub += " • by " + proj.author;
        auto* id_lbl = new QLabel(sub);
        id_lbl->setStyleSheet("font-size: 11px; color: #8B949E; border: none;");

        QFontMetrics fm(name_lbl->font());
        QString elided_path = fm.elidedText(proj.local_path, Qt::ElideMiddle, 380);
        auto* path_lbl = new QLabel(elided_path);
        path_lbl->setStyleSheet("font-size: 10px; color: #4D9DE0; border: none;");

        info_col->addWidget(name_lbl);
        info_col->addWidget(id_lbl);
        info_col->addWidget(path_lbl);

        // Open button
        auto* open_btn = new QPushButton("Open");
        open_btn->setFixedHeight(30);
        open_btn->setCursor(Qt::PointingHandCursor);
        open_btn->setStyleSheet(
            "QPushButton { background: #1C2535; color: #F0F6FC; border: 1px solid #28344A; border-radius: 5px; padding: 0 16px; font-size: 11px; font-weight: 700; }"
            "QPushButton:hover { background: #4D9DE0; border-color: #6CB6FF; color: #FFFFFF; }"
        );
        connect(open_btn, &QPushButton::clicked, this, open_action);

        // Delete button
        auto* del_btn = new QPushButton("🗑");
        del_btn->setFixedSize(30, 30);
        del_btn->setCursor(Qt::PointingHandCursor);
        del_btn->setToolTip(QString("Delete Mod '%1' (from PC and /Android/data on device)").arg(proj.name));
        del_btn->setStyleSheet(
            "QPushButton { background: transparent; color: #8B949E; border: 1px solid transparent; font-size: 14px; border-radius: 4px; }"
            "QPushButton:hover { background: #D73A49; color: #FFFFFF; border-color: #FF5778; }"
        );
        connect(del_btn, &QPushButton::clicked, this, [this, id = proj.id]() {
            DeleteModDialog dlg(this);
            dlg.set_selected_mod(id);
            dlg.exec();
            refresh_recent_projects();
        });

        row->addWidget(icon_lbl);
        row->addLayout(info_col, 1);
        row->addWidget(open_btn);
        row->addWidget(del_btn);

        m_recent_list_layout->addWidget(card);
    }
    m_recent_list_layout->addStretch();
}

void StudioWelcomeDialog::on_new_project_clicked() {
    NewProjectWizard wiz(this);
    if (wiz.exec() == QDialog::Accepted) {
        ModProject proj = wiz.get_project();
        QString err;
        if (!ProjectManager::instance().create_project(proj, &err)) {
            QMessageBox::critical(this, "Project Creation Failed",
                                  QString("Could not create project '%1':\n\n%2").arg(proj.name, err));
            return;
        }
        m_selected_project_path = proj.local_path;
        accept();
    }
}

void StudioWelcomeDialog::on_open_project_clicked() {
    QString dir = QFileDialog::getExistingDirectory(this, "Open Swordigo Mod Project Directory");
    if (!dir.isEmpty()) {
        m_selected_project_path = dir;
        accept();
    }
}

void StudioWelcomeDialog::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && event->position().y() <= 36.0) {
        m_dragging = true;
        m_drag_pos = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void StudioWelcomeDialog::mouseMoveEvent(QMouseEvent* event) {
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - m_drag_pos);
        event->accept();
    }
}

void StudioWelcomeDialog::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        event->accept();
    }
}

} // namespace ruby::editor
