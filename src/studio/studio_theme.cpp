// ============================================================================
// studio_theme.cpp — Android Studio / IntelliJ Dark Theme for Swordigo Studio
// ============================================================================

#include "studio_theme.h"
#include <QPainter>
#include <QPainterPath>
#include <QFontDatabase>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

QString StudioTheme::s_fa_family;
bool StudioTheme::s_fonts_loaded = false;

QString StudioTheme::inter_font_path() {
    const QStringList paths{
        QApplication::applicationDirPath() + "/../assets/fonts/Inter-Regular.ttf",
        QDir::currentPath() + "/assets/fonts/Inter-Regular.ttf",
        QString(ASSETS_DIR) + "/fonts/Inter-Regular.ttf",
    };
    for (const QString& path : paths)
        if (QFile::exists(path)) return path;
    return {};
}

void StudioTheme::init_fonts() {
    if (s_fonts_loaded) return;
    s_fonts_loaded = true;

    const QString inter = inter_font_path();
    if (!inter.isEmpty()) {
        const int id = QFontDatabase::addApplicationFont(inter);
        if (id != -1)
            QApplication::setFont(QFont(QFontDatabase::applicationFontFamilies(id).first(), 10));
    }

    // Load FontAwesome
    int font_id = -1;
    QStringList fa_paths = {
        QApplication::applicationDirPath() + "/../assets/fonts/fa-solid-900.ttf",
        QDir::currentPath() + "/assets/fonts/fa-solid-900.ttf",
        QString(ASSETS_DIR) + "/fonts/fa-solid-900.ttf",
    };
    for (const QString& p : fa_paths) {
        if (QFile::exists(p)) {
            font_id = QFontDatabase::addApplicationFont(p);
            if (font_id != -1) break;
        }
    }

    if (font_id != -1) {
        QStringList families = QFontDatabase::applicationFontFamilies(font_id);
        if (!families.isEmpty())
            s_fa_family = families.first();
    }

    if (s_fa_family.isEmpty())
        s_fa_family = "Font Awesome 6 Free";
}

QFont StudioTheme::fa_font(int pixel_size) {
    init_fonts();
    QFont f(s_fa_family);
    f.setPixelSize(pixel_size);
    return f;
}

QPixmap StudioTheme::fa_pixmap(const char* utf8, QColor color, int size) {
    init_fonts();
    const int scale = 2;
    const int px = size * scale;
    QPixmap pix(px, px);
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setPen(color);

    QFont f(s_fa_family);
    f.setPixelSize(px - 4);
    painter.setFont(f);
    painter.drawText(QRect(0, 0, px, px), Qt::AlignCenter, QString::fromUtf8(utf8));
    painter.end();

    pix.setDevicePixelRatio(scale);
    return pix;
}

QIcon StudioTheme::fa_icon(const char* utf8, QColor color, int size) {
    QPixmap normal  = fa_pixmap(utf8, color, size);
    QPixmap disabled= fa_pixmap(utf8, QColor(color.red(), color.green(), color.blue(), 70), size);
    QPixmap active  = fa_pixmap(utf8, QColor(0xE9, 0x45, 0x60), size);

    QIcon icon;
    icon.addPixmap(normal,   QIcon::Normal,   QIcon::Off);
    icon.addPixmap(active,   QIcon::Normal,   QIcon::On);
    icon.addPixmap(active,   QIcon::Active,   QIcon::Off);
    icon.addPixmap(active,   QIcon::Active,   QIcon::On);
    icon.addPixmap(disabled, QIcon::Disabled, QIcon::Off);
    return icon;
}

QPixmap StudioTheme::app_logo(int size) {
    const int scale = 2;
    const int px = size * scale;

    static QPixmap s_cached_source;
    static bool s_loaded = false;
    if (!s_loaded) {
        s_loaded = true;
        QStringList paths = {
            QApplication::applicationDirPath() + "/../assets/icon.png",
            QApplication::applicationDirPath() + "/assets/icon.png",
            QDir::currentPath() + "/assets/icon.png",
            QString(ASSETS_DIR) + "/icon.png",
            QDir::currentPath() + "/src/assets/icon_app.png",
            QString(ASSETS_DIR) + "/../src/assets/icon_app.png",
            QDir::homePath() + "/SwordigoStudio/assets/icon.png"
        };
        for (const QString& p : paths) {
            if (QFile::exists(p)) {
                s_cached_source.load(p);
                if (!s_cached_source.isNull()) break;
            }
        }
    }

    if (!s_cached_source.isNull()) {
        QPixmap scaled = s_cached_source.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        scaled.setDevicePixelRatio(scale);
        return scaled;
    }

    QPixmap pix(px, px);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const float s = static_cast<float>(px);
    const float pad = s * 0.06f;

    // Outer Faceted Shield / Diamond Path
    QPainterPath shield;
    shield.moveTo(s * 0.5f, pad);
    shield.lineTo(s - pad, s * 0.28f);
    shield.lineTo(s - pad * 1.5f, s * 0.72f);
    shield.lineTo(s * 0.5f, s - pad * 0.5f);
    shield.lineTo(pad * 1.5f, s * 0.72f);
    shield.lineTo(pad, s * 0.28f);
    shield.closeSubpath();

    // Background Gradient: Ruby Crimson to Deep Velvet Garnet
    QLinearGradient bgGrad(s * 0.2f, pad, s * 0.8f, s - pad);
    bgGrad.setColorAt(0.0f, QColor(0xFF, 0x57, 0x78)); // vibrant ruby top
    bgGrad.setColorAt(0.45f, QColor(0xE9, 0x45, 0x60)); // signature crimson
    bgGrad.setColorAt(1.0f, QColor(0x8B, 0x14, 0x2A)); // deep velvet garnet

    p.fillPath(shield, bgGrad);

    // Bevel stroke / rim glow
    QPen rimPen(QColor(0xFF, 0x94, 0xA8, 180), s * 0.035f);
    p.strokePath(shield, rimPen);

    // Top-left facet highlight
    QPainterPath facet;
    facet.moveTo(s * 0.5f, pad);
    facet.lineTo(pad, s * 0.28f);
    facet.lineTo(s * 0.5f, s * 0.5f);
    facet.closeSubpath();
    p.fillPath(facet, QColor(255, 255, 255, 50));

    // Bottom-right facet shadow
    QPainterPath shadowFacet;
    shadowFacet.moveTo(s * 0.5f, s * 0.5f);
    shadowFacet.lineTo(s - pad * 1.5f, s * 0.72f);
    shadowFacet.lineTo(s * 0.5f, s - pad * 0.5f);
    shadowFacet.closeSubpath();
    p.fillPath(shadowFacet, QColor(0, 0, 0, 60));

    // Central Emblem: Stylized Gaming Sword
    const float cx = s * 0.5f;
    const float bladeTop = s * 0.20f;
    const float bladeBottom = s * 0.82f;
    const float bladeW = s * 0.075f;

    // Crossguard
    p.setBrush(QColor(0xF0, 0xF6, 0xFC));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(cx - s * 0.18f, s * 0.56f, s * 0.36f, s * 0.055f), s * 0.02f, s * 0.02f);

    // Blade
    QPainterPath blade;
    blade.moveTo(cx, bladeTop);
    blade.lineTo(cx + bladeW, s * 0.30f);
    blade.lineTo(cx + bladeW * 0.9f, bladeBottom);
    blade.lineTo(cx, bladeBottom + s * 0.03f);
    blade.lineTo(cx - bladeW * 0.9f, bladeBottom);
    blade.lineTo(cx - bladeW, s * 0.30f);
    blade.closeSubpath();

    QLinearGradient bladeGrad(cx - bladeW, bladeTop, cx + bladeW, bladeBottom);
    bladeGrad.setColorAt(0.0f, QColor(0xFF, 0xFF, 0xFF));
    bladeGrad.setColorAt(0.5f, QColor(0xE6, 0xED, 0xF3));
    bladeGrad.setColorAt(1.0f, QColor(0x8B, 0x94, 0x9E));
    p.fillPath(blade, bladeGrad);

    // Pommel jewel: Cyan neon power gem
    p.setBrush(QColor(0x00, 0xD2, 0xFF));
    p.drawEllipse(QPointF(cx, s * 0.25f), s * 0.045f, s * 0.045f);

    p.end();
    pix.setDevicePixelRatio(scale);
    return pix;
}

QString StudioTheme::tab_close_icon_path() {
    static QString path;
    if (path.isEmpty()) {
        path = QDir::tempPath() + "/swordigo_tab_close_v2.png";
        QPixmap pm(20, 20);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(QColor("#8B949E"), 2.2f, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(4.5, 4.5), QPointF(15.5, 15.5));
        p.drawLine(QPointF(15.5, 4.5), QPointF(4.5, 15.5));
        p.end();
        pm.save(path);
    }
    return path;
}

QString StudioTheme::tab_close_hover_icon_path() {
    static QString path;
    if (path.isEmpty()) {
        path = QDir::tempPath() + "/swordigo_tab_close_hover_v2.png";
        QPixmap pm(20, 20);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(QColor("#FFFFFF"), 2.4f, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(4.5, 4.5), QPointF(15.5, 15.5));
        p.drawLine(QPointF(15.5, 4.5), QPointF(4.5, 15.5));
        p.end();
        pm.save(path);
    }
    return path;
}

QString StudioTheme::stylesheet() {
    QString qss = QString::fromUtf8(R"QSS(
/* ── Global ─────────────────────────────────────────────────────────────── */
QWidget {
    background-color: #0D1117;
    color: #F0F6FC;
    font-family: "Inter", "Segoe UI", system-ui, sans-serif;
    font-size: 11px;
    selection-background-color: #E94560;
    selection-color: #FFFFFF;
    outline: none;
}
QMainWindow, QDialog {
    background-color: #0A0D14;
}

/* ── Panels / Frames ─────────────────────────────────────────────────────── */
QFrame {
    background-color: #101520;
    border: none;
}
QGroupBox {
    background-color: #141A26;
    border: 1px solid #1F2838;
    border-radius: 6px;
    margin-top: 16px;
    padding: 10px;
    color: #F0F6FC;
    font-size: 11px;
    font-weight: bold;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 10px;
    top: 2px;
    color: #8B949E;
    font-size: 10px;
    font-weight: bold;
    letter-spacing: 0.5px;
    text-transform: uppercase;
}

/* ── Toolbar ─────────────────────────────────────────────────────────────── */
QToolBar {
    background-color: #101520;
    border-bottom: 1px solid #1F2838;
    padding: 2px 6px;
    spacing: 4px;
}
QToolBar QToolButton {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 4px;
    padding: 4px 8px;
    color: #F0F6FC;
    font-weight: 500;
}
QToolBar QToolButton:hover {
    background-color: #1C2535;
    border-color: #2E3B50;
    color: #FFFFFF;
}
QToolBar QToolButton:pressed {
    background-color: #141A26;
}
QToolBar QToolButton:checked {
    background-color: #212B3B;
    border-color: #E94560;
    color: #FFFFFF;
}
QToolBar::separator {
    background: #1F2838;
    width: 1px;
    margin: 4px 4px;
}

/* ── Menu ────────────────────────────────────────────────────────────────── */
QMenuBar {
    background-color: #101520;
    color: #F0F6FC;
    border-bottom: 1px solid #1F2838;
    padding: 2px 6px;
}
QMenuBar::item {
    background: transparent;
    padding: 4px 10px;
    border-radius: 4px;
}
QMenuBar::item:selected, QMenuBar::item:pressed {
    background-color: #1C2535;
    color: #FFFFFF;
}
QMenu {
    background-color: #101520;
    color: #F0F6FC;
    border: 1px solid #1F2838;
    border-radius: 6px;
    padding: 4px;
}
QMenu::item {
    padding: 6px 24px 6px 12px;
    border-radius: 4px;
}
QMenu::item:selected {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778);
    color: #FFFFFF;
}
QMenu::item:disabled {
    color: #556070;
}
QMenu::separator {
    background: #1F2838;
    height: 1px;
    margin: 4px 8px;
}

/* ── Buttons ─────────────────────────────────────────────────────────────── */
QPushButton {
    background-color: #161D2A;
    color: #F0F6FC;
    border: 1px solid #1F2838;
    border-radius: 6px;
    padding: 6px 14px;
    font-size: 11px;
    font-weight: 500;
}
QPushButton:hover {
    background-color: #1E2738;
    border-color: #2E3B50;
    color: #FFFFFF;
}
QPushButton:pressed {
    background-color: #121722;
}
QPushButton:disabled {
    background-color: #10141D;
    color: #556070;
    border-color: #161C26;
}
QPushButton[class="primary"], QPushButton#primaryButton {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778);
    color: #FFFFFF;
    border: none;
    font-weight: bold;
    border-radius: 6px;
}
QPushButton[class="primary"]:hover, QPushButton#primaryButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95);
}
QPushButton[class="primary"]:pressed, QPushButton#primaryButton:pressed {
    background: #D63447;
}
QPushButton[class="secondary"] {
    background-color: #141A26;
    border: 1px solid #283344;
    color: #F0F6FC;
}
QPushButton[class="secondary"]:hover {
    background-color: #1E2638;
    border-color: #3B4A62;
}
QPushButton[class="danger"] {
    background-color: #2A1215;
    color: #FF6B6B;
    border: 1px solid #4D1A20;
}
QPushButton[class="danger"]:hover {
    background-color: #3D171C;
    border-color: #EF4444;
}

/* ── Inputs ──────────────────────────────────────────────────────────────── */
QLineEdit, QTextEdit, QPlainTextEdit {
    background-color: #0C1018;
    color: #F0F6FC;
    border: 1px solid #1F2838;
    border-radius: 4px;
    padding: 5px 8px;
    selection-background-color: #E94560;
    selection-color: #FFFFFF;
}
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus {
    border: 1px solid #E94560;
    background-color: #0E131E;
}
QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled {
    color: #556070;
    background-color: #0F131D;
}
QSpinBox, QDoubleSpinBox {
    background-color: #0C1018;
    color: #F0F6FC;
    border: 1px solid #1F2838;
    border-radius: 4px;
    padding: 4px 8px;
}
QSpinBox::up-button, QSpinBox::down-button,
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button {
    background-color: #161D2A;
    border: none;
    width: 16px;
}
QSpinBox::up-button:hover, QSpinBox::down-button:hover,
QDoubleSpinBox::up-button:hover, QDoubleSpinBox::down-button:hover {
    background-color: #222B3D;
}
QSpinBox:focus, QDoubleSpinBox:focus {
    border: 1px solid #E94560;
}

/* ── ComboBox ────────────────────────────────────────────────────────────── */
QComboBox {
    background-color: #0C1018;
    color: #F0F6FC;
    border: 1px solid #1F2838;
    border-radius: 4px;
    padding: 5px 8px;
}
QComboBox:hover {
    border-color: #2E3B50;
}
QComboBox:focus {
    border-color: #E94560;
}
QComboBox::drop-down {
    border: none;
    width: 20px;
}
QComboBox QAbstractItemView {
    background-color: #101520;
    color: #F0F6FC;
    selection-background-color: #E94560;
    selection-color: #FFFFFF;
    border: 1px solid #1F2838;
    outline: none;
}

/* ── CheckBox ────────────────────────────────────────────────────────────── */
QCheckBox {
    color: #F0F6FC;
    spacing: 6px;
}
QCheckBox::indicator {
    width: 14px;
    height: 14px;
    border: 1px solid #1F2838;
    border-radius: 3px;
    background-color: #0C1018;
}
QCheckBox::indicator:checked {
    background-color: #E94560;
    border-color: #E94560;
}
QCheckBox::indicator:hover {
    border-color: #E94560;
}

/* ── TabWidget ───────────────────────────────────────────────────────────── */
QTabWidget::pane {
    background-color: #0D1117;
    border: 1px solid #1F2838;
    border-top: none;
}
QTabBar {
    background-color: #0A0D14;
}
QTabBar::tab {
    background-color: #0F131D;
    color: #8B949E;
    border: 1px solid #1A212E;
    border-bottom: 2px solid transparent;
    padding: 7px 18px;
    margin-right: 2px;
    border-top-left-radius: 6px;
    border-top-right-radius: 6px;
}
QTabBar::tab:selected {
    color: #FFFFFF;
    border-bottom: 2px solid #E94560;
    background-color: #141A26;
    font-weight: bold;
}
QTabBar::tab:hover:!selected {
    color: #F0F6FC;
    background-color: #18202D;
}
QTabBar::close-button {
    image: url(__TAB_CLOSE_ICON__);
    subcontrol-position: right;
    subcontrol-origin: padding;
    margin-left: 6px;
    padding: 2px;
    border-radius: 3px;
}
QTabBar::close-button:hover {
    image: url(__TAB_CLOSE_HOVER_ICON__);
    background-color: #E81123;
}

/* ── TreeView / ListView ─────────────────────────────────────────────────── */
QTreeView, QListView, QTableView {
    background-color: #0C1018;
    color: #F0F6FC;
    border: 1px solid #1A212E;
    selection-background-color: #1E283A;
    selection-color: #FFFFFF;
    outline: none;
}
QTreeView::item, QListView::item {
    padding: 3px 6px;
    border-radius: 3px;
}
QTreeView::item:hover, QListView::item:hover {
    background-color: #161D2A;
    color: #FFFFFF;
}
QTreeView::item:selected, QListView::item:selected {
    background-color: #1E283A;
    color: #FFFFFF;
}
QTreeView::branch {
    background-color: transparent;
}
QHeaderView::section {
    background-color: #101520;
    color: #8B949E;
    border: none;
    border-bottom: 1px solid #1F2838;
    border-right: 1px solid #1F2838;
    padding: 5px 8px;
    font-size: 10px;
    font-weight: bold;
}

/* ── Splitter ────────────────────────────────────────────────────────────── */
QSplitter::handle {
    background-color: #1F2838;
}
QSplitter::handle:hover {
    background-color: #E94560;
}
QSplitter::handle:horizontal {
    width: 2px;
}
QSplitter::handle:vertical {
    height: 2px;
}

/* ── ScrollBar ───────────────────────────────────────────────────────────── */
QScrollBar:vertical {
    background: #0A0D14;
    width: 8px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: #1F2838;
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover {
    background: #2E3B50;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
}
QScrollBar:horizontal {
    background: #0A0D14;
    height: 8px;
    margin: 0;
}
QScrollBar::handle:horizontal {
    background: #1F2838;
    border-radius: 4px;
    min-width: 24px;
}
QScrollBar::handle:horizontal:hover {
    background: #2E3B50;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0;
}

/* ── DockWidget & Main Window Separator ─────────────────────────────────── */
QDockWidget {
    background-color: #0A0D14;
    color: #F0F6FC;
    border: 1px solid #1F2838;
}
QDockWidget::title {
    background-color: #101520;
    color: #8B949E;
    border-bottom: 1px solid #1F2838;
    padding: 6px 10px;
    font-size: 11px;
    font-weight: 800;
    letter-spacing: 0.8px;
    text-transform: uppercase;
    text-align: left;
}
QDockWidget::title:hover {
    color: #F0F6FC;
    background-color: #141A26;
}
QDockWidget::close-button, QDockWidget::float-button {
    border: none;
    background: transparent;
    padding: 2px;
    width: 18px;
    height: 18px;
    min-width: 18px;
    min-height: 18px;
    border-radius: 4px;
}
QDockWidget::close-button:hover {
    background-color: #E81123;
}
QDockWidget::float-button:hover {
    background-color: #1F2838;
}
QMainWindow::separator {
    background-color: #1F2838;
    width: 2px;
    height: 2px;
}
QMainWindow::separator:hover {
    background-color: #E94560;
}

/* ── StatusBar ───────────────────────────────────────────────────────────── */
QStatusBar {
    background-color: #0A0D14;
    color: #8B949E;
    border-top: 1px solid #1F2838;
    font-size: 10px;
}
QStatusBar::item {
    border: none;
}

/* ── Dialog ──────────────────────────────────────────────────────────────── */
QDialog {
    background-color: #0F141F;
}
QDialogButtonBox QPushButton {
    min-width: 80px;
}

/* ── ToolTip ─────────────────────────────────────────────────────────────── */
QToolTip {
    background-color: #161D2A;
    color: #F0F6FC;
    border: 1px solid #2E3B50;
    border-radius: 6px;
    padding: 6px 10px;
    font-size: 11px;
}

/* ── Separator ───────────────────────────────────────────────────────────── */
QFrame[frameShape="4"], QFrame[frameShape="5"] {
    color: #1F2838;
    background-color: #1F2838;
}

/* ── ProgressBar ─────────────────────────────────────────────────────────── */
QProgressBar {
    background-color: #0C1018;
    border: 1px solid #1F2838;
    border-radius: 3px;
    height: 6px;
    text-align: center;
    color: transparent;
}
QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778);
    border-radius: 3px;
}

/* ── Label ───────────────────────────────────────────────────────────────── */
QLabel {
    background: transparent;
    color: #F0F6FC;
}
QLabel[class="muted"] {
    color: #8B949E;
    font-size: 10px;
}
QLabel[class="accent"] {
    color: #E94560;
    font-weight: bold;
}
QLabel[class="cyan"] {
    color: #00D2FF;
    font-weight: bold;
}
QLabel[class="gold"] {
    color: #F1C40F;
    font-weight: bold;
}
QLabel[class="title"] {
    color: #FFFFFF;
    font-size: 13px;
    font-weight: bold;
}
QLabel[class="success"] {
    color: #22C55E;
}
QLabel[class="error"] {
    color: #EF4444;
}
QLabel[class="warning"] {
    color: #F59E0B;
}

/* Workspace chrome */
QLabel[role="heading"] { font-size: 22px; font-weight: 700; }
QLabel[role="section"] { font-size: 12px; font-weight: 600; }
QLabel[role="error"] { color: #F87171; }
QWidget#rubyTitleBar { background: #101520; border-bottom: 1px solid #1F2838; }
QLabel#rubyTitle { background: transparent; font-weight: 700; }
QToolButton#windowControl, QToolButton#windowClose { background: transparent; padding: 0; border: none; }
QToolButton#windowControl:hover { background: #1F2838; }
QToolButton#windowClose:hover { background: #D63447; }
QWidget#rubyTitleBar QPushButton { padding: 1px 10px; }
QToolBar#StudioLeftRail { padding: 4px; border-right: 1px solid #1F2838; }
QToolBar#StudioLeftRail QToolButton { padding: 6px; }
QTabBar#DocumentTabs::tab,
QTabWidget#WorkspaceModes QTabBar::tab {
    border: 0;
    border-bottom: 2px solid transparent;
    border-radius: 0;
    margin: 0 1px 0 0;
    padding: 6px 12px;
}
QTabBar#DocumentTabs::tab:selected,
QTabWidget#WorkspaceModes QTabBar::tab:selected { border-bottom-color: #E94560; }
QTabWidget#WorkspaceModes QTabBar::tab { background: #0D1117; padding: 5px 10px; }
QTabWidget#WorkspaceModes QTabBar::tab:selected,
QTabWidget#WorkspaceModes QTabBar::tab:hover { background: #141A26; }
QPushButton[class="primary"] { background: #E94560; border: 1px solid #E94560; }
QPushButton[class="primary"]:hover { background: #D63447; }
QPushButton[class="primary"]:disabled { background: #1F2838; color: #8B949E; border-color: #1F2838; }
    )QSS");
    qss.replace("__TAB_CLOSE_ICON__", tab_close_icon_path());
    qss.replace("__TAB_CLOSE_HOVER_ICON__", tab_close_hover_icon_path());
    return qss;
}
