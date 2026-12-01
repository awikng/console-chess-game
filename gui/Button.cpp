#include "Button.h"
#include "Ui.h"

Button::Button(rl::Rectangle bounds, const std::string& label, ButtonStyle style)
    : Widget(bounds), label(label), style(style), enabled(true), clicked(false) {}

void Button::update() {
    clicked = enabled && isHovered() && rl::IsMouseButtonPressed(rl::MOUSE_BUTTON_LEFT);
}

void Button::draw() const {
    bool hover = enabled && isHovered();
    rl::Color background = hover ? Ui::BUTTON_HOVER : Ui::BUTTON;
    if (style == ButtonStyle::PRIMARY) {
        background = hover ? Ui::BUTTON_PRIMARY_HOVER : Ui::BUTTON_PRIMARY;
    } else if (style == ButtonStyle::DANGER) {
        background = hover ? Ui::BUTTON_DANGER_HOVER : Ui::BUTTON_DANGER;
    }
    if (!enabled) {
        background = Ui::DISABLED;
    }

    rl::DrawRectangleRounded(bounds, 0.3f, 8, background);
    float fontSize = bounds.height * 0.45f;
    Ui::textCentered(label, bounds, fontSize, enabled ? Ui::TEXT : Ui::TEXT_DIM, true);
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

void Button::setLabel(const std::string& newLabel) {
    label = newLabel;
}
