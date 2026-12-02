#include "Bot.h"

Bot::~Bot() {}

std::vector<Move> Bot::legalMoves(Board& board, Color side) {
    std::vector<Move> all = board.generateLegalMoves(side);  // the one and only move generator
    std::vector<Move> moves;
    for (size_t i = 0; i < all.size(); i++) {
        // Keep normal moves (' ') and Queen promotions; skip promoting to R, B or N
        char promotion = all[i].getPromotion();
        if (promotion == ' ' || promotion == 'Q') {
            moves.push_back(all[i]);
        }
    }
    return moves;
}
