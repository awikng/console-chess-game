#ifndef QUEEN_H
#define QUEEN_H

#include "Rook.h"
#include "Bishop.h"

// OOP: multiple inheritance — a Queen moves like a Rook OR like a Bishop.
// Because Rook and Bishop both use "virtual public Piece", the Queen holds only ONE Piece
// (one colour, one position, counted once in Piece::pieceCount) — no diamond problem.
class Queen : public Rook, public Bishop {
public:
    Queen(Color color, Position position);

    // Rook and Bishop BOTH override these functions, so the compiler would not know which
    // one to use for a Queen. Queen must override them itself to resolve the ambiguity.
    bool isValidMove(Position from, Position to, const Board& board) const override;
    void display() const override;
    char getSymbol() const override;
    std::string getName() const override;
    int getValue() const override;
};

#endif
