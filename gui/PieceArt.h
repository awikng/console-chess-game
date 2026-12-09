#ifndef GUI_PIECEART_H
#define GUI_PIECEART_H

#include <SFML/Graphics.hpp>

// Our own chess pieces, drawn with simple shapes (rectangles, circles, triangles). No image files.
// At startup each of the 12 pieces is drawn ONCE, big, into a texture. After that a piece on the board is
// just that picture, scaled to the size we need (smooth, and much faster than drawing all the shapes again).
// OOP: static members — the 12 pictures are shared by the whole program, so PieceArt is used as PieceArt::draw(...)
class PieceArt {
private:
    static const int TEXTURE_SIZE = 256;  // pixels
    // Made with new in load() and deleted in unload(), while the window is still open
    static sf::Texture* textures[12];     // index: see textureIndex()

    static int textureIndex(char symbol);

public:
    static bool load();    // call after the window is open
    static void unload();  // call before the window closes

    // symbol: 'P','N','B','R','Q','K' = White, lowercase = Black (the same letters as Piece::getSymbol())
    static void draw(sf::RenderTarget& target, char symbol, sf::Vector2f center, float size);
};

#endif
