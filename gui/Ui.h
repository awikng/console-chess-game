#ifndef GUI_UI_H
#define GUI_UI_H

#include <string>

#include <SFML/Graphics.hpp>

// The look of the whole GUI in one place: fonts, colours and drawing helpers.
// OOP: static members — there is only one look, so everything is static (no Ui object is ever made)
class Ui {
private:
    // The fonts are made with new in loadFonts() and deleted in unloadFonts(), while the window is still
    // open. (SFML objects that live until the very end of the program can crash it on exit.)
    static sf::Font* regularFont;
    static sf::Font* boldFont;
    static float renderScale;  // window pixels per canvas unit (see setRenderScale)

    static sf::Text makeText(const std::string& text, float size, sf::Color color, bool bold);

public:
    // Virtual canvas size. The window can be resized; everything is scaled to fit.
    static constexpr float WIDTH = 1000.0f;
    static constexpr float HEIGHT = 680.0f;

    // Colours (defined in Ui.cpp)
    static const sf::Color BACKGROUND;
    static const sf::Color LETTERBOX;  // the empty bars around the canvas when the window shape differs
    static const sf::Color PANEL;
    static const sf::Color PANEL_LIGHT;
    static const sf::Color BORDER;
    static const sf::Color TEXT;
    static const sf::Color TEXT_DIM;
    static const sf::Color ACCENT;
    static const sf::Color ERROR_TEXT;
    static const sf::Color OK_TEXT;

    static const sf::Color LIGHT_SQUARE;
    static const sf::Color DARK_SQUARE;
    static const sf::Color LAST_MOVE;
    static const sf::Color SELECTED;
    static const sf::Color TARGET;
    static const sf::Color HOVER;
    static const sf::Color CHECK;
    static const sf::Color CHECK_PANEL;

    static const sf::Color BUTTON;
    static const sf::Color BUTTON_HOVER;
    static const sf::Color BUTTON_PRIMARY;
    static const sf::Color BUTTON_PRIMARY_HOVER;
    static const sf::Color BUTTON_DANGER;
    static const sf::Color BUTTON_DANGER_HOVER;
    static const sf::Color DISABLED;
    static const sf::Color SHADE;  // darkens the screen behind a dialog

    // Loads DejaVu Sans (assets/). The font files are built into chess_gui.exe (gui/chess_gui.rc),
    // so the exe works on its own; if that fails they are read from the assets folder.
    static bool loadFonts();
    static void unloadFonts();  // call before the window closes

    // Text is made at the real pixel size of the window, so it stays sharp when the window is maximised
    static void setRenderScale(float scale);

    static void text(sf::RenderTarget& target, const std::string& text, float x, float y, float size,
                     sf::Color color, bool bold = false);
    static void textCentered(sf::RenderTarget& target, const std::string& text, sf::FloatRect box, float size,
                             sf::Color color, bool bold = false);
    static float textWidth(const std::string& text, float size, bool bold = false);

    // SFML has no rounded rectangles, so we build one from a convex shape (corner arcs).
    // roundness: 0 = square corners, 1 = the short side is a full half-circle
    static void roundedRect(sf::RenderTarget& target, sf::FloatRect box, float roundness, sf::Color fill,
                            sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.0f);
    static void rect(sf::RenderTarget& target, sf::FloatRect box, sf::Color fill);
    static void panel(sf::RenderTarget& target, sf::FloatRect box, sf::Color color);  // rounded box, thin border

    static void showError(const std::string& message);  // a message box (Windows) when the GUI cannot start
};

#endif
