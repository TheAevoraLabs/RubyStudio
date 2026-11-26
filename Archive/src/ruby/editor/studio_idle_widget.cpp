#include "studio_idle_widget.h"
#include "adb/adb_manager.h"
#include "studio/project_manager.h"
#include "studio/studio_theme.h"

#include <QPainterPath>
#include <QRandomGenerator>
#include <QFont>
#include <QFontMetrics>
#include <QApplication>
#include <QtMath>
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QScrollArea>
#include <QToolButton>

namespace ruby::editor {

namespace {
// Soft ease used for backdrop animation
float ease_in_out(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

// Palette shared by the empty-state screen
const QColor kBgTop(0x0a, 0x0d, 0x14);
const QColor kBgMid(0x10, 0x15, 0x20);
const QColor kBgBot(0x07, 0x0a, 0x0f);
const QColor kRuby(0xe9, 0x45, 0x60);
const QColor kRubySoft(0xff, 0x6b, 0x8b);
const QColor kAmethyst(0x7a, 0x4f, 0xb0);
} // namespace

StudioIdleWidget::StudioIdleWidget(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    init_motes();

    setup_dashboard_ui();

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &StudioIdleWidget::on_animation_tick);
    m_timer->start(16); // ~60 FPS

    // React to device connection changes live
    auto& adb = AdbManager::instance();
    connect(&adb, &AdbManager::deviceConnected, this, [this](const QString&) { refresh_device_status(); });
    connect(&adb, &AdbManager::deviceDisconnected, this, [this]() { refresh_device_status(); });

    refresh();
}

void StudioIdleWidget::init_motes() {
    m_motes.clear();
    m_motes.reserve(34);
    auto* rng = QRandomGenerator::global();
    for (int i = 0; i < 34; ++i) {
        Mote m;
        m.x = rng->generateDouble();
        m.y = rng->generateDouble();
        m.speed = 0.010f + rng->generateDouble() * 0.022f;
        m.size = 1.0f + rng->generateDouble() * 2.4f;
        m.phase = rng->generateDouble() * 6.2832f;
        m.alpha = 0.05f + rng->generateDouble() * 0.16f;
        m_motes.push_back(m);
    }
}

void StudioIdleWidget::setup_dashboard_ui() {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(20, 20, 20, 20);

    auto* center_h = new QHBoxLayout;
    center_h->addStretch(1);

    m_dashboard_card = new QWidget(this);
    m_dashboard_card->setObjectName("dashboardCard");
    m_dashboard_card->setMinimumWidth(540);
    m_dashboard_card->setMaximumWidth(680);
    m_dashboard_card->setStyleSheet(
        "QWidget#dashboardCard { "
        "  background: rgba(14, 18, 26, 0.92); "
        "  border: 1px solid #232B3E; "
        "  border-radius: 12px; "
        "}"
    );

    auto* card_layout = new QVBoxLayout(m_dashboard_card);
    card_layout->setContentsMargins(28, 24, 28, 24);
    card_layout->setSpacing(16);

    // 1. Header (Logo + Title + Subtitle)
    auto* header_layout = new QHBoxLayout;
    header_layout->setSpacing(14);

    auto* logo_lbl = new QLabel;
    logo_lbl->setPixmap(StudioTheme::app_logo(48));

    auto* title_col = new QVBoxLayout;
    title_col->setSpacing(2);

    auto* title_lbl = new QLabel("SWORDIGO STUDIO");
    title_lbl->setStyleSheet("font-size: 19px; font-weight: 800; letter-spacing: 1.2px; color: #F0F6FC;");

    auto* sub_lbl = new QLabel("Level Editor, Asset Pipeline & Modding Suite for Swordigo");
    sub_lbl->setStyleSheet("font-size: 11px; color: #8B949E; font-weight: 500;");

    title_col->addWidget(title_lbl);
    title_col->addWidget(sub_lbl);

    header_layout->addWidget(logo_lbl);
    header_layout->addLayout(title_col, 1);
    card_layout->addLayout(header_layout);

    // 2. Device & Split APK Status Card
    auto* device_card = new QWidget;
    device_card->setObjectName("deviceStatusCard");
    device_card->setStyleSheet(
        "QWidget#deviceStatusCard { "
        "  background: #111620; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 8px; "
        "  padding: 6px; "
        "}"
    );
    auto* dcl = new QHBoxLayout(device_card);
    dcl->setContentsMargins(12, 8, 12, 8);
    dcl->setSpacing(10);

    m_status_badge = new QLabel("🟢");
    m_status_badge->setStyleSheet("font-size: 14px;");

    m_device_info_label = new QLabel("Checking connected device & APK status...");
    m_device_info_label->setStyleSheet("font-size: 11px; color: #C9D1D9; font-weight: 500;");
    m_device_info_label->setWordWrap(true);

    auto* refresh_btn = new QPushButton("Refresh ADB");
    refresh_btn->setCursor(Qt::PointingHandCursor);
    refresh_btn->setStyleSheet(
        "QPushButton { background: #1C2535; color: #8B949E; border: 1px solid #28344A; border-radius: 4px; padding: 4px 10px; font-size: 10px; font-weight: 600; }"
        "QPushButton:hover { background: #28344A; color: #F0F6FC; }"
    );
    connect(refresh_btn, &QPushButton::clicked, this, [this]() {
        AdbManager::instance().start_device_poll();
        refresh_device_status();
    });

    dcl->addWidget(m_status_badge);
    dcl->addWidget(m_device_info_label, 1);
    dcl->addWidget(refresh_btn);
    card_layout->addWidget(device_card);

    // 3. Primary Action Buttons Grid
    auto* actions_layout = new QHBoxLayout;
    actions_layout->setSpacing(12);

    auto* btn_new = new QPushButton("+ New Mod Project");
    btn_new->setFixedHeight(46);
    btn_new->setCursor(Qt::PointingHandCursor);
    btn_new->setToolTip("Create a new mod project and copy resources from device Split APK (Ctrl+N)");
    btn_new->setStyleSheet(
        "QPushButton { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "  color: #FFFFFF; "
        "  border: none; "
        "  border-radius: 8px; "
        "  font-size: 13px; "
        "  font-weight: 700; "
        "  padding: 0 16px; "
        "} "
        "QPushButton:hover { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); "
        "} "
        "QPushButton:pressed { background: #D63447; }"
    );
    connect(btn_new, &QPushButton::clicked, this, &StudioIdleWidget::newProjectRequested);

    auto* btn_open = new QPushButton("📂 Open Project Folder");
    btn_open->setFixedHeight(46);
    btn_open->setCursor(Qt::PointingHandCursor);
    btn_open->setToolTip("Open an existing mod project folder (Ctrl+O)");
    btn_open->setStyleSheet(
        "QPushButton { "
        "  background: #161B22; "
        "  color: #F0F6FC; "
        "  border: 1px solid #30363D; "
        "  border-radius: 8px; "
        "  font-size: 13px; "
        "  font-weight: 600; "
        "  padding: 0 16px; "
        "} "
        "QPushButton:hover { "
        "  background: #21262D; "
        "  border-color: #8B949E; "
        "} "
        "QPushButton:pressed { background: #0D1117; }"
    );
    connect(btn_open, &QPushButton::clicked, this, &StudioIdleWidget::openProjectRequested);

    actions_layout->addWidget(btn_new, 1);
    actions_layout->addWidget(btn_open, 1);
    card_layout->addLayout(actions_layout);

    // 4. Search Files button
    auto* btn_search = new QPushButton("🔍 Search Everywhere / Jump to File (Ctrl+Shift+N)");
    btn_search->setFixedHeight(32);
    btn_search->setCursor(Qt::PointingHandCursor);
    btn_search->setStyleSheet(
        "QPushButton { "
        "  background: rgba(22, 27, 34, 0.7); "
        "  color: #8B949E; "
        "  border: 1px dashed #30363D; "
        "  border-radius: 6px; "
        "  font-size: 11px; "
        "  font-weight: 500; "
        "} "
        "QPushButton:hover { "
        "  background: #21262D; "
        "  color: #F0F6FC; "
        "  border-color: #58A6FF; "
        "}"
    );
    connect(btn_search, &QPushButton::clicked, this, &StudioIdleWidget::searchEverywhereRequested);
    card_layout->addWidget(btn_search);

    // 5. Recent Projects Header & Container
    auto* recent_hdr_layout = new QHBoxLayout;
    auto* recent_title = new QLabel("RECENT MOD PROJECTS");
    recent_title->setStyleSheet("font-size: 11px; font-weight: 700; color: #8B949E; letter-spacing: 0.8px;");
    recent_hdr_layout->addWidget(recent_title);
    recent_hdr_layout->addStretch();
    card_layout->addLayout(recent_hdr_layout);

    m_recent_container = new QWidget;
    m_recent_container->setStyleSheet("background: transparent;");
    m_recent_list_layout = new QVBoxLayout(m_recent_container);
    m_recent_list_layout->setContentsMargins(0, 0, 0, 0);
    m_recent_list_layout->setSpacing(8);

    m_recent_scroll = new QScrollArea;
    m_recent_scroll->setWidgetResizable(true);
    m_recent_scroll->setFrameShape(QFrame::NoFrame);
    m_recent_scroll->setStyleSheet(
        "QScrollArea { background: transparent; border: none; } "
        "QScrollBar:vertical { background: #0D1117; width: 6px; margin: 0; border-radius: 3px; } "
        "QScrollBar::handle:vertical { background: #30363D; border-radius: 3px; min-height: 20px; } "
        "QScrollBar::handle:vertical:hover { background: #484F58; } "
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
    );
    m_recent_scroll->setMaximumHeight(200);
    m_recent_scroll->setWidget(m_recent_container);
    card_layout->addWidget(m_recent_scroll);

    // 6. Keyboard Shortcuts cheatsheet footer
    auto* footer = new QLabel("Ctrl+N New Mod  •  Ctrl+O Open  •  Ctrl+Shift+N Search  •  Ctrl+Shift+S Structure  •  F5 Launch");
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet("font-size: 10px; color: #484F58; margin-top: 4px;");
    card_layout->addWidget(footer);

    center_h->addWidget(m_dashboard_card);
    center_h->addStretch(1);

    root_layout->addStretch(1);
    root_layout->addLayout(center_h);
    root_layout->addStretch(2);
}

void StudioIdleWidget::refresh() {
    refresh_device_status();
    refresh_recent_projects();
}

void StudioIdleWidget::refresh_device_status() {
    auto& adb = AdbManager::instance();
    bool dev_connected = adb.is_device_connected();

    if (dev_connected) {
        QString serial = adb.device_serial();
        QString out;
        adb.shell("pm list packages", &out);

        bool has_swordigo = out.contains("com.touchfoo.swordigo");
        bool has_kiwi     = out.contains("net.kiwi.launcher");

        if (has_swordigo && has_kiwi) {
            m_status_badge->setText("🟢");
            m_device_info_label->setText(
                QString("Device Connected: %1  |  Swordigo Split APK & Kiwi Launcher Ready\nResources will be extracted automatically from Swordigo base.apk on project creation.").arg(serial)
            );
        } else if (!has_swordigo) {
            m_status_badge->setText("🟡");
            m_device_info_label->setText(
                QString("Device Connected: %1  |  Swordigo APK not found on device\nPlease install Swordigo on your phone or use local cache.").arg(serial)
            );
        } else {
            m_status_badge->setText("🟢");
            m_device_info_label->setText(
                QString("Device Connected: %1  |  Swordigo Split APK Ready (Kiwi Launcher missing)").arg(serial)
            );
        }
    } else {
        bool has_local = ProjectManager::instance().has_local_vanilla_resources();
        if (has_local) {
            m_status_badge->setText("💾");
            m_device_info_label->setText(
                "Offline Mode: No ADB device connected  |  Local vanilla cache is ready for project creation."
            );
        } else {
            m_status_badge->setText("⚪");
            m_device_info_label->setText(
                "No ADB device connected. Connect your Android phone with USB Debugging enabled to extract game resources."
            );
        }
    }
}

void StudioIdleWidget::refresh_recent_projects() {
    // Clear previous items
    QLayoutItem* child;
    while ((child = m_recent_list_layout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }

    auto recents = ProjectManager::instance().list_recent_projects();
    if (recents.isEmpty()) {
        auto* empty_lbl = new QLabel("No mod projects yet. Click \"+ New Mod Project\" to extract resources and start modding!");
        empty_lbl->setAlignment(Qt::AlignCenter);
        empty_lbl->setStyleSheet("color: #6E7681; font-size: 11px; padding: 16px; border: 1px dashed #21262D; border-radius: 6px;");
        m_recent_list_layout->addWidget(empty_lbl);
        return;
    }

    for (const auto& proj : recents) {
        auto* item_card = new QWidget;
        item_card->setObjectName("recentItem");
        item_card->setCursor(Qt::PointingHandCursor);
        item_card->setStyleSheet(
            "QWidget#recentItem { "
            "  background: #111620; "
            "  border: 1px solid #1F2838; "
            "  border-radius: 6px; "
            "  padding: 4px; "
            "} "
            "QWidget#recentItem:hover { "
            "  background: #161D2A; "
            "  border-color: #E94560; "
            "}"
        );

        auto* row = new QHBoxLayout(item_card);
        row->setContentsMargins(10, 8, 10, 8);
        row->setSpacing(12);

        // Icon
        auto* icon_lbl = new QLabel;
        icon_lbl->setFixedSize(32, 32);
        if (!proj.icon_path.isEmpty() && QFile::exists(proj.icon_path)) {
            QPixmap pm(proj.icon_path);
            if (!pm.isNull()) {
                icon_lbl->setPixmap(pm.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                icon_lbl->setPixmap(StudioTheme::app_logo(28));
            }
        } else {
            icon_lbl->setPixmap(StudioTheme::app_logo(28));
        }

        // Title and ID
        auto* text_col = new QVBoxLayout;
        text_col->setSpacing(2);

        auto* name_lbl = new QLabel(proj.name.isEmpty() ? proj.id : proj.name);
        name_lbl->setStyleSheet("font-size: 12px; font-weight: 700; color: #F0F6FC;");

        QString sub_text = QString("%1 • v%2").arg(proj.id, proj.version.isEmpty() ? "1.0" : proj.version);
        if (!proj.author.isEmpty()) sub_text += " by " + proj.author;
        auto* id_lbl = new QLabel(sub_text);
        id_lbl->setStyleSheet("font-size: 10px; color: #8B949E;");

        text_col->addWidget(name_lbl);
        text_col->addWidget(id_lbl);

        // Open Button
        auto* open_btn = new QPushButton("Open");
        open_btn->setCursor(Qt::PointingHandCursor);
        open_btn->setStyleSheet(
            "QPushButton { background: #1C2535; color: #F0F6FC; border: 1px solid #28344A; border-radius: 4px; padding: 4px 12px; font-size: 11px; font-weight: 600; }"
            "QPushButton:hover { background: #E94560; border-color: #FF5778; color: #FFFFFF; }"
        );
        connect(open_btn, &QPushButton::clicked, this, [this, path = proj.local_path]() {
            emit openRecentProjectRequested(path);
        });

        // Delete Button (trash can)
        auto* del_btn = new QPushButton("🗑");
        del_btn->setFixedSize(28, 28);
        del_btn->setCursor(Qt::PointingHandCursor);
        del_btn->setToolTip(QString("Delete Mod '%1' (from PC and /Android/data on device)").arg(proj.name));
        del_btn->setStyleSheet(
            "QPushButton { background: transparent; color: #8B949E; border: none; font-size: 13px; border-radius: 4px; }"
            "QPushButton:hover { background: #D73A49; color: #FFFFFF; }"
        );
        connect(del_btn, &QPushButton::clicked, this, [this, id = proj.id]() {
            emit deleteModRequested(id);
        });

        row->addWidget(icon_lbl);
        row->addLayout(text_col, 1);
        row->addWidget(open_btn);
        row->addWidget(del_btn);

        m_recent_list_layout->addWidget(item_card);
    }
}

void StudioIdleWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
}

void StudioIdleWidget::on_animation_tick() {
    m_anim_time += 0.016f;
    const float dt = 0.016f;
    for (auto& m : m_motes) {
        m.y -= m.speed * dt;
        if (m.y < -0.04f) {
            m.y = 1.04f;
            m.x = QRandomGenerator::global()->generateDouble();
        }
    }
    update();
}

// Deep vertical gradient with a drifting radial "aurora"
void StudioIdleWidget::draw_aurora(QPainter& p, int w, int h) {
    QLinearGradient bg(0, 0, 0, h);
    bg.setColorAt(0.0, kBgTop);
    bg.setColorAt(0.5, kBgMid);
    bg.setColorAt(1.0, kBgBot);
    p.fillRect(0, 0, w, h, bg);

    // Two large, slowly-orbiting soft blooms in opposite phase.
    const float t = m_anim_time;
    const QPointF a(w * (0.30f + 0.22f * qSin(t * 0.11f)),
                    h * (0.34f + 0.10f * qCos(t * 0.09f)));
    const QPointF b(w * (0.70f + 0.20f * qCos(t * 0.08f + 2.0f)),
                    h * (0.58f + 0.12f * qSin(t * 0.10f)));

    const float ar = std::max(w, h) * 0.55f;
    QRadialGradient ga(a, ar);
    ga.setColorAt(0.0, QColor(kRubySoft.red(), kRubySoft.green(), kRubySoft.blue(), 26));
    ga.setColorAt(0.6, QColor(kAmethyst.red(), kAmethyst.green(), kAmethyst.blue(), 12));
    ga.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(0, 0, w, h, ga);

    QRadialGradient gb(b, ar);
    gb.setColorAt(0.0, QColor(0x3d, 0x8b, 0xd8, 16));
    gb.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(0, 0, w, h, gb);
}

// A slow diagonal sheen sweeps top-left -> bottom-right once per cycle
void StudioIdleWidget::draw_sweep(QPainter& p, int w, int h) {
    const float period = 8.0f;
    const float ph = (fmodf(m_anim_time, period)) / period;   // 0..1
    const float x = -0.4f * w + ease_in_out(ph) * (w * 1.8f);

    p.save();
    QLinearGradient sweep(x - 220.0f, 0, x + 220.0f, 0);
    sweep.setColorAt(0.0, QColor(255, 255, 255, 0));
    sweep.setColorAt(0.5, QColor(255, 255, 255, 8));
    sweep.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setBrush(sweep);
    p.setPen(Qt::NoPen);
    p.translate(0, 0);
    p.rotate(-16.0f);
    p.drawRect(QRectF(x - 220.0f, -h * 0.5f, 440.0f, h * 2.0f));
    p.restore();
}

// Soft glowing specks drifting upward with a gentle sway and twinkle
void StudioIdleWidget::draw_motes(QPainter& p, int w, int h) {
    const float t = m_anim_time;
    p.setPen(Qt::NoPen);
    for (const auto& m : m_motes) {
        const float sway = qSin(t * 0.6f + m.phase) * 18.0f;
        const float tw = 0.6f + 0.4f * qSin(t * 1.7f + m.phase * 2.0f);
        const float px = m.x * w + sway;
        const float py = m.y * h;

        const QColor core(0xff, 0xff, 0xff, int(m.alpha * tw * 255.0f));
        const QColor halo(0xcf, 0xd8, 0xe6, int(m.alpha * tw * 90.0f));
        p.setBrush(halo);
        p.drawEllipse(QPointF(px, py), m.size * 3.0f, m.size * 3.0f);
        p.setBrush(core);
        p.drawEllipse(QPointF(px, py), m.size, m.size);
    }
}

void StudioIdleWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    const int w = width();
    const int h = height();
    if (w <= 0 || h <= 0) return;

    draw_aurora(p, w, h);
    draw_sweep(p, w, h);
    draw_motes(p, w, h);
}

} // namespace ruby::editor
