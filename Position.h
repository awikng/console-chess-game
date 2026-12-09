#ifndef POSITION_H
#define POSITION_H

// Position.h - squares and moves.
// Classes in this file (each one starts at a banner below):
//   Position   one square of the board (row, col); "e2" <-> Position(1, 4)
//   Move       everything needed to play a move and to undo it exactly

#include <string>

// =============================================================================================
//  Position
// =============================================================================================

// One square of the board.
//   row 0 = rank 1 (White's side) ... row 7 = rank 8
//   col 0 = file a                ... col 7 = file h
// Example: "e2" is Position(1, 4).
class Position {
public:
    int row;
    int col;

    Position();                                  // "no square" = (-1, -1)
    Position(int row, int col);
    explicit Position(const std::string& text);  // "e2" -> (1, 4), throws InvalidInputException

    bool isValid() const;                        // is it inside the 8x8 board?
    std::string toString() const;                // (1, 4) -> "e2"

    // OOP: operator overloading — compare two squares with == and !=
    bool operator==(const Position& other) const;
    bool operator!=(const Position& other) const;
};

// =============================================================================================
//  Move
// =============================================================================================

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
