// ============================================================================
// toolbar.cpp — Studio Top Toolbar
// ============================================================================

#include "toolbar.h"
#include "studio/studio_theme.h"
#include <QHBoxLayout>

StudioToolbar::StudioToolbar(QWidget* parent) : QWidget(parent) {
    setFixedHeight(42);
    setStyleSheet("background: #101520; border-bottom: 1px solid #1F2838;");

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 0, 12, 0);
    layout->setSpacing(10);

    // Left: Logo + "SWORDIGO STUDIO"
    m_logo_icon = new QLabel;
    m_logo_icon->setPixmap(StudioTheme::app_logo(24));
    layout->addWidget(m_logo_icon);

    m_app_title = new QLabel("SWORDIGO STUDIO");
    m_app_title->setStyleSheet("font-size: 12px; font-weight: 800; letter-spacing: 0.8px; color: #F0F6FC;");
    layout->addWidget(m_app_title);

    layout->addSpacing(16);

    // Center: Breadcrumb (project ID and mod name)
    m_breadcrumb = new QLabel("No Project Open");
    m_breadcrumb->setStyleSheet("font-size: 12px; color: #8B949E;");
    layout->addWidget(m_breadcrumb);

    layout->addStretch();

    // Right: ADB Device Indicator
    m_device_dot = new QLabel;
    m_device_dot->setFixedSize(10, 10);
    m_device_dot->setStyleSheet("background-color: #EF4444; border-radius: 5px;");
    layout->addWidget(m_device_dot);

    m_device_label = new QLabel("No Device");
    m_device_label->setStyleSheet("font-size: 11px; color: #8B949E; font-weight: 500;");
    layout->addWidget(m_device_label);

    layout->addSpacing(10);

    // Scrcpy button
    m_btn_scrcpy = new QPushButton(" scrcpy");
    m_btn_scrcpy->setIcon(StudioTheme::fa_icon("\xef\x84\xbb", QColor(0x00, 0xD2, 0xFF), 13)); // mobile icon
    m_btn_scrcpy->setToolTip("Launch scrcpy phone mirror and Kiwi Launcher");
    m_btn_scrcpy->setStyleSheet(
        "QPushButton { background: #161D2A; color: #F0F6FC; border: 1px solid #1F2838; border-radius: 4px; padding: 5px 12px; font-size: 11px; font-weight: 500; }"
        "QPushButton:hover { background: #1E2738; border-color: #00D2FF; color: #FFFFFF; }"
    );
    connect(m_btn_scrcpy, &QPushButton::clicked, this, &StudioToolbar::scrcpyRequested);
    layout->addWidget(m_btn_scrcpy);

    // Sync All button
    m_btn_sync = new QPushButton(" Sync All");
    m_btn_sync->setIcon(StudioTheme::fa_icon("\xef\x80\xa1", QColor(0xFF, 0xFF, 0xFF), 13)); // sync icon
    m_btn_sync->setToolTip("Push all modified resources to device mod folder");
    m_btn_sync->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "color: #FFFFFF; border: none; border-radius: 4px; padding: 5px 14px; font-size: 11px; font-weight: bold; }"
        "QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); }"
        "QPushButton:pressed { background: #D63447; }"
    );
    connect(m_btn_sync, &QPushButton::clicked, this, &StudioToolbar::syncRequested);
    layout->addWidget(m_btn_sync);
}

void StudioToolbar::set_project_info(const QString& id, const QString& name) {
    if (!m_breadcrumb) return;
    m_breadcrumb->setText(QString("<span style='color: #00D2FF; font-weight: bold;'>%1</span> <span style='color: #4D5666;'>/</span> <span style='color: #F0F6FC; font-weight: bold;'>%2</span>").arg(id, name));
}

void StudioToolbar::clear_project_info() {
    if (!m_breadcrumb) return;
    m_breadcrumb->setText("No Project Open");
}

void StudioToolbar::set_device_status(bool connected, const QString& serial) {
    if (m_device_dot) {
        m_device_dot->setStyleSheet(connected ? "background-color: #22C55E; border-radius: 5px;"
                                              : "background-color: #EF4444; border-radius: 5px;");
    }
    if (m_device_label) {
        if (connected) {
            m_device_label->setText(serial.isEmpty() ? "Device Connected" : serial);
            m_device_label->setStyleSheet("font-size: 11px; color: #F0F6FC; font-weight: 500;");
        } else {
            m_device_label->setText("No Device");
            m_device_label->setStyleSheet("font-size: 11px; color: #8B949E; font-weight: 500;");
        }
    }
}
