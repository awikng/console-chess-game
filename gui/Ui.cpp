#include "Ui.h"

// OOP: static member definitions
rl::Font Ui::regularFont;
rl::Font Ui::boldFont;
bool Ui::fontsLoaded = false;

// Windows' own Segoe UI font looks much better than raylib's tiny pixel font.
// If it is missing (or on another OS) we simply fall back to raylib's built-in font.
void Ui::loadFonts() {
    const char* regularPath = "C:/Windows/Fonts/segoeui.ttf";
    const char* boldPath = "C:/Windows/Fonts/segoeuib.ttf";

    if (rl::FileExists(regularPath) && rl::FileExists(boldPath)) {
        regularFont = rl::LoadFontEx(regularPath, 64, nullptr, 0);
        boldFont = rl::LoadFontEx(boldPath, 64, nullptr, 0);
        // Smooth scaling, because text is drawn at many sizes and the window can be resized
        rl::GenTextureMipmaps(&regularFont.texture);
        rl::GenTextureMipmaps(&boldFont.texture);
        rl::SetTextureFilter(regularFont.texture, rl::TEXTURE_FILTER_TRILINEAR);
        rl::SetTextureFilter(boldFont.texture, rl::TEXTURE_FILTER_TRILINEAR);
        fontsLoaded = true;
    } else {
        regularFont = rl::GetFontDefault();
        boldFont = rl::GetFontDefault();
        fontsLoaded = false;
    }
}

void Ui::unloadFonts() {
    if (fontsLoaded) {
        rl::UnloadFont(regularFont);
        rl::UnloadFont(boldFont);
        fontsLoaded = false;
    }
}

void Ui::text(const std::string& text, float x, float y, float size, rl::Color color, bool bold) {
    rl::Font font = bold ? boldFont : regularFont;
    rl::DrawTextEx(font, text.c_str(), rl::Vector2{x, y}, size, size / 20.0f, color);
}

float Ui::textWidth(const std::string& text, float size, bool bold) {
    rl::Font font = bold ? boldFont : regularFont;
    return rl::MeasureTextEx(font, text.c_str(), size, size / 20.0f).x;
}

void Ui::textCentered(const std::string& text, rl::Rectangle box, float size, rl::Color color, bool bold) {
    float x = box.x + (box.width - textWidth(text, size, bold)) / 2.0f;
    float y = box.y + (box.height - size) / 2.0f;
    Ui::text(text, x, y, size, color, bold);
}

void Ui::panel(rl::Rectangle box, rl::Color color) {
    rl::DrawRectangleRounded(box, 0.06f, 8, color);
    rl::DrawRectangleRoundedLinesEx(box, 0.06f, 8, 1.0f, BORDER);
}
