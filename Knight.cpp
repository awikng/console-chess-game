#include "Knight.h"
#include "Board.h"

#include <cstdlib>

Knight::Knight(Color color, Position position) : Piece(color, position) {}

// An "L": 2 squares one way and 1 square the other. Knights jump, so no path check.
bool Knight::isValidMove(Position from, Position to, const Board& board) const {
    int rowDistance = std::abs(to.row - from.row);
    int colDistance = std::abs(to.col - from.col);
    bool isLShape = (rowDistance == 2 && colDistance == 1) || (rowDistance == 1 && colDistance == 2);
    return isLShape && canLandOn(to, board);
}

void Knight::display() const {
    std::cout << getSymbol();
}

char Knight::getSymbol() const {
    return color == Color::WHITE ? 'N' : 'n';  // 'K' is taken by the King
}

std::string Knight::getName() const {
    return "Knight";
}

int Knight::getValue() const {
    return 3;
}
