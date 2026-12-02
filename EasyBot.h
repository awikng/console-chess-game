#ifndef EASYBOT_H
#define EASYBOT_H

#include <random>
#include <string>

#include "Bot.h"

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

#endif
