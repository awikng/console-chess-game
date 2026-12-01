#include "Pawn.h"
#include "Board.h"

#include <cstdlib>

Pawn::Pawn(Color color, Position position) : Piece(color, position) {}

// White pawns move up the board (+1 row), Black pawns move down (-1 row).
bool Pawn::isValidMove(Position from, Position to, const Board& board) const {
    int direction = (color == Color::WHITE) ? 1 : -1;
    int startRow = (color == Color::WHITE) ? 1 : 6;
    int rowChange = to.row - from.row;
    int colChange = to.col - from.col;

    // Straight forward: the square(s) must be empty (pawns never capture forwards)
    if (colChange == 0) {
        if (rowChange == direction) {
            return board.isEmpty(to);
        }
        if (rowChange == 2 * direction && from.row == startRow) {
            Position middle(from.row + direction, from.col);
            return board.isEmpty(middle) && board.isEmpty(to);
        }
        return false;
    }

    // One step diagonally forward: only to capture
    if (std::abs(colChange) == 1 && rowChange == direction) {
        Piece* target = board.getPiece(to);
        if (target != nullptr) {
            return target->getColor() != color;
        }
        return isEnPassantCapture(from, to, board);
    }

    return false;
}

// En passant: the enemy pawn just jumped two squares past us. We capture it by moving
// diagonally onto the square it skipped (the board remembers that square for one move only).
bool Pawn::isEnPassantCapture(Position from, Position to, const Board& board) const {
    if (to != board.getEnPassantTarget()) {
        return false;
    }
    Piece* victim = board.getPiece(Position(from.row, to.col));
    return victim != nullptr && victim->getType() == 'P' && victim->getColor() != color;
}

// A pawn attacks the two squares diagonally in front of it, even if they are empty.
bool Pawn::canAttack(Position from, Position to, const Board& board) const {
    (void)board;  // not needed: attacks do not depend on what is on the square
    int direction = (color == Color::WHITE) ? 1 : -1;
    return to.row - from.row == direction && std::abs(to.col - from.col) == 1;
}

void Pawn::display() const {
    std::cout << getSymbol();
}

char Pawn::getSymbol() const {
    return color == Color::WHITE ? 'P' : 'p';
}

std::string Pawn::getName() const {
    return "Pawn";
}

int Pawn::getValue() const {
    return 1;
}
