#pragma once
// ============================================================================
// studio_theme.h — Android Studio / IntelliJ Dark Theme for Swordigo Studio
// ============================================================================

#include <QString>
#include <QColor>
#include <QPixmap>
#include <QIcon>
#include <QFont>

class StudioTheme {
public:
    // Ruby GG Gaming Aesthetic Palette (Dark Obsidian, Ruby Crimson & Cyan Neon)
    static constexpr const char* COLOR_BG_OBSIDIAN    = "#0A0D14";
    static constexpr const char* COLOR_BG_MAIN        = "#0D1117";
    static constexpr const char* COLOR_BG_PANEL       = "#101520";
    static constexpr const char* COLOR_BG_CARD        = "#161D2A";
    static constexpr const char* COLOR_BG_CARD_HOVER  = "#1C2535";
    static constexpr const char* COLOR_BG_INPUT       = "#0C1018";
    static constexpr const char* COLOR_BORDER         = "#1F2838";
    static constexpr const char* COLOR_BORDER_HOVER   = "#2E3B50";
    static constexpr const char* COLOR_BORDER_ACTIVE  = "#E94560";
    static constexpr const char* COLOR_ACCENT         = "#E94560"; // Ruby GG signature crimson
    static constexpr const char* COLOR_ACCENT_HOVER   = "#FF5778";
    static constexpr const char* COLOR_ACCENT_ACTIVE  = "#D63447";
    static constexpr const char* COLOR_ACCENT_ALT     = "#00D2FF"; // Cyberpunk / Cyan neon
    static constexpr const char* COLOR_TEXT_PRIMARY   = "#F0F6FC";
    static constexpr const char* COLOR_TEXT_MUTED     = "#8B949E";
    static constexpr const char* COLOR_TEXT_DIM       = "#556070";
    static constexpr const char* COLOR_SUCCESS        = "#22C55E";
    static constexpr const char* COLOR_WARNING        = "#F59E0B";
    static constexpr const char* COLOR_ERROR          = "#EF4444";
    static constexpr const char* COLOR_GOLD           = "#F1C40F";

    static void init_fonts();
    static QString inter_font_path();
    static QFont fa_font(int pixel_size = 14);
    static QIcon fa_icon(const char* utf8, QColor color = QColor(188, 190, 196), int size = 16);
    static QPixmap fa_pixmap(const char* utf8, QColor color = QColor(188, 190, 196), int size = 16);
    static QString stylesheet();
    static QPixmap app_logo(int size = 32);
    static QString tab_close_icon_path();
    static QString tab_close_hover_icon_path();

private:
    static QString s_fa_family;
    static bool s_fonts_loaded;
};
