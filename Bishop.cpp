#include "Bishop.h"
#include "Board.h"

#include <cstdlib>

Bishop::Bishop(Color color, Position position) : Piece(color, position) {}

// Any number of squares diagonally, with nothing in between.
bool Bishop::isValidMove(Position from, Position to, const Board& board) const {
    int rowDistance = std::abs(to.row - from.row);
    int colDistance = std::abs(to.col - from.col);
    if (rowDistance != colDistance || rowDistance == 0) {
        return false;
    }
    return board.isPathClear(from, to) && canLandOn(to, board);
}

void Bishop::display() const {
    std::cout << getSymbol();
}

char Bishop::getSymbol() const {
    return color == Color::WHITE ? 'B' : 'b';
}

std::string Bishop::getName() const {
    return "Bishop";
}

int Bishop::getValue() const {
    return 3;
}
