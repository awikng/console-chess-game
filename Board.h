#ifndef BOARD_H
#define BOARD_H

#include <iostream>
#include <string>
#include <vector>

#include "Move.h"
#include "Piece.h"
#include "Position.h"

class Board {
private:
    // OOP: composition — the Board OWNS every Piece: it creates them with new and deletes them
    Piece* grid[8][8];               // grid[row][col], nullptr = empty square
    std::vector<Piece*> offBoard;    // captured pieces + promoted pawns, kept so undo can bring them back
    Position enPassantTarget;        // square a pawn may capture "en passant" onto, or invalid if none

    void setupPieces();
    void deleteAllPieces();
    void removeFromOffBoard(Piece* piece);

    // OOP: friend class — Game may read the grid directly to draw the coloured board
    friend class Game;

    // OOP: friend function + operator overloading — "std::cout << board" prints the 8 ranks
    friend std::ostream& operator<<(std::ostream& out, const Board& board);

public:
    // OOP: constructor — creates and places all 32 pieces
    Board();

    // OOP: destructor — deletes every Piece the board owns (on the board AND captured)
    ~Board();

    // The board owns raw pointers, so copying it would delete pieces twice. Forbid copies.
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    void reset();                               // back to the starting position
    void clear();                               // remove every piece (used by tests)
    void placePiece(Piece* piece, Position pos);// put a new piece on a square (used by tests)
    void copyPositionFrom(const Board& other);  // same pieces, hasMoved flags and en passant square,
                                                // as NEW pieces this board owns (used by the bots)
    static Piece* createPiece(char letter, Position pos);  // 'Q' = white queen, 'q' = black queen

    Piece* getPiece(Position pos) const;
    bool isEmpty(Position pos) const;
    Position getEnPassantTarget() const;
    void setEnPassantTarget(Position pos);

    bool isPathClear(Position from, Position to) const;     // squares strictly between are empty
    bool isSquareAttacked(Position square, Color byColor) const;
    bool isInCheck(Color color) const;
    Position findKing(Color color) const;
    std::vector<Piece*> getPieces(Color color) const;
    bool isPromotionMove(Position from, Position to) const;

    // Full legality: piece rule + path + not own piece + does NOT leave own king in check
    bool isLegalMove(Position from, Position to);
    std::vector<Move> generateLegalMoves(Color color);
    std::vector<Position> getLegalTargets(Position from);

    // OOP: function overloading — the same action, two kinds of input.
    // Both check the move and throw InvalidMoveException / InvalidInputException if it is wrong.
    Move movePiece(Position from, Position to, char promotion = 'Q');
    Move movePiece(const std::string& text);    // "e2e4", "e2 e4", "e7e8q", "e7 e8 Q"

    // Plays a move WITHOUT checking it (callers must check first). Returns the undo record.
    Move applyMove(Position from, Position to, char promotion);
    void undoMove(const Move& move);
};

#endif
