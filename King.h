#ifndef KING_H
#define KING_H

#include "Piece.h"

// OOP: single inheritance — a King is a Piece
class King : public Piece {
private:
    bool canCastle(Position from, Position to, const Board& board) const;

public:
    King(Color color, Position position);

    // OOP: function overriding — one step any direction, or castling
    bool isValidMove(Position from, Position to, const Board& board) const override;
    bool canAttack(Position from, Position to, const Board& board) const override;
    void display() const override;
    char getSymbol() const override;
    std::string getName() const override;
    int getValue() const override;
};

#endif
