#ifndef GUI_TEXTBOX_H
#define GUI_TEXTBOX_H

#include <string>

#include "Widget.h"

// A one-line box the user can type into (player names, file names).
// Spaces are never accepted: names must be one word (leaderboard.txt format).
// OOP: single inheritance — a TextBox is a Widget
class TextBox : public Widget {
private:
    std::string text;
    std::string placeholder;  // grey hint shown while the box is empty
    size_t maxLength;
    bool focused;

public:
    TextBox(rl::Rectangle bounds, const std::string& placeholder, size_t maxLength);

    // OOP: function overriding — a text box reacts to typing, and draws a blinking cursor
    void update() override;
    void draw() const override;

    std::string getText() const;
    void setText(const std::string& newText);
    bool isFocused() const;
    void setFocused(bool value);
};

#endif
