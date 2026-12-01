#ifndef GUI_WIDGET_H
#define GUI_WIDGET_H

#include "RaylibWrapper.h"

// Something on screen that the user can interact with (a button, a text box, ...).
// OOP: abstract class — update() and draw() are pure virtual, so only real widgets can exist
class Widget {
protected:
    rl::Rectangle bounds;  // position and size on the 1000 x 680 canvas

public:
    explicit Widget(rl::Rectangle bounds);

    // OOP: virtual destructor — widgets may be handled through Widget*
    virtual ~Widget();

    // OOP: pure virtual functions — every widget reacts to the mouse/keyboard and draws itself its own way
    virtual void update() = 0;
    virtual void draw() const = 0;

    bool isHovered() const;  // is the mouse over this widget?
    rl::Rectangle getBounds() const;
    void setBounds(rl::Rectangle newBounds);
};

#endif
