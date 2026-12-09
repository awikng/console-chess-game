#include "BoardView.h"
#include "PieceArt.h"
#include "Ui.h"

#include "../Piece.h"

#include <string>

BoardView::BoardView(float left, float top, float squareSize)
    : left(left), top(top), squareSize(squareSize), board(nullptr) {}

void BoardView::setBoard(const Board* boardToShow) {
    board = boardToShow;
}

void BoardView::setHighlights(const BoardHighlights& newHighlights) {
    highlights = newHighlights;
}

// White is at the bottom: row 7 (rank 8) is drawn at the top of the screen.
sf::FloatRect BoardView::squareRect(Position pos) const {
    float x = left + pos.col * squareSize;
    float y = top + (7 - pos.row) * squareSize;
    return sf::FloatRect(x, y, squareSize, squareSize);
}

sf::Vector2f BoardView::squareCenter(Position pos) const {
    sf::FloatRect box = squareRect(pos);
    return sf::Vector2f(box.left + squareSize / 2.0f, box.top + squareSize / 2.0f);
}

Position BoardView::squareAt(sf::Vector2f point) const {
    if (!getBounds().contains(point)) {
        return Position();
    }
    int col = static_cast<int>((point.x - left) / squareSize);
    int row = 7 - static_cast<int>((point.y - top) / squareSize);
    Position pos(row, col);
    return pos.isValid() ? pos : Position();
}

sf::FloatRect BoardView::getBounds() const {
    return sf::FloatRect(left, top, squareSize * 8, squareSize * 8);
}

void BoardView::draw(sf::RenderTarget& target, sf::RenderStates) const {
    if (board == nullptr) {
        return;
    }
    // Frame around the board
    sf::FloatRect frame = getBounds();
    Ui::roundedRect(target, sf::FloatRect(frame.left - 8, frame.top - 8, frame.width + 16, frame.height + 16), 0.02f,
                    Ui::PANEL_LIGHT);

    drawSquares(target);
    drawCoordinates(target);
    drawPieces(target);
    drawTargets(target);
}

void BoardView::drawSquares(sf::RenderTarget& target) const {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Position pos(row, col);
            sf::FloatRect box = squareRect(pos);
            bool isLight = (row + col) % 2 == 1;  // a1 is a dark square
            Ui::rect(target, box, isLight ? Ui::LIGHT_SQUARE : Ui::DARK_SQUARE);

            // Colour overlays, drawn see-through on top of the square
            if (pos == highlights.lastFrom || pos == highlights.lastTo) {
                Ui::rect(target, box, Ui::LAST_MOVE);
            }
            if (pos == highlights.selected) {
                Ui::rect(target, box, Ui::SELECTED);
            }
            if (pos == highlights.kingInCheck) {
                Ui::rect(target, box, Ui::CHECK);
            }
            if (pos == highlights.hover) {
                Ui::rect(target, box, Ui::HOVER);
            }
        }
    }
}

void BoardView::drawCoordinates(sf::RenderTarget& target) const {
    float fontSize = squareSize * 0.24f;
    for (int i = 0; i < 8; i++) {
        // Files a-h under the board
        std::string file(1, static_cast<char>('a' + i));
        sf::FloatRect below(left + i * squareSize, top + 8 * squareSize + 8, squareSize, fontSize + 6);
        Ui::textCentered(target, file, below, fontSize, Ui::TEXT_DIM, true);

        // Ranks 1-8 to the left of the board
        std::string rank(1, static_cast<char>('1' + i));
        sf::FloatRect beside(left - 34, top + (7 - i) * squareSize, 22, squareSize);
        Ui::textCentered(target, rank, beside, fontSize, Ui::TEXT_DIM, true);
    }
}

void BoardView::drawPieces(sf::RenderTarget& target) const {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = board->getPiece(Position(row, col));
            if (piece != nullptr) {
                // OOP: runtime polymorphism — getSymbol() is answered by the real Pawn, Knight, ... object
                PieceArt::draw(target, piece->getSymbol(), squareCenter(Position(row, col)), squareSize * 0.92f);
            }
        }
    }
}

// A dot on empty target squares, a ring around pieces that can be captured
void BoardView::drawTargets(sf::RenderTarget& target) const {
    for (size_t i = 0; i < highlights.targets.size(); i++) {
        Position square = highlights.targets[i];
        sf::Vector2f center = squareCenter(square);
        if (board->getPiece(square) == nullptr) {
            float radius = squareSize * 0.16f;
            sf::CircleShape dot(radius, 32);
            dot.setOrigin(radius, radius);
            dot.setPosition(center);
            dot.setFillColor(Ui::TARGET);
            target.draw(dot);
        } else {
            float radius = squareSize * 0.40f;
            sf::CircleShape ring(radius, 48);
            ring.setOrigin(radius, radius);
            ring.setPosition(center);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(squareSize * 0.08f);  // grows outwards: a ring from 0.40 to 0.48
            ring.setOutlineColor(Ui::TARGET);
            target.draw(ring);
        }
    }
}
