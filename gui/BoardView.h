#ifndef GUI_BOARDVIEW_H
#define GUI_BOARDVIEW_H

#include <vector>

#include <SFML/Graphics.hpp>

#include "../Board.h"
#include "../Position.h"

// What to highlight on the board this frame
struct BoardHighlights {
    Position selected;                // the piece the player clicked
    std::vector<Position> targets;    // where that piece may move
    Position lastFrom;                // the last move's two squares
    Position lastTo;
    Position kingInCheck;             // shown in red
    Position hover;                   // the square under the mouse (invalid = none)
};

// Draws a Board (it only READS the board; the game logic stays in Board and GuiGame)
// and turns mouse positions into squares.
// OOP: inheritance from a library class — a BoardView IS an sf::Drawable, so GuiGame can write window.draw(boardView)
class BoardView : public sf::Drawable {
private:
    float left;
    float top;
    float squareSize;
    const Board* board;           // the board to show (not owned: GuiGame owns it)
    BoardHighlights highlights;

    void drawSquares(sf::RenderTarget& target) const;
    void drawCoordinates(sf::RenderTarget& target) const;
    void drawPieces(sf::RenderTarget& target) const;
    void drawTargets(sf::RenderTarget& target) const;

protected:
    // OOP: function overriding — sf::Drawable::draw, called by window.draw(boardView)
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

public:
    BoardView(float left, float top, float squareSize);

    void setBoard(const Board* boardToShow);
    void setHighlights(const BoardHighlights& newHighlights);

    sf::FloatRect squareRect(Position pos) const;
    sf::Vector2f squareCenter(Position pos) const;
    Position squareAt(sf::Vector2f point) const;  // invalid Position if the point is not on the board
    sf::FloatRect getBounds() const;
};

#endif
