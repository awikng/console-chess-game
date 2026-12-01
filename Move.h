#ifndef MOVE_H
#define MOVE_H

#include <string>

#include "Position.h"

class Piece;

// Everything needed to play a move AND to undo it exactly.
class Move {
private:
    Position from;
    Position to;
    char promotion;              // 'Q', 'R', 'B', 'N', or ' ' when this is not a promotion

    Piece* movedPiece;           // the piece that moved (for a promotion: the pawn)
    Piece* capturedPiece;        // nullptr if nothing was captured
    Position capturedSquare;     // normally 'to'; for en passant it is the square beside us
    Piece* promotedPiece;        // the new Queen/Rook/... created by a promotion

    bool castling;               // king moved two squares, rook moved too
    bool enPassant;
    bool previousHasMoved;       // movedPiece->hasMoved() BEFORE this move
    Position previousEnPassant;  // the board's en passant square BEFORE this move

    // OOP: friend class — only the Board fills in these details when it plays the move
    friend class Board;

public:
    Move();
    Move(Position from, Position to, char promotion = ' ');

    Position getFrom() const;
    Position getTo() const;
    char getPromotion() const;
    bool isPromotion() const;
    Piece* getMovedPiece() const;
    Piece* getCapturedPiece() const;
    bool isCastling() const;
    bool isEnPassant() const;

    // "e2 e4", or "e7 e8 Q" for a promotion (the same format as the save file)
    std::string toString() const;
};

#endif
