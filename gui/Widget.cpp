#include "Widget.h"

Widget::Widget(sf::FloatRect bounds) : bounds(bounds), hovered(false) {}

Widget::~Widget() {}

void Widget::updateHover(sf::Vector2f mouse) {
    hovered = bounds.contains(mouse);
}

bool Widget::isHovered() const {
    return hovered;
}

sf::FloatRect Widget::getBounds() const {
    return bounds;
}

void Widget::setBounds(sf::FloatRect newBounds) {
    bounds = newBounds;
}
