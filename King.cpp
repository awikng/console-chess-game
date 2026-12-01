#include "King.h"
#include "Board.h"

#include <cstdlib>

King::King(Color color, Position position) : Piece(color, position) {}

bool King::isValidMove(Position from, Position to, const Board& board) const {
    int rowDistance = std::abs(to.row - from.row);
    int colDistance = std::abs(to.col - from.col);

    // Normal king move: exactly one square in any direction
    if (rowDistance <= 1 && colDistance <= 1 && (rowDistance + colDistance) > 0) {
        return canLandOn(to, board);
    }

    // Castling: the king slides two squares sideways
    if (rowDistance == 0 && colDistance == 2) {
        return canCastle(from, to, board);
    }
    return false;
}

// Castling rules:
//   1. King and that rook have never moved
//   2. Every square between them is empty
//   3. King is not in check now, does not pass through an attacked square,
//      and does not land on an attacked square
bool King::canCastle(Position from, Position to, const Board& board) const {
    int homeRow = (color == Color::WHITE) ? 0 : 7;
    if (moved || from.row != homeRow || from.col != 4) {
        return false;
    }

    bool kingSide = (to.col == 6);
    int rookCol = kingSide ? 7 : 0;
    int step = kingSide ? 1 : -1;

    Piece* rook = board.getPiece(Position(homeRow, rookCol));
    if (rook == nullptr || rook->getType() != 'R' || rook->getColor() != color || rook->hasMoved()) {
        return false;
    }
    if (!board.isPathClear(from, Position(homeRow, rookCol))) {
        return false;
    }

    Color enemy = opposite(color);
    Position passSquare(homeRow, from.col + step);
    if (board.isSquareAttacked(from, enemy) ||
        board.isSquareAttacked(passSquare, enemy) ||
        board.isSquareAttacked(to, enemy)) {
        return false;
    }
    return true;
}

// The king attacks only the 8 squares around it (castling never captures anything).
bool King::canAttack(Position from, Position to, const Board& board) const {
    (void)board;  // not needed
    int rowDistance = std::abs(to.row - from.row);
    int colDistance = std::abs(to.col - from.col);
    return rowDistance <= 1 && colDistance <= 1 && (rowDistance + colDistance) > 0;
}

void King::display() const {
    std::cout << getSymbol();
}

char King::getSymbol() const {
    return color == Color::WHITE ? 'K' : 'k';
}

std::string King::getName() const {
    return "King";
}

int King::getValue() const {
    return 0;  // the king is never captured, so it has no material value
}
