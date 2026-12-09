// Pieces.cpp - the code of the pieces declared in Pieces.h:
//   Piece, Pawn, Knight, King, Rook, Bishop, Queen

#include <cctype>
#include <cstdlib>

#include "Pieces.h"
#include "Board.h"

// =============================================================================================
//  Piece
// =============================================================================================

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

// =============================================================================================
//  Pawn
// =============================================================================================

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

// =============================================================================================
//  Knight
// =============================================================================================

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

// =============================================================================================
//  King
// =============================================================================================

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

// =============================================================================================
//  Rook
// =============================================================================================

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

// =============================================================================================
//  Bishop
// =============================================================================================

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

// =============================================================================================
//  Queen
// =============================================================================================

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
