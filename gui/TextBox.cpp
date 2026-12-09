#include "TextBox.h"
#include "Ui.h"

TextBox::TextBox(sf::FloatRect bounds, const std::string& placeholder, size_t maxLength)
    : Widget(bounds), text(""), placeholder(placeholder), maxLength(maxLength), focused(false) {}

void TextBox::handleEvent(const sf::Event& event, sf::Vector2f mouse) {
    // A click inside focuses the box; a click anywhere else unfocuses it
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        focused = bounds.contains(mouse);
        blinkClock.restart();
        return;
    }
    if (!focused) {
        return;
    }

    // A typed character. Only visible ASCII letters, digits and signs; no spaces.
    if (event.type == sf::Event::TextEntered) {
        sf::Uint32 key = event.text.unicode;
        bool printable = (key > 32 && key < 127);
        if (printable && text.size() < maxLength) {
            text += static_cast<char>(key);
            blinkClock.restart();
        }
    }

    // Backspace (holding it down repeats, because Windows repeats the key)
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Backspace && !text.empty()) {
        text.pop_back();
        blinkClock.restart();
    }
}

void TextBox::draw(sf::RenderTarget& target, sf::RenderStates) const {
    Ui::roundedRect(target, bounds, 0.2f, Ui::PANEL_LIGHT, focused ? Ui::ACCENT : Ui::BORDER, focused ? 2.0f : 1.0f);

    float fontSize = bounds.height * 0.45f;
    float textX = bounds.left + 12.0f;
    float textY = bounds.top + (bounds.height - fontSize) / 2.0f;
    if (text.empty() && !focused) {
        Ui::text(target, placeholder, textX, textY, fontSize, Ui::TEXT_DIM);
        return;
    }
    Ui::text(target, text, textX, textY, fontSize, Ui::TEXT);

    // Blinking cursor after the last letter (on for half a second, off for half a second)
    bool cursorOn = blinkClock.getElapsedTime().asMilliseconds() % 1000 < 500;
    if (focused && cursorOn) {
        float cursorX = textX + Ui::textWidth(text, fontSize) + 2.0f;
        Ui::rect(target, sf::FloatRect(cursorX, textY, 2.0f, fontSize), Ui::TEXT);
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
