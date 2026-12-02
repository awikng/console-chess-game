#include "EasyBot.h"
#include "InvalidMoveException.h"

EasyBot::EasyBot() : random(std::random_device{}()) {}

EasyBot::EasyBot(unsigned int seed) : random(seed) {}

Move EasyBot::chooseMove(const Board& board, Color side) {
    Board work;
    work.copyPositionFrom(board);

    std::vector<Move> moves = legalMoves(work, side);
    if (moves.empty()) {
        throw InvalidMoveException("The bot has no legal move - the game is already over.");
    }
    std::uniform_int_distribution<size_t> pick(0, moves.size() - 1);
    return moves[pick(random)];
}

std::string EasyBot::getName() const {
    return "Easy";
}
