#ifndef GUI_BOARDVIEW_H
#define GUI_BOARDVIEW_H

#include <vector>

#include "RaylibWrapper.h"
#include "../Board.h"
#include "../Position.h"

// What to highlight on the board this frame
struct BoardHighlights {
    Position selected;                // the piece the player clicked
    std::vector<Position> targets;    // where that piece may move
    Position lastFrom;                // the last move's two squares
    Position lastTo;
    Position kingInCheck;             // shown in red
};

// Draws a Board (it only READS the board; the game logic stays in Board and GuiGame)
// and turns mouse positions into squares.
class BoardView {
private:
    float left;
    float top;
    float squareSize;

    void drawSquares(const BoardHighlights& highlights) const;
    void drawCoordinates() const;
    void drawTargets(const Board& board, const BoardHighlights& highlights) const;

public:
    BoardView(float left, float top, float squareSize);

    void draw(const Board& board, const BoardHighlights& highlights) const;

    rl::Rectangle squareRect(Position pos) const;
    rl::Vector2 squareCenter(Position pos) const;
    Position squareAt(rl::Vector2 point) const;  // invalid Position if the point is not on the board
    float getSquareSize() const;
    rl::Rectangle getBounds() const;
};

#endif
