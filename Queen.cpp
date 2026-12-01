#include "Queen.h"
#include "Board.h"

// OOP: virtual inheritance — the most-derived class (Queen) must construct the shared
// virtual base Piece directly. The Piece(...) calls inside Rook and Bishop are skipped.
Queen::Queen(Color color, Position position)
    : Piece(color, position), Rook(color, position), Bishop(color, position) {}

// OOP: multiple inheritance — reuse both parents' rules instead of writing them again
bool Queen::isValidMove(Position from, Position to, const Board& board) const {
    return Rook::isValidMove(from, to, board) || Bishop::isValidMove(from, to, board);
}

// OOP: function overriding — resolves the Rook::display / Bishop::display ambiguity
void Queen::display() const {
    std::cout << getSymbol();
}

char Queen::getSymbol() const {
    return color == Color::WHITE ? 'Q' : 'q';
}

std::string Queen::getName() const {
    return "Queen";
}

int Queen::getValue() const {
    return 9;
}
