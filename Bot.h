#ifndef BOT_H
#define BOT_H

#include <string>
#include <vector>

#include "Board.h"
#include "Move.h"
#include "Piece.h"

// A computer opponent. Every kind of bot chooses its move in its own way.
// OOP: abstract class — chooseMove() is pure virtual, so only real bots (Easy, Medium, Hard) can exist
class Bot {
protected:
    // All legal moves for 'side', straight from Board::generateLegalMoves() (our perft-tested
    // generator). A bot always promotes to a Queen, so the R/B/N promotion moves are left out.
    static std::vector<Move> legalMoves(Board& board, Color side);

public:
    // OOP: virtual destructor — bots are used through Bot* pointers
    virtual ~Bot();

    // Picks a move for 'side'. The returned Move has only from, to and promotion filled in; play it
    // with board.movePiece(move.getFrom(), move.getTo(), move.getPromotion()).
    // 'board' is never changed: a bot thinks on its own copy of the position.
    // Throws InvalidMoveException if 'side' has no legal move (the game is already over).
    // OOP: pure virtual function — each bot overrides it with its own way of choosing
    virtual Move chooseMove(const Board& board, Color side) = 0;

    virtual std::string getName() const = 0;  // "Easy", "Medium" or "Hard"
};

#endif
