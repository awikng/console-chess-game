#ifndef BISHOP_H
#define BISHOP_H

#include "Piece.h"

// OOP: virtual inheritance — Bishop shares ONE Piece base with Rook inside a Queen
class Bishop : virtual public Piece {
public:
    Bishop(Color color, Position position);

    // OOP: function overriding — diagonals with a clear path
    bool isValidMove(Position from, Position to, const Board& board) const override;
    void display() const override;
    char getSymbol() const override;
    std::string getName() const override;
    int getValue() const override;
};

#endif
