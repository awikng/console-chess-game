#ifndef GUI_PIECEART_H
#define GUI_PIECEART_H

#include "RaylibWrapper.h"

// Draws our own simple chess pieces with basic shapes (rectangles, circles, triangles).
// No image files are needed, and the pieces stay sharp at any size.
// OOP: static member functions — drawing needs no object, so PieceArt is used as PieceArt::draw(...)
class PieceArt {
public:
    // symbol: 'P','N','B','R','Q','K' = White, lowercase = Black (the same letters as Piece::getSymbol())
    static void draw(char symbol, rl::Vector2 center, float size);
};

#endif
