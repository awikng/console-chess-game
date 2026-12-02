#ifndef MEDIUMBOT_H
#define MEDIUMBOT_H

#include <random>
#include <string>
#include <vector>

#include "Bot.h"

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

#endif
