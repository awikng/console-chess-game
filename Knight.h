#ifndef KNIGHT_H
#define KNIGHT_H

#include "Piece.h"

// OOP: single inheritance — a Knight is a Piece
class Knight : public Piece {
public:
    Knight(Color color, Position position);

    // OOP: function overriding — the knight's L-shaped jump
    bool isValidMove(Position from, Position to, const Board& board) const override;
    void display() const override;
    char getSymbol() const override;
    std::string getName() const override;
    int getValue() const override;
};

#endif
