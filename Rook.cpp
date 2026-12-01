#include "Rook.h"
#include "Board.h"

Rook::Rook(Color color, Position position) : Piece(color, position) {}

// Any number of squares along a row OR a column, with nothing in between.
bool Rook::isValidMove(Position from, Position to, const Board& board) const {
    bool sameRow = (from.row == to.row);
    bool sameCol = (from.col == to.col);
    if (sameRow == sameCol) {
        return false;  // either not a straight line, or not moving at all
    }
    return board.isPathClear(from, to) && canLandOn(to, board);
}

void Rook::display() const {
    std::cout << getSymbol();
}

char Rook::getSymbol() const {
    return color == Color::WHITE ? 'R' : 'r';
}

std::string Rook::getName() const {
    return "Rook";
}

int Rook::getValue() const {
    return 5;
}
