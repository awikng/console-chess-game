#ifndef PAWN_H
#define PAWN_H

#include "Piece.h"

// OOP: single inheritance — a Pawn is a Piece
class Pawn : public Piece {
private:
    bool isEnPassantCapture(Position from, Position to, const Board& board) const;

public:
    Pawn(Color color, Position position);

    // OOP: function overriding — the pawn's own move rule
    bool isValidMove(Position from, Position to, const Board& board) const override;
    bool canAttack(Position from, Position to, const Board& board) const override;
    void display() const override;
    char getSymbol() const override;
    std::string getName() const override;
    int getValue() const override;
};

#endif
