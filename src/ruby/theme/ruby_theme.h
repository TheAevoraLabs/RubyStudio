#pragma once
// ============================================================================
// ruby_theme.h — Modular Theming Engine for Ruby GG Studio (Qt6 Edition)
//   Shared palettes and visual roles for the desktop editor
// ============================================================================

#include <QString>
#include <QColor>
#include <QApplication>
#include <QSettings>
#include <QPalette>
#include <QVariant>
#include <array>
#include "studio/studio_theme.h"

namespace ruby::theme {

enum class ThemeId {
    DarkStudio = 0,
    LightStudio = 1,
    CodeDark = 2,
    Graphite = 3,
    FullBlack = 4
};

struct ThemePalette {
    ThemeId id;
    const char* name;
    const char* display_name;
    const char* bg_darkest;          // Outer frame, dock headers, viewport backdrop
    const char* bg_dark;             // Main window & dock panel backgrounds
    const char* bg_medium;           // Active tab, cards, menu bar, status bar
    const char* bg_light;            // Inputs, hover states, list highlights
    const char* bg_highlight;        // Selected item background
    const char* border;              // Subtle divider borders
    const char* border_active;       // Focused borders
    const char* text_primary;        // High-contrast headers/body
    const char* text_secondary;      // Labels, inactive tabs
    const char* text_disabled;       // Disabled controls
    const char* text_selected;       // Selected text color
    const char* accent;              // Primary brand accent
    const char* accent_hover;        // Accent hover
    const char* accent_active;       // Accent pressed
    const char* success;             // Collision mesh, success states
    const char* warning;             // Warning states
    const char* error;               // Error states
    const char* info;                // Info states, selection links
    const char* title_bar_bg;        // Custom title bar background
    const char* title_bar_sep;       // Title bar separator
    const char* title_control_color; // Title bar control buttons color
};

// ── Dark Studio Palette (Inspired by Blender 4, UE5, VS Code) ───────────────
inline constexpr ThemePalette kDarkStudioPalette = {
    ThemeId::DarkStudio,
    "dark_studio",
    "Ruby Blue",
    "#101218", // bg_darkest
    "#171b24", // bg_dark
    "#202633", // bg_medium
    "#293242", // bg_light
    "#344057", // bg_highlight
    "#2b3241", // border
    "#5c7395", // border_active
    "#e8edf7", // text_primary
    "#9ba9bf", // text_secondary
    "#69788e", // text_disabled
    "#ffffff", // text_selected
    "#f0808d", // accent
    "#fa9aa5", // accent_hover
    "#a34b60", // accent_active
    "#8cd3a4", // success
    "#e4bf82", // warning
    "#f0808d", // error
    "#86b7fa", // info
    "#131720", // title_bar_bg
    "#2b3241", // title_bar_sep
    "#a7b4c8"  // title_control_color
};

// ── Universal White Studio Palette (Light Mode) ─────────────────────────────
inline constexpr ThemePalette kLightStudioPalette = {
    ThemeId::LightStudio,
    "light_studio",
    "Light Studio (Experimental)",
    "#e8ebef", // bg_darkest (neutral canvas / outer frame)
    "#ffffff", // bg_dark (clean white surfaces)
    "#f1f3f6", // bg_medium (menu bar, toolbar, status bar)
    "#e4e7ec", // bg_light (inputs, hover states)
    "#cbd5e1", // bg_highlight (selected items)
    "#d8dce2", // border (subtle borders)
    "#94a3b8", // border_active (active borders)
    "#1e293b", // text_primary (high contrast slate-900)
    "#64748b", // text_secondary (slate-500 labels)
    "#94a3b8", // text_disabled (muted slate-400)
    "#0f172a", // text_selected
    "#d32f2f", // accent (brand crimson tuned for light mode)
    "#e53935", // accent_hover
    "#b71c1c", // accent_active
    "#2e7d32", // success
    "#d97706", // warning
    "#d32f2f", // error
    "#0284c7", // info
    "#f1f3f6", // title_bar_bg
    "#cbd5e1", // title_bar_sep
    "#475569"  // title_control_color
};

inline constexpr ThemePalette kCodeDarkPalette = {
    ThemeId::CodeDark, "code_dark", "Code Dark",
    "#18191b", "#202124", "#282a2e", "#31343a", "#284568",
    "#383b41", "#79b4ff", "#e7e9ed", "#aab1bc", "#838a96", "#ffffff",
    "#79b4ff", "#9dcbff", "#285d92", "#86cf9c", "#ebc07c", "#f39299",
    "#8dc5ff", "#191a1d", "#383b41", "#b3bac5"
};
inline constexpr ThemePalette kGraphitePalette = {
    ThemeId::Graphite, "graphite", "Graphite",
    "#222222", "#2c2c2c", "#353535", "#404040", "#3d5472",
    "#4b4b4b", "#8bb1e3", "#efefef", "#bdbdbd", "#929292", "#ffffff",
    "#8bb1e3", "#afcef5", "#345a84", "#9bd3a2", "#e5bc7a", "#ee9696",
    "#94c2fb", "#292929", "#484848", "#c5c5c5"
};
inline constexpr ThemePalette kFullBlackPalette = {
    ThemeId::FullBlack, "full_black", "Full Black",
    "#000000", "#080808", "#141414", "#212121", "#163b56",
    "#626262", "#8dddff", "#ffffff", "#d3d3d3", "#aaaaaa", "#ffffff",
    "#8dddff", "#c0edff", "#144566", "#a2efad", "#ffdb87", "#ffa0a9",
    "#a9e0ff", "#000000", "#626262", "#dedede"
};

inline constexpr std::array kThemeChoices = {
    ThemeId::CodeDark, ThemeId::DarkStudio, ThemeId::Graphite,
    ThemeId::FullBlack, ThemeId::LightStudio
};

// Backwards-compatible raw constants for dark theme
inline constexpr const char* kBgDarkest     = kDarkStudioPalette.bg_darkest;
inline constexpr const char* kBgDark        = kDarkStudioPalette.bg_dark;
inline constexpr const char* kBgMedium      = kDarkStudioPalette.bg_medium;
inline constexpr const char* kBgLight       = kDarkStudioPalette.bg_light;
inline constexpr const char* kBgHighlight   = kDarkStudioPalette.bg_highlight;
inline constexpr const char* kBorder        = kDarkStudioPalette.border;
inline constexpr const char* kBorderActive  = kDarkStudioPalette.border_active;
inline constexpr const char* kTextPrimary   = kDarkStudioPalette.text_primary;
inline constexpr const char* kTextSecondary = kDarkStudioPalette.text_secondary;
inline constexpr const char* kTextDisabled  = kDarkStudioPalette.text_disabled;
inline constexpr const char* kAccent        = kDarkStudioPalette.accent;
inline constexpr const char* kAccentHover   = kDarkStudioPalette.accent_hover;
inline constexpr const char* kAccentActive  = kDarkStudioPalette.accent_active;
inline constexpr const char* kSuccess       = kDarkStudioPalette.success;
inline constexpr const char* kWarning       = kDarkStudioPalette.warning;
inline constexpr const char* kError         = kDarkStudioPalette.error;
inline constexpr const char* kInfo          = kDarkStudioPalette.info;

inline const ThemePalette& get_palette(ThemeId id) {
    switch (id) {
    case ThemeId::DarkStudio: return kDarkStudioPalette;
    case ThemeId::LightStudio: return kLightStudioPalette;
    case ThemeId::Graphite: return kGraphitePalette;
    case ThemeId::FullBlack: return kFullBlackPalette;
    case ThemeId::CodeDark: return kCodeDarkPalette;
    }
    return kCodeDarkPalette;
}

inline const char* primary_fill(const ThemePalette& palette) {
    return palette.id == ThemeId::DarkStudio ? "#943e54" : palette.accent_active;
}

inline QVariantMap qml_tokens(const ThemePalette& p) {
    return {
        {"canvas", QColor(p.bg_darkest)}, {"surface", QColor(p.bg_dark)},
        {"raised", QColor(p.bg_medium)}, {"hover", QColor(p.bg_light)},
        {"selection", QColor(p.bg_highlight)}, {"border", QColor(p.border)},
        {"focus", QColor(p.border_active)}, {"text", QColor(p.text_primary)},
        {"muted", QColor(p.text_secondary)}, {"accent", QColor(p.accent)},
        {"selectedText", QColor(p.text_selected)}, {"primary", QColor(primary_fill(p))},
        {"primaryHover", QColor(primary_fill(p)).lighter(118)}, {"error", QColor(p.error)},
        {"info", QColor(p.info)}
    };
}

// Generates the complete modern Qt Style Sheet (QSS) for any given ThemePalette
inline QString generate_stylesheet(const ThemePalette& p) {
    QString style = QStringLiteral(R"(
        /* Global Reset & Base */
        QWidget {
            background-color: @surface@;
            color: @text@;
            font-family: "Inter", "Segoe UI", "Cantarell", "Ubuntu", sans-serif;
            font-size: 12px;
            selection-background-color: @selection@;
            selection-color: @selected-text@;
        }

        /* Main Window & Docking */
        QMainWindow {
            background-color: @surface@;
        }

        QWidget#rubyTitleBar {
            background-color: @title@;
            border-bottom: 1px solid @divider@;
        }
        QLabel#rubyMark { color: @accent@; font-size: 15px; font-weight: bold; }
        QLabel#rubyTitle { color: @text@; font-size: 12px; font-weight: 700; letter-spacing: 0.5px; }
        QLabel#rubyTitleSep { color: @title-divider@; font-size: 13px; margin: 0 4px; }
        QToolButton#windowControl, QToolButton#windowClose {
            border: none;
            border-radius: 0px;
            padding: 0;
            font-size: 14px;
            color: @title-control@;
            background: transparent;
        }
        QToolButton#windowControl:hover {
            background: @raised@;
            color: @text@;
        }
        QToolButton#windowClose:hover {
            background: #e81123;
            color: #ffffff;
        }

        QMainWindow::separator {
            background: @divider@;
            width: 2px;
            height: 2px;
        }

        QMainWindow::separator:hover {
            background: @accent@;
        }

        /* Tooltips */
        QToolTip {
            background-color: @raised@;
            color: @text@;
            border: 1px solid @focus@;
            border-radius: 6px;
            padding: 6px 10px;
            font-size: 11px;
        }

        /* Dock Widgets */
        QDockWidget {
            background-color: @surface@;
            color: @text@;
            border: 1px solid @divider@;
        }

        QDockWidget::title {
            background-color: @canvas@;
            color: @muted@;
            text-align: left;
            padding: 6px 10px;
            border-bottom: 1px solid @divider@;
            font-weight: 600;
            font-size: 11px;
            letter-spacing: 0.5px;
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
            background-color: @raised@;
        }

        /* Menu Bar */
        QMenuBar {
            background-color: @canvas@;
            color: @text@;
            border-bottom: 1px solid @divider@;
            padding: 2px 6px;
        }

        QMenuBar::item {
            background: transparent;
            padding: 4px 8px;
            border-radius: 4px;
        }

        QMenuBar::item:selected {
            background-color: @raised@;
        }

        QMenu {
            background-color: @canvas@;
            color: @text@;
            border: 1px solid @divider@;
            border-radius: 6px;
            padding: 4px;
        }

        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 4px;
        }

        QMenu::item:selected {
            background-color: @accent@;
            color: #ffffff;
        }

        QMenu::separator {
            height: 1px;
            background: @divider@;
            margin: 4px 8px;
        }

        /* ToolBar */
        QToolBar {
            background-color: @canvas@;
            border-bottom: 1px solid @divider@;
            spacing: 4px;
            padding: 4px;
        }

        QToolButton {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 4px;
            padding: 4px 8px;
            color: @text@;
        }

        QToolButton:hover {
            background-color: @raised@;
            border-color: @divider@;
        }

        QToolButton:pressed {
            background-color: @hover@;
        }

        QToolButton:checked {
            background-color: @selection@;
            border-color: @divider@;
            color: @selected-text@;
        }

        /* Status Bar */
        QStatusBar {
            background-color: @canvas@;
            color: @muted@;
            border-top: 1px solid @divider@;
            font-size: 11px;
        }

        QStatusBar QLabel {
            color: @text@;
            font-size: 11px;
            font-weight: 500;
        }

        /* Push Buttons */
        QPushButton {
            background-color: @raised@;
            color: @text@;
            border: 1px solid @divider@;
            border-radius: 4px;
            padding: 6px 14px;
            font-weight: 500;
        }

        QPushButton:hover {
            background-color: @hover@;
            border-color: @focus@;
        }

        QPushButton:pressed {
            background-color: @canvas@;
        }

        QPushButton:disabled {
            background-color: @canvas@;
            color: @disabled@;
            border-color: @divider@;
        }

        /* Brand Action Button */
        QPushButton#brandButton {
            background-color: @accent@;
            color: #ffffff;
            border: 1px solid @accent@;
        }

        QPushButton#brandButton:hover {
            background-color: @accent-hover@;
        }

        QPushButton#brandButton:pressed {
            background-color: @accent-pressed@;
        }

        /* Input Controls */
        QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {
            background-color: @canvas@;
            color: @text@;
            border: 1px solid @divider@;
            border-radius: 4px;
            padding: 4px 8px;
        }

        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
            border: 1px solid @accent@;
        }

        /* Tree & List Views (Scene Hierarchy, Asset Browser) */
        QTreeView, QListView, QTableView {
            background-color: @canvas@;
            color: @text@;
            border: 1px solid @divider@;
            border-radius: 4px;
            show-decoration-selected: 1;
        }

        QTreeView::item, QListView::item {
            padding: 4px 6px;
            border-radius: 3px;
        }

        QTreeView::item:hover, QListView::item:hover {
            background-color: @raised@;
        }

        QTreeView::item:selected, QListView::item:selected, QTableView::item:selected {
            background-color: @hover@;
            color: @selected-text@;
        }

        QHeaderView::section {
            background-color: @surface@;
            color: @muted@;
            padding: 4px 8px;
            border: none;
            border-right: 1px solid @divider@;
            border-bottom: 1px solid @divider@;
            font-weight: 600;
        }

        /* Tab Widget */
        QTabWidget::pane {
            border: 1px solid @divider@;
            background-color: @surface@;
            top: -1px;
        }

        QTabBar::tab {
            background-color: @canvas@;
            color: @muted@;
            border: 1px solid @divider@;
            border-bottom: none;
            padding: 6px 14px;
            margin-right: 2px;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
        }

        QTabBar::tab:hover {
            background-color: @raised@;
            color: @text@;
        }

        QTabBar::tab:selected {
            background-color: @surface@;
            color: @text@;
            border-bottom: 1px solid @surface@;
            font-weight: 500;
        }

        /* Scrollbars (Sleek minimalist dark) */
        QScrollBar:vertical {
            background-color: @canvas@;
            width: 10px;
            margin: 0px;
        }

        QScrollBar::handle:vertical {
            background-color: @raised@;
            min-height: 20px;
            border-radius: 5px;
            margin: 2px;
        }

        QScrollBar::handle:vertical:hover {
            background-color: @focus@;
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }

        QScrollBar:horizontal {
            background-color: @canvas@;
            height: 10px;
            margin: 0px;
        }

        QScrollBar::handle:horizontal {
            background-color: @raised@;
            min-width: 20px;
            border-radius: 5px;
            margin: 2px;
        }

        QScrollBar::handle:horizontal:hover {
            background-color: @focus@;
        }

        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }

        /* Splitters */
        QSplitter::handle {
            background-color: @divider@;
        }

        QSplitter::handle:horizontal {
            width: 3px;
        }

        QSplitter::handle:vertical {
            height: 3px;
        }

        QSplitter::handle:hover {
            background-color: @accent@;
        }

        QLabel { background: transparent; }
        QLabel[role="heading"] { font-size: 27px; font-weight: 700; }
        QLabel[role="section"] { font-size: 12px; font-weight: 650; }
        QLabel[role="muted"], QLabel#BottomStatusLabel, QLabel#WorkspaceContext {
            color: @muted@;
        }
        QLabel#BottomStatusLabel, QLabel#WorkspaceContext { padding: 2px 10px; }
        QLabel#BottomStatusLabel[tone="error"] { color: @error@; }
        QLabel#BottomStatusLabel[tone="warning"] { color: @warning@; }
        QLabel#BottomStatusLabel[tone="success"] { color: @success@; }
        QLabel#BottomStatusLabel[tone="info"] { color: @info@; }
        QLabel[role="workspaceNotice"] { color: @muted@; padding: 24px; font-size: 13px; }
        QLabel[role="chip"] { background: @hover@; color: @text@; border-radius: 4px; padding: 2px 7px; }
        QLabel[role="error"] { color: @error@; }
        QLabel[role="warning"], QCheckBox[role="warning"] { color: @warning@; }
        QLabel[role="callout"] {
            background: @raised@; color: @text@; border-radius: 4px; padding: 6px;
        }
        QWidget#rubyTitleBar QMenuBar {
            border: 0; background: transparent;
        }
        QWidget#rubyTitleBar QPushButton { padding: 2px 10px; }
        QWidget#modelTopBar, QWidget#SourceStatusBar, QWidget#SceneOutlinerHeader,
        QWidget#scmapToolbar, QWidget#gdataHeader {
            background: @canvas@; border-bottom: 1px solid @divider@;
        }
        QWidget#scmapToolbar QPushButton:checked {
            background: @selection@; border-color: @focus@;
        }
        QLabel#TexturePreview { background: @canvas@; border: 1px solid @divider@; }
        QSlider#AudioSeek::groove:horizontal { height: 4px; background: @divider@; border-radius: 2px; }
        QSlider#AudioSeek::sub-page:horizontal { background: @accent@; border-radius: 2px; }
        QSlider#AudioSeek::handle:horizontal {
            width: 12px; margin: -4px 0; border-radius: 6px; background: @text@;
        }
        QToolBar#StudioLeftRail {
            background: @canvas@; border: 0; border-right: 1px solid @divider@; padding: 4px;
            spacing: 3px;
        }
        QToolBar#StudioLeftRail QWidget#ActivityBarSpacer { background: transparent; }
        QToolBar#StudioLeftRail QToolButton {
            padding: 0; min-width: 32px; min-height: 32px; border-radius: 5px;
        }
        QToolBar#StudioLeftRail QToolButton:checked {
            background: @selection@; border: 1px solid @focus@;
        }
        QTabBar#DocumentTabs, QTabBar#WorkspaceViewTabs {
            background: @canvas@;
        }
        QTabBar#DocumentTabs::tab {
            background: @canvas@; border: 0; border-right: 1px solid @divider@;
            border-top: 2px solid transparent; border-radius: 0; margin: 0; padding: 6px 12px;
            min-height: 20px;
        }
        QTabBar#DocumentTabs::tab:hover {
            background: @raised@;
        }
        QTabBar#DocumentTabs::tab:selected {
            background: @surface@; border-top-color: @accent@; color: @text@;
        }
        QTabWidget#WorkspaceModes::pane { top: 0; border: 0; border-top: 1px solid @divider@; }
        QTabBar#WorkspaceViewTabs::tab {
            background: @surface@; border: 0; border-bottom: 2px solid transparent;
            border-radius: 0; padding: 5px 12px; margin: 0;
        }
        QTabBar#WorkspaceViewTabs::tab:hover { background: @raised@; }
        QTabBar#WorkspaceViewTabs::tab:selected { border-bottom-color: @accent@; color: @text@; }
        QTreeWidget#SceneObjectList, QListWidget#SceneObjectList {
            border: 0; alternate-background-color: @raised@;
        }
        QTreeWidget#SceneObjectList::item:selected, QListWidget#SceneObjectList::item:selected {
            background: @selection@; color: @selected-text@;
        }
        QLabel#InspectorSelection { font-size: 14px; font-weight: 700; }
        QToolButton[role="sectionDisclosure"], QToolButton[role="sectionDisclosure"]:checked {
            background: @raised@; color: @text@;
            border: 1px solid transparent; border-bottom-color: @divider@;
            text-align: left; font-weight: 600; padding: 4px 7px;
        }
        QToolButton[role="sectionDisclosure"]:hover,
        QToolButton[role="sectionDisclosure"]:checked:hover { background: @hover@; }
        QToolButton[role="sectionDisclosure"]:focus,
        QToolButton[role="sectionDisclosure"]:checked:focus { border-color: @focus@; }
        QGroupBox[inspectorSection="true"] {
            border: 0; margin: 0; padding: 0;
        }
        QFrame#ThemeChoice { background: @raised@; border: 1px solid @divider@; border-radius: 4px; }
        QFrame#ThemeChoice QLabel, QFrame#ThemeChoice QRadioButton { background: transparent; }
        QFrame#ThemeChoice QRadioButton { font-weight: 600; spacing: 7px; }
        QFrame#ThemeChoice QRadioButton::indicator {
            width: 12px; height: 12px; border: 1px solid @muted@;
            border-radius: 7px; background: @canvas@;
        }
        QFrame#ThemeChoice QRadioButton::indicator:checked { background: @focus@; border-color: @focus@; }
        QFrame#ThemeChoice QRadioButton::indicator:focus, QFrame#ThemeChoice QRadioButton::indicator:hover {
            border-color: @text@;
        }
        QPushButton[role="compact"], QToolButton[role="compact"] { padding: 4px 8px; }
        QComboBox QLineEdit, QComboBox QLineEdit:focus { border: 0; padding: 0; background: transparent; }
        QTreeWidget#SceneComponentTree::item { padding: 3px 4px; }
        QLabel[role="pageTitle"] { font-size: 19px; font-weight: 700; }
        QLabel[role="settingHeading"] { font-size: 13px; font-weight: 650; }
        QListWidget#RubyOptionsNavigation { background: @canvas@; border: 0; padding: 5px; }
        QListWidget#RubyOptionsNavigation::item { padding: 7px 9px; border-radius: 3px; }
        QListWidget#RubyOptionsNavigation::item:selected { background: @selection@; color: @selected-text@; }
        QTextBrowser#EngineDocBody { background: @canvas@; border: 1px solid @divider@; padding: 8px; }
        QLabel#EditorBreadcrumb {
            background: @raised@; color: @muted@; border-bottom: 1px solid @divider@;
            padding: 2px 10px; font-size: 11px;
        }
        QLabel#SourceCompletionDetail {
            background: @raised@; color: @text@; border: 1px solid @divider@;
            border-radius: 4px; padding: 8px 10px;
        }
        QFrame#TerrainVertexCard { border: 1px solid @divider@; border-radius: 4px; }
        QWidget#ViewportToolbar, QWidget#modelTopBar {
            background: @surface@; border-bottom: 1px solid @divider@;
        }
        QWidget#ViewportToolbar QToolButton, QWidget#modelTopBar QToolButton,
        QWidget#modelTopBar QPushButton { padding: 3px 7px; }
        QWidget#ViewportToolbar QToolButton:disabled, QWidget#modelTopBar QToolButton:disabled {
            color: @disabled@;
        }
        QToolButton#SimPlay:checked { color: @success@; }
        QFrame[frameShape="4"], QFrame[frameShape="5"] { color: @divider@; }
        QAbstractButton:focus { border-color: @focus@; }
        QPushButton[class="primary"], QToolButton[class="primary"] {
            background: @primary@; color: white; border: 1px solid @primary@;
        }
        QPushButton[class="primary"]:hover, QToolButton[class="primary"]:hover {
            background: @primary-hover@; border-color: @primary-hover@;
        }
        QPushButton[class="primary"]:disabled, QToolButton[class="primary"]:disabled {
            background: @canvas@; color: @disabled@; border-color: @divider@;
        }
        QPushButton[class="danger"] { color: @error@; }
        QPushButton#WorkspaceSearch { color: @muted@; background: @raised@; border-color: @divider@; }
        QWidget#RubyFindBar { background: @raised@; border: 1px solid @divider@; border-radius: 6px; }
        QDialog#SearchEverywhere { background: @canvas@; border: 1px solid @focus@; }
        QDialog#SearchEverywhere QListWidget::item { padding: 6px 9px; }
        QDialog#SearchEverywhere QListWidget::item:selected { background: @selection@; }
        QListView#SourceCompletion { background: @canvas@; padding: 2px; }
        QListView#SourceCompletion::item { padding: 2px 6px; }
        QPlainTextEdit[role="output"] {
            background: @canvas@; border: 0; padding: 6px;
            font-family: monospace; selection-background-color: @selection@;
        }
        QLineEdit[role="command"] { font-family: monospace; }
        QLabel[role="prompt"] { font-family: monospace; color: @success@; }
        QLabel[role="outputState"] { background: @raised@; color: @muted@; border-radius: 3px; padding: 2px 6px; }
        QLabel[role="outputState"][state="running"] { color: @success@; }
        QLabel[role="outputState"][state="error"] { color: @error@; }
    )");
    const struct { const char* token; const char* color; } colors[] = {
        {"@surface@", p.bg_dark},
        {"@text@", p.text_primary},
        {"@divider@", p.border},
        {"@accent@", p.accent},
        {"@canvas@", p.bg_darkest},
        {"@raised@", p.bg_medium},
        {"@hover@", p.bg_light},
        {"@muted@", p.text_secondary},
        {"@focus@", p.border_active},
        {"@disabled@", p.text_disabled},
        {"@accent-hover@", p.accent_hover},
        {"@accent-pressed@", p.accent_active},
        {"@title@", p.title_bar_bg},
        {"@title-divider@", p.title_bar_sep},
        {"@title-control@", p.title_control_color},
        {"@selected-text@", p.text_selected},
        {"@selection@", p.bg_highlight},
        {"@error@", p.error},
        {"@primary@", primary_fill(p)},
        {"@success@", p.success},
        {"@warning@", p.warning},
        {"@info@", p.info},
    };
    style.replace(QStringLiteral("@primary-hover@"), QColor(primary_fill(p)).lighter(118).name());
    for (const auto& color : colors)
        style.replace(QLatin1StringView(color.token), QLatin1StringView(color.color));

    return style
    + QStringLiteral(
        "QTabBar::close-button { image: url(%1); margin-left: 6px; padding: 2px; }"
        "QTabBar::close-button:hover { image: url(%2); background: #D63447; border-radius: 4px; }"
    ).arg(StudioTheme::tab_close_icon_path(), StudioTheme::tab_close_hover_icon_path());
}

inline QString get_theme_stylesheet(ThemeId id) {
    return generate_stylesheet(get_palette(id));
}

// Backwards-compatible call for studio dark stylesheet
inline QString get_studio_stylesheet() {
    return get_theme_stylesheet(ThemeId::DarkStudio);
}

// ── Theme State & Persistence ───────────────────────────────────────────────

inline constexpr const char* kAppliedThemeProperty = "rubyStudioAppliedTheme";

inline ThemeId get_current_theme() {
    bool valid = false;
    const int value = QSettings().value("ruby_gg/theme").toInt(&valid);
    if (valid) {
        for (const auto id : kThemeChoices)
            if (static_cast<int>(id) == value)
                return id;
    }
    return ThemeId::CodeDark;
}

inline const ThemePalette& active_palette() {
    const auto applied = qApp ? qApp->property(kAppliedThemeProperty) : QVariant();
    return get_palette(applied.isValid() ? static_cast<ThemeId>(applied.toInt()) : get_current_theme());
}

inline void set_current_theme(ThemeId id) {
    QSettings settings;
    settings.setValue("ruby_gg/theme", static_cast<int>(id));
}

inline void apply_theme(ThemeId id) {
    set_current_theme(id);
    if (qApp) {
        qApp->setProperty(kAppliedThemeProperty, static_cast<int>(id));
        const auto& colors = get_palette(id);
        QPalette palette = qApp->palette();
        palette.setColor(QPalette::Window, QColor(colors.bg_dark));
        palette.setColor(QPalette::Base, QColor(colors.bg_darkest));
        palette.setColor(QPalette::AlternateBase, QColor(colors.bg_medium));
        palette.setColor(QPalette::Button, QColor(colors.bg_medium));
        palette.setColor(QPalette::WindowText, QColor(colors.text_primary));
        palette.setColor(QPalette::Text, QColor(colors.text_primary));
        palette.setColor(QPalette::Link, QColor(colors.info));
        palette.setColor(QPalette::ButtonText, QColor(colors.text_primary));
        palette.setColor(QPalette::Highlight, QColor(colors.bg_highlight));
        palette.setColor(QPalette::HighlightedText, QColor(colors.text_selected));
        palette.setColor(QPalette::PlaceholderText, QColor(colors.text_secondary));
        palette.setColor(QPalette::Mid, QColor(colors.border));
        palette.setColor(QPalette::Dark, QColor(colors.bg_darkest));
        palette.setColor(QPalette::ToolTipBase, QColor(colors.bg_medium));
        palette.setColor(QPalette::ToolTipText, QColor(colors.text_primary));
        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(colors.text_disabled));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(colors.text_disabled));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(colors.text_disabled));
        qApp->setPalette(palette);
        qApp->setStyleSheet(get_theme_stylesheet(id));
    }
}

inline void init_theme() {
    ThemeId id = get_current_theme();
    apply_theme(id);
}

} // namespace ruby::theme
