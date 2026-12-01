#ifndef ROOK_H
#define ROOK_H

#include "Piece.h"

// OOP: virtual inheritance — Rook shares ONE Piece base with Bishop inside a Queen
class Rook : virtual public Piece {
public:
    Rook(Color color, Position position);

    // OOP: function overriding — straight lines with a clear path
    bool isValidMove(Position from, Position to, const Board& board) const override;
    void display() const override;
    char getSymbol() const override;
    std::string getName() const override;
    int getValue() const override;
};

#endif
