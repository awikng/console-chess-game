#ifndef PIECE_H
#define PIECE_H

#include <iostream>
#include <string>

#include "Position.h"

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

#endif
