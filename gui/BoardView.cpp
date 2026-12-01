#include "BoardView.h"
#include "PieceArt.h"
#include "Ui.h"

#include "../Piece.h"

#include <string>

BoardView::BoardView(float left, float top, float squareSize)
    : left(left), top(top), squareSize(squareSize) {}

// White is at the bottom: row 7 (rank 8) is drawn at the top of the screen.
rl::Rectangle BoardView::squareRect(Position pos) const {
    float x = left + pos.col * squareSize;
    float y = top + (7 - pos.row) * squareSize;
    return rl::Rectangle{x, y, squareSize, squareSize};
}

rl::Vector2 BoardView::squareCenter(Position pos) const {
    rl::Rectangle box = squareRect(pos);
    return rl::Vector2{box.x + squareSize / 2.0f, box.y + squareSize / 2.0f};
}

Position BoardView::squareAt(rl::Vector2 point) const {
    if (!rl::CheckCollisionPointRec(point, getBounds())) {
        return Position();
    }
    int col = static_cast<int>((point.x - left) / squareSize);
    int row = 7 - static_cast<int>((point.y - top) / squareSize);
    Position pos(row, col);
    return pos.isValid() ? pos : Position();
}

float BoardView::getSquareSize() const {
    return squareSize;
}

rl::Rectangle BoardView::getBounds() const {
    return rl::Rectangle{left, top, squareSize * 8, squareSize * 8};
}

void BoardView::draw(const Board& board, const BoardHighlights& highlights) const {
    // Frame around the board
    rl::Rectangle frame = getBounds();
    rl::DrawRectangleRounded(rl::Rectangle{frame.x - 8, frame.y - 8, frame.width + 16, frame.height + 16}, 0.02f,
                             8, Ui::PANEL_LIGHT);

    drawSquares(highlights);
    drawCoordinates();

    // Pieces
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = board.getPiece(Position(row, col));
            if (piece != nullptr) {
                // OOP: runtime polymorphism — getSymbol() is answered by the real Pawn, Knight, ... object
                PieceArt::draw(piece->getSymbol(), squareCenter(Position(row, col)), squareSize * 0.92f);
            }
        }
    }

    drawTargets(board, highlights);
}

void BoardView::drawSquares(const BoardHighlights& highlights) const {
    Position hover = squareAt(rl::GetMousePosition());

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Position pos(row, col);
            rl::Rectangle box = squareRect(pos);
            bool isLight = (row + col) % 2 == 1;  // a1 is a dark square
            rl::DrawRectangleRec(box, isLight ? Ui::LIGHT_SQUARE : Ui::DARK_SQUARE);

            // Colour overlays, drawn see-through on top of the square
            if (pos == highlights.lastFrom || pos == highlights.lastTo) {
                rl::DrawRectangleRec(box, Ui::LAST_MOVE);
            }
            if (pos == highlights.selected) {
                rl::DrawRectangleRec(box, Ui::SELECTED);
            }
            if (pos == highlights.kingInCheck) {
                rl::DrawRectangleRec(box, Ui::CHECK);
            }
            if (pos == hover) {
                rl::DrawRectangleRec(box, Ui::HOVER);
            }
        }
    }
}

void BoardView::drawCoordinates() const {
    float fontSize = squareSize * 0.24f;
    for (int i = 0; i < 8; i++) {
        // Files a-h under the board
        std::string file(1, static_cast<char>('a' + i));
        rl::Rectangle below{left + i * squareSize, top + 8 * squareSize + 8, squareSize, fontSize + 6};
        Ui::textCentered(file, below, fontSize, Ui::TEXT_DIM, true);

        // Ranks 1-8 to the left of the board
        std::string rank(1, static_cast<char>('1' + i));
        rl::Rectangle beside{left - 34, top + (7 - i) * squareSize, 22, squareSize};
        Ui::textCentered(rank, beside, fontSize, Ui::TEXT_DIM, true);
    }
}

// A dot on empty target squares, a ring around pieces that can be captured
void BoardView::drawTargets(const Board& board, const BoardHighlights& highlights) const {
    for (size_t i = 0; i < highlights.targets.size(); i++) {
        Position target = highlights.targets[i];
        rl::Vector2 center = squareCenter(target);
        if (board.getPiece(target) == nullptr) {
            rl::DrawCircleV(center, squareSize * 0.16f, Ui::TARGET);
        } else {
            rl::DrawRing(center, squareSize * 0.40f, squareSize * 0.48f, 0.0f, 360.0f, 40, Ui::TARGET);
        }
    }
}
