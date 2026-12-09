#include "Button.h"
#include "Ui.h"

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
