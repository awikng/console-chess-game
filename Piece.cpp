#include "Piece.h"
#include "Board.h"

#include <cctype>

// OOP: static member definition — starts at zero before any piece exists
int Piece::pieceCount = 0;

Piece::Piece(Color color, Position position)
    : color(color), position(position), moved(false) {
    pieceCount++;
}

Piece::~Piece() {
    pieceCount--;
}

bool Piece::canLandOn(Position to, const Board& board) const {
    Piece* target = board.getPiece(to);
    return target == nullptr || target->getColor() != color;
}

bool Piece::canAttack(Position from, Position to, const Board& board) const {
    // OOP: runtime polymorphism — calls the derived class's isValidMove()
    return isValidMove(from, to, board);
}

void Piece::display() const {
    std::cout << getSymbol();
}

char Piece::getType() const {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(getSymbol())));
}

Color Piece::getColor() const {
    return color;
}

Position Piece::getPosition() const {
    return position;
}

void Piece::setPosition(Position newPosition) {
    position = newPosition;
}

bool Piece::hasMoved() const {
    return moved;
}

void Piece::setMoved(bool value) {
    moved = value;
}

// OOP: friend operator<< — allowed to be a non-member and still print the piece
std::ostream& operator<<(std::ostream& out, const Piece& piece) {
    out << piece.getSymbol();
    return out;
}
