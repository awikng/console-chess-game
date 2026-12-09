#ifndef GUI_WIDGET_H
#define GUI_WIDGET_H

#include <SFML/Graphics.hpp>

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

#endif
