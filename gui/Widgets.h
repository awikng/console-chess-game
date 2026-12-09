#ifndef GUI_WIDGETS_H
#define GUI_WIDGETS_H

// Widgets.h - the controls the user clicks or types into.
// Classes in this file (each one starts at a banner below):
//   Widget    abstract base class, : public sf::Drawable
//   Button    : public Widget   (also: enum class ButtonStyle)
//   TextBox   : public Widget

#include <SFML/Graphics.hpp>
#include <string>

// =============================================================================================
//  Widget
// =============================================================================================

// Something on screen that the user can interact with (a button, a text box, ...).
// OOP: inheritance from a library class — a Widget IS an sf::Drawable, so it can be drawn with window.draw(widget)
// OOP: abstract class — handleEvent() and draw() are pure virtual, so only real widgets can exist
class Widget : public sf::Drawable {
protected:
    sf::FloatRect bounds;  // position and size on the 1000 x 680 canvas
    bool hovered;          // is the mouse over this widget?

public:
    explicit Widget(sf::FloatRect bounds);

    // OOP: virtual destructor — widgets may be handled through Widget*
    virtual ~Widget();

    // OOP: pure virtual function — every widget reacts to the mouse/keyboard its own way.
    // 'mouse' is the mouse position on the canvas (already corrected for window resizing).
    virtual void handleEvent(const sf::Event& event, sf::Vector2f mouse) = 0;

    // (draw(sf::RenderTarget&, sf::RenderStates) const is the pure virtual function inherited from
    //  sf::Drawable; Button and TextBox override it.)

    void updateHover(sf::Vector2f mouse);  // called every frame
    bool isHovered() const;
    sf::FloatRect getBounds() const;
    void setBounds(sf::FloatRect newBounds);
};

// =============================================================================================
//  Button
// =============================================================================================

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

// =============================================================================================
//  TextBox
// =============================================================================================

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
