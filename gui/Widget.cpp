#include "Widget.h"

Widget::Widget(rl::Rectangle bounds) : bounds(bounds) {}

Widget::~Widget() {}

bool Widget::isHovered() const {
    return rl::CheckCollisionPointRec(rl::GetMousePosition(), bounds);
}

rl::Rectangle Widget::getBounds() const {
    return bounds;
}

void Widget::setBounds(rl::Rectangle newBounds) {
    bounds = newBounds;
}
