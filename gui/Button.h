#ifndef GUI_BUTTON_H
#define GUI_BUTTON_H

#include <string>

#include "Widget.h"

enum class ButtonStyle { NORMAL, PRIMARY, DANGER };

// OOP: single inheritance — a Button is a Widget (and so, through Widget, an sf::Drawable)
class Button : public Widget {
private:
    std::string label;
    ButtonStyle style;
    bool enabled;
    bool selected;  // for choice buttons (White/Black, Easy/Medium/Hard): the chosen one gets a gold border
    bool clicked;   // true right after the event that clicked it

protected:
    // OOP: function overriding — sf::Drawable::draw, called by window.draw(button)
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

public:
    Button(sf::FloatRect bounds, const std::string& label, ButtonStyle style = ButtonStyle::NORMAL);

    // OOP: function overriding — a button's own reaction to the mouse
    void handleEvent(const sf::Event& event, sf::Vector2f mouse) override;

    bool wasClicked() const;
    void setEnabled(bool value);
    bool isEnabled() const;
    void setSelected(bool value);
    void setLabel(const std::string& newLabel);
};

#endif
