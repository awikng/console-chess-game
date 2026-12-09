// Widgets.cpp - the code of the controls declared in Widgets.h: Widget, Button, TextBox

#include "Widgets.h"
#include "Ui.h"

// =============================================================================================
//  Widget
// =============================================================================================

Widget::Widget(sf::FloatRect bounds) : bounds(bounds), hovered(false) {}

Widget::~Widget() {}

void Widget::updateHover(sf::Vector2f mouse) {
    hovered = bounds.contains(mouse);
}

bool Widget::isHovered() const {
    return hovered;
}

sf::FloatRect Widget::getBounds() const {
    return bounds;
}

void Widget::setBounds(sf::FloatRect newBounds) {
    bounds = newBounds;
}

// =============================================================================================
//  Button
// =============================================================================================

Button::Button(sf::FloatRect bounds, const std::string& label, ButtonStyle style)
    : Widget(bounds), label(label), style(style), enabled(true), selected(false), clicked(false) {}

void Button::handleEvent(const sf::Event& event, sf::Vector2f mouse) {
    clicked = false;
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        clicked = enabled && bounds.contains(mouse);
    }
}

void Button::draw(sf::RenderTarget& target, sf::RenderStates) const {
    bool hover = enabled && hovered;
    sf::Color background = hover ? Ui::BUTTON_HOVER : Ui::BUTTON;
    if (style == ButtonStyle::PRIMARY) {
        background = hover ? Ui::BUTTON_PRIMARY_HOVER : Ui::BUTTON_PRIMARY;
    } else if (style == ButtonStyle::DANGER) {
        background = hover ? Ui::BUTTON_DANGER_HOVER : Ui::BUTTON_DANGER;
    }
    if (!enabled) {
        background = Ui::DISABLED;
    }

    if (selected) {
        Ui::roundedRect(target, bounds, 0.3f, background, Ui::ACCENT, 3.0f);
    } else {
        Ui::roundedRect(target, bounds, 0.3f, background);
    }
    float fontSize = bounds.height * 0.4f;
    while (fontSize > 10 && Ui::textWidth(label, fontSize, true) > bounds.width - 16) {
        fontSize -= 1;  // shrink long labels so they fit inside the button
    }
    Ui::textCentered(target, label, bounds, fontSize, enabled ? Ui::TEXT : Ui::TEXT_DIM, true);
}

bool Button::wasClicked() const {
    return clicked;
}

void Button::setEnabled(bool value) {
    enabled = value;
    if (!enabled) {
        clicked = false;
    }
}

bool Button::isEnabled() const {
    return enabled;
}

void Button::setSelected(bool value) {
    selected = value;
}

void Button::setLabel(const std::string& newLabel) {
    label = newLabel;
}

// =============================================================================================
//  TextBox
// =============================================================================================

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
