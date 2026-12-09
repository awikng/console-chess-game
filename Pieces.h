#ifndef PIECES_H
#define PIECES_H

// Pieces.h - every chess piece.
// Classes in this file (each one starts at a banner below):
//   Piece    abstract base class of all pieces (also: enum class Color, opposite(), colorName())
//   Pawn     : public Piece
//   Knight   : public Piece
//   King     : public Piece
//   Rook     : virtual public Piece
//   Bishop   : virtual public Piece
//   Queen    : public Rook, public Bishop

#include <iostream>
#include <string>

#include "Position.h"

// =============================================================================================
//  Piece
// =============================================================================================

enum class Color { WHITE, BLACK };

// The other side: WHITE -> BLACK, BLACK -> WHITE
inline Color opposite(Color color) {
    return color == Color::WHITE ? Color::BLACK : Color::WHITE;
}

inline std::string colorName(Color color) {
    return color == Color::WHITE ? "White" : "Black";
}

class Board;  // forward declaration: Piece only needs to know Board exists

// OOP: abstract class — it has pure virtual functions, so you can never create a plain "Piece"
class Piece {
protected:
    Color color;
    Position position;
    bool moved;  // has this piece moved yet? (needed for castling and pawn double-steps)

    // True if 'to' is empty or holds an enemy piece (you can never land on your own piece)
    bool canLandOn(Position to, const Board& board) const;

public:
    // OOP: static member — one counter shared by all pieces (++ in constructor, -- in destructor)
    static int pieceCount;

    // OOP: constructor — every piece starts with a colour and a square
    Piece(Color color, Position position);

    // OOP: virtual destructor — "delete piecePtr" runs the correct derived destructor
    virtual ~Piece();

    // OOP: pure virtual function — each piece type gives its own move rule
    virtual bool isValidMove(Position from, Position to, const Board& board) const = 0;

    // Does this piece attack 'to'? Same as isValidMove for most pieces.
    // Pawn and King override it (a pawn attacks diagonally even when the square is empty,
    // and castling is never an attack).
    virtual bool canAttack(Position from, Position to, const Board& board) const;

    virtual void display() const;               // print the piece's letter
    virtual char getSymbol() const = 0;         // 'P','N','B','R','Q','K' (lowercase for Black)
    virtual std::string getName() const = 0;    // "Pawn", "Knight", ...
    virtual int getValue() const = 0;           // material value: P=1 N=3 B=3 R=5 Q=9

    char getType() const;                       // always uppercase: 'P','N','B','R','Q','K'
    Color getColor() const;
    Position getPosition() const;
    void setPosition(Position newPosition);
    bool hasMoved() const;
    void setMoved(bool value);

    // OOP: operator overloading + friend — "std::cout << piece" prints its letter
    friend std::ostream& operator<<(std::ostream& out, const Piece& piece);
};

// =============================================================================================
//  Pawn
// =============================================================================================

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

// =============================================================================================
//  Knight
// =============================================================================================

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

// =============================================================================================
//  King
// =============================================================================================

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

// =============================================================================================
//  Rook
// =============================================================================================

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

// =============================================================================================
//  Bishop
// =============================================================================================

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

// =============================================================================================
//  Queen 
// =============================================================================================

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
