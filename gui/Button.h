#ifndef GUI_BUTTON_H
#define GUI_BUTTON_H

#include <string>

#include "Widget.h"

enum class ButtonStyle { NORMAL, PRIMARY, DANGER };

// OOP: single inheritance — a Button is a Widget
class Button : public Widget {
private:
    std::string label;
    ButtonStyle style;
    bool enabled;
    bool clicked;  // true for exactly one frame after a click

public:
    Button(rl::Rectangle bounds, const std::string& label, ButtonStyle style = ButtonStyle::NORMAL);

    // OOP: function overriding — a button's own reaction and look
    void update() override;
    void draw() const override;

    bool wasClicked() const;
    void setEnabled(bool value);
    bool isEnabled() const;
    void setLabel(const std::string& newLabel);
};

#endif
