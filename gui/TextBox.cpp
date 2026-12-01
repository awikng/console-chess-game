#include "TextBox.h"
#include "Ui.h"

#include <cmath>

TextBox::TextBox(rl::Rectangle bounds, const std::string& placeholder, size_t maxLength)
    : Widget(bounds), text(""), placeholder(placeholder), maxLength(maxLength), focused(false) {}

void TextBox::update() {
    // A click inside focuses the box; a click anywhere else unfocuses it
    if (rl::IsMouseButtonPressed(rl::MOUSE_BUTTON_LEFT)) {
        focused = isHovered();
    }
    if (!focused) {
        return;
    }

    // Typed characters (raylib queues them; 0 means "no more this frame")
    int key = rl::GetCharPressed();
    while (key > 0) {
        bool printable = (key > 32 && key < 127);  // visible ASCII, no space
        if (printable && text.size() < maxLength) {
            text += static_cast<char>(key);
        }
        key = rl::GetCharPressed();
    }

    // Backspace, also when held down
    bool backspace = rl::IsKeyPressed(rl::KEY_BACKSPACE) || rl::IsKeyPressedRepeat(rl::KEY_BACKSPACE);
    if (backspace && !text.empty()) {
        text.pop_back();
    }
}

void TextBox::draw() const {
    rl::DrawRectangleRounded(bounds, 0.2f, 8, Ui::PANEL_LIGHT);
    rl::DrawRectangleRoundedLinesEx(bounds, 0.2f, 8, focused ? 2.0f : 1.0f, focused ? Ui::ACCENT : Ui::BORDER);

    float fontSize = bounds.height * 0.5f;
    float textX = bounds.x + 12.0f;
    float textY = bounds.y + (bounds.height - fontSize) / 2.0f;
    if (text.empty() && !focused) {
        Ui::text(placeholder, textX, textY, fontSize, Ui::TEXT_DIM);
        return;
    }
    Ui::text(text, textX, textY, fontSize, Ui::TEXT);

    // Blinking cursor after the last letter
    bool cursorOn = std::fmod(rl::GetTime(), 1.0) < 0.5;
    if (focused && cursorOn) {
        float cursorX = textX + Ui::textWidth(text, fontSize) + 2.0f;
        rl::DrawRectangleRec(rl::Rectangle{cursorX, textY, 2.0f, fontSize}, Ui::TEXT);
    }
}

std::string TextBox::getText() const {
    return text;
}

void TextBox::setText(const std::string& newText) {
    text = newText.substr(0, maxLength);
}

bool TextBox::isFocused() const {
    return focused;
}

void TextBox::setFocused(bool value) {
    focused = value;
}
