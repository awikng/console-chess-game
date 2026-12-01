#ifndef GUI_UI_H
#define GUI_UI_H

#include <string>

#include "RaylibWrapper.h"

// The look of the whole GUI in one place: fonts, colours and text helpers.
// OOP: static members — there is only one look, so everything is static (no Ui object is ever made)
class Ui {
private:
    static rl::Font regularFont;
    static rl::Font boldFont;
    static bool fontsLoaded;  // false = using raylib's built-in font (nothing to unload)

public:
    // Virtual canvas size. The window can be resized; everything is scaled to fit.
    static constexpr float WIDTH = 1000.0f;
    static constexpr float HEIGHT = 680.0f;

    // Colours
    static constexpr rl::Color BACKGROUND{30, 34, 42, 255};
    static constexpr rl::Color PANEL{43, 48, 58, 255};
    static constexpr rl::Color PANEL_LIGHT{55, 61, 73, 255};
    static constexpr rl::Color BORDER{70, 77, 92, 255};
    static constexpr rl::Color TEXT{236, 236, 236, 255};
    static constexpr rl::Color TEXT_DIM{160, 166, 178, 255};
    static constexpr rl::Color ACCENT{232, 178, 76, 255};
    static constexpr rl::Color ERROR_TEXT{240, 110, 100, 255};
    static constexpr rl::Color OK_TEXT{130, 205, 130, 255};

    static constexpr rl::Color LIGHT_SQUARE{235, 216, 182, 255};
    static constexpr rl::Color DARK_SQUARE{177, 133, 99, 255};
    static constexpr rl::Color LAST_MOVE{215, 200, 70, 120};
    static constexpr rl::Color SELECTED{80, 150, 230, 150};
    static constexpr rl::Color TARGET{25, 25, 25, 80};
    static constexpr rl::Color HOVER{255, 255, 255, 45};
    static constexpr rl::Color CHECK{225, 50, 50, 190};

    static constexpr rl::Color BUTTON{64, 71, 86, 255};
    static constexpr rl::Color BUTTON_HOVER{82, 91, 109, 255};
    static constexpr rl::Color BUTTON_PRIMARY{58, 128, 88, 255};
    static constexpr rl::Color BUTTON_PRIMARY_HOVER{72, 152, 106, 255};
    static constexpr rl::Color BUTTON_DANGER{150, 58, 58, 255};
    static constexpr rl::Color BUTTON_DANGER_HOVER{178, 72, 72, 255};
    static constexpr rl::Color DISABLED{52, 56, 66, 255};
    static constexpr rl::Color SHADE{0, 0, 0, 150};  // darkens the screen behind a dialog

    static void loadFonts();    // call after the window is open
    static void unloadFonts();  // call before the window closes

    static void text(const std::string& text, float x, float y, float size, rl::Color color, bool bold = false);
    static void textCentered(const std::string& text, rl::Rectangle box, float size, rl::Color color,
                             bool bold = false);
    static float textWidth(const std::string& text, float size, bool bold = false);
    static void panel(rl::Rectangle box, rl::Color color);  // rounded box with a thin border
};

#endif
