#ifndef HARDBOT_H
#define HARDBOT_H

#include <chrono>
#include <string>
#include <vector>

#include "Bot.h"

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
