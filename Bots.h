#ifndef BOTS_H
#define BOTS_H

// Bots.h - the computer opponents.
// Classes in this file (each one starts at a banner below):
//   Bot        abstract base class: pure virtual chooseMove()
//   EasyBot    : public Bot   (random legal move)
//   MediumBot  : public Bot   (looks one move ahead)
//   HardBot    : public Bot   (minimax + alpha-beta)

#include <chrono>
#include <random>
#include <string>
#include <vector>

#include "Board.h"
#include "Position.h"
#include "Pieces.h"

// =============================================================================================
//  Bot
// =============================================================================================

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

// =============================================================================================
//  EasyBot
// =============================================================================================

// Plays a random legal move. Good for beginners.
// OOP: single inheritance — an EasyBot is a Bot
class EasyBot : public Bot {
private:
    std::mt19937 random;  // random number generator

public:
    EasyBot();                          // different moves every game
    explicit EasyBot(unsigned int seed);  // the same moves every time (used by the tests)

    // OOP: function overriding — EasyBot's own way of choosing a move
    Move chooseMove(const Board& board, Color side) override;
    std::string getName() const override;
};

// =============================================================================================
//  MediumBot
// =============================================================================================

// Looks one move ahead: likes captures, checks and promotions, and avoids leaving a piece
// where the opponent can take it for free ("hanging" a piece).
// OOP: single inheritance — a MediumBot is a Bot
class MediumBot : public Bot {
private:
    std::mt19937 random;  // picks between equally good moves, so games are not all the same

    int scoreMove(Board& board, const Move& move, Color side) const;
    int biggestThreat(Board& board, const std::vector<Move>& replies, Color side) const;

public:
    MediumBot();
    explicit MediumBot(unsigned int seed);  // the same choices every time (used by the tests)

    // OOP: function overriding — MediumBot's own way of choosing a move
    Move chooseMove(const Board& board, Color side) override;
    std::string getName() const override;
};

// =============================================================================================
//  HardBot
// =============================================================================================

// Thinks several moves ahead with minimax + alpha-beta pruning.
//   minimax:     "I pick my best move, assuming you always answer with YOUR best move"
//   alpha-beta:  skip lines that are already worse than something we found before (same result, much faster)
// Positions at the end of the search are judged by material plus small bonuses for good squares.
// OOP: single inheritance — a HardBot is a Bot
class HardBot : public Bot {
private:
    int maxDepth;              // how many half-moves to look ahead (at most)
    double timeLimit;          // seconds; when time runs out the last finished depth is used
    std::chrono::steady_clock::time_point startTime;
    bool outOfTime;
    int lastDepth;             // depth fully searched for the last chosen move

    int search(Board& board, Color side, int depth, int alpha, int beta, int ply);
    int evaluate(const Board& board, Color side) const;
    void orderMoves(const Board& board, std::vector<Move>& moves) const;
    bool timeIsUp();

public:
    explicit HardBot(int maxDepth = 4, double timeLimitSeconds = 1.5);

    // OOP: function overriding — HardBot's own way of choosing a move
    Move chooseMove(const Board& board, Color side) override;
    std::string getName() const override;
    int getLastDepth() const;
};

#endif
