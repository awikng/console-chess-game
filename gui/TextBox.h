#ifndef GUI_TEXTBOX_H
#define GUI_TEXTBOX_H

#include <string>

#include "Widget.h"

// A one-line box the user can type into (player names, file names).
// Spaces are never accepted: names must be one word (leaderboard.txt format).
// OOP: single inheritance — a TextBox is a Widget (and so, through Widget, an sf::Drawable)
class TextBox : public Widget {
private:
    std::string text;
    std::string placeholder;  // grey hint shown while the box is empty
    size_t maxLength;
    bool focused;
    sf::Clock blinkClock;     // makes the typing cursor blink

protected:
    // OOP: function overriding — sf::Drawable::draw, called by window.draw(textBox)
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

public:
    TextBox(sf::FloatRect bounds, const std::string& placeholder, size_t maxLength);

    // OOP: function overriding — a text box reacts to clicks and typing
    void handleEvent(const sf::Event& event, sf::Vector2f mouse) override;

    std::string getText() const;
    void setText(const std::string& newText);
    bool isFocused() const;
    void setFocused(bool value);
};

#endif
