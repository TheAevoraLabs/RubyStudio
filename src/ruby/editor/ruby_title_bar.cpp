// ============================================================================
// ruby_title_bar.cpp — Unified Custom Studio Title Bar Implementation
// ============================================================================

#include "ruby_title_bar.h"
#include "studio/studio_theme.h"
#include "studio/project_manager.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QToolButton>
#include <QPushButton>
#include <QWindow>
#include <algorithm>

namespace ruby::editor {

namespace {
// Same gray the QSS paints window-control text with; painted icons use this
// so they stay consistent with the theme on every platform.
constexpr QColor kControlColor(0x8b, 0x94, 0x9e);
constexpr int kIconLogical = 16;   // logical icon size (px)
} // namespace

QIcon RubyTitleBar::make_control_icon(IconKind kind) {
    // Paint at 2× device-pixel ratio so HiDPI / Wayland fractional scaling
    // keeps the 1.6 px strokes crisp instead of blurry.
    const qreal dpr = 2.0;
    QPixmap pm(int(kIconLogical * dpr), int(kIconLogical * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(kControlColor, 1.6);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    const qreal s = 3.0;                 // margin (logical px)
    const qreal w = (qreal)kIconLogical; // logical extent
    switch (kind) {
        case IconMinimize:
            p.drawLine(QPointF(s + 1.0, w / 2.0),
                       QPointF(w - s - 1.0, w / 2.0));
            break;
        case IconMaximize:
            p.drawRect(QRectF(s, s + 1.0, w - 2.0 * s, w - 2.0 * s - 1.0));
            break;
        case IconRestore: {
            // Back square, then the front square offset down-right.
            p.drawRect(QRectF(s + 2.5, s - 0.5, w - 2.0 * s - 2.5, w - 2.0 * s - 2.5));
            p.drawRect(QRectF(s - 0.5, s + 2.5, w - 2.0 * s - 2.5, w - 2.0 * s - 2.5));
            break;
        }
        case IconClose:
            p.drawLine(QPointF(s, s), QPointF(w - s, w - s));
            p.drawLine(QPointF(w - s, s), QPointF(s, w - s));
            break;
    }
    return QIcon(pm);
}

RubyTitleBar::RubyTitleBar(QWidget* parent, QMenuBar* menu_bar) : QWidget(parent) {
    setObjectName("rubyTitleBar");
    setFixedHeight(40);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 0, 0, 0); // 0 right margin so window controls hug the edge
    layout->setSpacing(8);

    // 1. Brand Mark + Title
    auto* mark = new QLabel(this);
    mark->setPixmap(StudioTheme::app_logo(18));
    mark->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    auto* name = new QLabel(tr("RubyGX"), this);
    name->setObjectName("rubyTitle");
    name->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    layout->addWidget(mark);
    layout->addWidget(name);
    layout->addSpacing(4);

    // 2. Menu Bar (File, Edit, Navigate, View, Tools, Run, Help)
    if (menu_bar) {
        menu_bar->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
        layout->addWidget(menu_bar);
    }

    // 3. Wide draggable spacer
    layout->addStretch(1);

    // Fast Action Buttons: ReCaver Play/Stop + New Scene
    m_play_btn = new QPushButton(tr("Launch Game"), this);
    m_play_btn->setFixedHeight(27);
    m_play_btn->setCursor(Qt::PointingHandCursor);
    m_play_btn->setToolTip(tr("Launch the active scene in ReCaver (F5)"));
    m_play_btn->setProperty("class", "primary");
    connect(m_play_btn, &QPushButton::clicked, this, &RubyTitleBar::launchGameRequested);

    m_stop_btn = new QPushButton(tr("Stop"), this);
    m_stop_btn->setFixedHeight(27);
    m_stop_btn->setCursor(Qt::PointingHandCursor);
    m_stop_btn->setToolTip(tr("Stop ReCaver (Shift+F5)"));
    m_stop_btn->setProperty("class", "danger");
    m_stop_btn->hide();
    connect(m_stop_btn, &QPushButton::clicked, this, &RubyTitleBar::stopRequested);

    auto* search = new QPushButton(tr("Search Everywhere"), this);
    search->setObjectName("WorkspaceSearch");
    search->setIcon(StudioTheme::fa_icon("\uf002", QColor("#8191a9"), 12));
    search->setToolTip(tr("Find files and scene objects (Ctrl+Shift+N)"));
    search->setFixedHeight(27);
    connect(search, &QPushButton::clicked, this, &RubyTitleBar::searchRequested);
    layout->addWidget(search);
#if AEVORA_HAS_RECAVER
    auto* addObject = new QPushButton(tr("Add Object"), this);
    addObject->setObjectName("WorkspaceAddObject");
    addObject->setIcon(StudioTheme::fa_icon("\uf067", QColor("#8191a9"), 12));
    addObject->setToolTip(tr("Place a model, prefab, or primitive (Ctrl+N)"));
    addObject->setFixedHeight(27);
    connect(addObject, &QPushButton::clicked, this, &RubyTitleBar::addObjectRequested);
    layout->addWidget(addObject);
#endif
    layout->addSpacing(4);
    layout->addWidget(m_play_btn);
    layout->addWidget(m_stop_btn);
    layout->addSpacing(8);

    // 4. Window Controls on the FAR RIGHT — painted vector icons (see
    //    make_control_icon): font glyphs for these symbols render as faint
    //    broken strokes on several Linux font stacks, making the Close button
    //    effectively invisible (frameless window → no WM decorations either).
    auto make_control = [this, layout](IconKind icon, const QString& tip,
                                       const QString& objName) {
        auto* b = new QToolButton(this);
        b->setIcon(make_control_icon(icon));
        b->setIconSize(QSize(kIconLogical, kIconLogical));
        b->setToolTip(tip);
        b->setObjectName(objName);
        b->setFixedSize(42, 40);
        b->setFocusPolicy(Qt::NoFocus);
        layout->addWidget(b);
        return b;
    };

    m_min_btn   = make_control(IconMinimize, "Minimize", "windowControl");
    m_max_btn   = make_control(IconMaximize, "Maximize / Restore", "windowControl");
    m_close_btn = make_control(IconClose, "Close", "windowClose");

    connect(m_min_btn, &QToolButton::clicked, this, [this] {
        if (window()) window()->showMinimized();
    });

    connect(m_max_btn, &QToolButton::clicked, this, [this] {
        if (!window()) return;
        if (window()->isMaximized()) {
            window()->showNormal();
        } else {
            window()->showMaximized();
        }
        update_maximize_button();
    });

    connect(m_close_btn, &QToolButton::clicked, this, [this] {
        if (window()) window()->close();
    });
}

void RubyTitleBar::update_maximize_button() {
    if (!m_max_btn || !window()) return;
    m_max_btn->setIcon(make_control_icon(window()->isMaximized()
                                             ? IconRestore
                                             : IconMaximize));
}

void RubyTitleBar::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !window()) return;

    // Dragging a maximized frameless window: restore first so the system move
    // grabs the restored frame (matches native title-bar behavior on Windows /
    // KDE / GNOME).
    if (window()->isMaximized()) {
        window()->showNormal();
        update_maximize_button();
    }

    // Prefer the native interactive move (works on Wayland AND X11; on
    // Wayland a plain window()->move() is a no-op by design, so this is the
    // only reliable way to drag a frameless window under KWin / Mutter).
    if (window()->windowHandle()) {
        window()->windowHandle()->startSystemMove();
        return;   // system move owns the drag; no manual fallback needed
    }

    // No native window handle (e.g. offscreen platform): manual fallback.
    m_dragging = true;
    m_drag_offset = event->globalPosition().toPoint() - window()->frameGeometry().topLeft();
}

void RubyTitleBar::mouseMoveEvent(QMouseEvent* event) {
    // Only the no-native-handle fallback path reaches here; when a system
    // move is active the compositor drives the drag and we must NOT also call
    // window()->move() (it fights the system move on X11 and is ignored on
    // Wayland).
    if (m_dragging && (event->buttons() & Qt::LeftButton) && window()) {
        window()->move(event->globalPosition().toPoint() - m_drag_offset);
    }
}

void RubyTitleBar::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
}

void RubyTitleBar::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && window()) {
        if (window()->isMaximized()) {
            window()->showNormal();
        } else {
            window()->showMaximized();
        }
        update_maximize_button();
    }
}

void RubyTitleBar::set_running_state(bool is_running) {
    if (m_play_btn) m_play_btn->setEnabled(!is_running);
    if (m_stop_btn) m_stop_btn->setVisible(is_running);
}

} // namespace ruby::editor