#include "MediumBot.h"
#include "InvalidMoveException.h"

#include <algorithm>

MediumBot::MediumBot() : random(std::random_device{}()) {}

MediumBot::MediumBot(unsigned int seed) : random(seed) {}

Move MediumBot::chooseMove(const Board& board, Color side) {
    Board work;
    work.copyPositionFrom(board);

    std::vector<Move> moves = legalMoves(work, side);
    if (moves.empty()) {
        throw InvalidMoveException("The bot has no legal move - the game is already over.");
    }

    // Score every move and remember all moves that share the best score
    int bestScore = -1000000;
    std::vector<Move> bestMoves;
    for (size_t i = 0; i < moves.size(); i++) {
        int score = scoreMove(work, moves[i], side);
        if (score > bestScore) {
            bestScore = score;
            bestMoves.clear();
        }
        if (score == bestScore) {
            bestMoves.push_back(moves[i]);
        }
    }
    std::uniform_int_distribution<size_t> pick(0, bestMoves.size() - 1);
    return bestMoves[pick(random)];
}

// Higher is better. Scores are in tenths of a pawn (a Queen is worth 90).
int MediumBot::scoreMove(Board& board, const Move& move, Color side) const {
    int score = 0;
    Color enemy = opposite(side);

    Move done = board.applyMove(move.getFrom(), move.getTo(), move.getPromotion());
    if (done.getCapturedPiece() != nullptr) {
        // OOP: runtime polymorphism — getValue() comes from the real Pawn, Knight, ... object
        score += 10 * done.getCapturedPiece()->getValue();
    }
    if (done.isPromotion()) {
        score += 80;
    }

    std::vector<Move> replies = legalMoves(board, enemy);
    if (replies.empty()) {
        // No reply at all: checkmate is the best possible move, stalemate throws a win away
        score += board.isInCheck(enemy) ? 100000 : -50;
    } else {
        if (board.isInCheck(enemy)) {
            score += 5;
        }
        score -= 10 * biggestThreat(board, replies, side);
    }

    board.undoMove(done);
    return score;
}

// After our move: what is the most the opponent can win with one capture?
// A piece with no defender is lost completely. A defended piece only costs us something when the
// attacker is worth less than it (for example a pawn taking our defended Knight).
int MediumBot::biggestThreat(Board& board, const std::vector<Move>& replies, Color side) const {
    int worst = 0;
    for (size_t i = 0; i < replies.size(); i++) {
        Piece* victim = board.getPiece(replies[i].getTo());
        if (victim == nullptr) {
            continue;  // not a capture (en passant only ever wins a pawn, so it is ignored)
        }
        Piece* attacker = board.getPiece(replies[i].getFrom());
        int gain = victim->getValue();
        int attackerValue = attacker->getValue();

        Move done = board.applyMove(replies[i].getFrom(), replies[i].getTo(), replies[i].getPromotion());
        bool weCanTakeBack = board.isSquareAttacked(replies[i].getTo(), side);
        board.undoMove(done);

        if (weCanTakeBack) {
            gain -= attackerValue;
        }
        worst = std::max(worst, gain);
    }
    return worst;
}

std::string MediumBot::getName() const {
    return "Medium";
}
