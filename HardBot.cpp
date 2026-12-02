#include "HardBot.h"
#include "InvalidMoveException.h"

#include <algorithm>

// Scores are in centipawns (100 = one pawn) from the point of view of the side to move.
static const int INFINITE_SCORE = 1000000;
static const int MATE_SCORE = 100000;   // minus the number of half-moves, so a faster mate scores higher

// ---------------------------------------------------------------------------------------------
// Piece-square tables: a small bonus (or penalty) for each piece on each square.
// Written from White's side: row 0 = rank 1. For Black the rows are mirrored.
// ---------------------------------------------------------------------------------------------
static const int PAWN_TABLE[8][8] = {
    {  0,  0,  0,   0,   0,  0,  0,  0},
    {  5,  5,  5, -10, -10,  5,  5,  5},   // don't leave d2/e2 at home
    {  5,  0,  0,   5,   5,  0,  0,  5},
    {  0,  0,  5,  20,  20,  5,  0,  0},   // centre pawns
    {  5,  5, 10,  25,  25, 10,  5,  5},
    { 15, 15, 20,  30,  30, 20, 15, 15},
    { 40, 40, 40,  40,  40, 40, 40, 40},   // about to promote
    {  0,  0,  0,   0,   0,  0,  0,  0},
};
static const int KNIGHT_TABLE[8][8] = {
    {-40, -25, -20, -20, -20, -20, -25, -40},
    {-25, -10,   0,   5,   5,   0, -10, -25},
    {-20,   5,  10,  15,  15,  10,   5, -20},
    {-20,   0,  15,  20,  20,  15,   0, -20},   // knights love the centre
    {-20,   5,  15,  20,  20,  15,   5, -20},
    {-20,   0,  10,  15,  15,  10,   0, -20},
    {-25, -10,   0,   0,   0,   0, -10, -25},
    {-40, -25, -20, -20, -20, -20, -25, -40},
};
static const int BISHOP_TABLE[8][8] = {
    {-15, -10, -10, -10, -10, -10, -10, -15},
    {-10,   5,   0,   0,   0,   0,   5, -10},
    {-10,  10,  10,  10,  10,  10,  10, -10},
    {-10,   0,  10,  10,  10,  10,   0, -10},
    {-10,   5,   5,  10,  10,   5,   5, -10},
    {-10,   0,   5,  10,  10,   5,   0, -10},
    {-10,   0,   0,   0,   0,   0,   0, -10},
    {-15, -10, -10, -10, -10, -10, -10, -15},
};
static const int ROOK_TABLE[8][8] = {
    {  0,  0,  5, 10, 10,  5,  0,  0},
    { -5,  0,  0,  0,  0,  0,  0, -5},
    { -5,  0,  0,  0,  0,  0,  0, -5},
    { -5,  0,  0,  0,  0,  0,  0, -5},
    { -5,  0,  0,  0,  0,  0,  0, -5},
    { -5,  0,  0,  0,  0,  0,  0, -5},
    { 10, 15, 15, 15, 15, 15, 15, 10},   // rook on the 7th rank
    {  0,  0,  0,  5,  5,  0,  0,  0},
};
static const int QUEEN_TABLE[8][8] = {
    {-10, -5, -5,  0, -5, -5, -5, -10},
    { -5,  0,  5,  0,  0,  0,  0,  -5},
    { -5,  0,  5,  5,  5,  5,  0,  -5},
    { -5,  0,  5,  5,  5,  5,  0,  -5},
    { -5,  0,  5,  5,  5,  5,  0,  -5},
    { -5,  0,  5,  5,  5,  5,  0,  -5},
    { -5,  0,  0,  0,  0,  0,  0,  -5},
    {-10, -5, -5, -5, -5, -5, -5, -10},
};
static const int KING_TABLE[8][8] = {
    { 20,  30,  10,   0,   0,  10,  30,  20},   // safe after castling
    { 20,  20,   0,   0,   0,   0,  20,  20},
    {-10, -20, -20, -20, -20, -20, -20, -10},
    {-20, -30, -30, -40, -40, -30, -30, -20},
    {-30, -40, -40, -50, -50, -40, -40, -30},
    {-30, -40, -40, -50, -50, -40, -40, -30},
    {-30, -40, -40, -50, -50, -40, -40, -30},
    {-30, -40, -40, -50, -50, -40, -40, -30},
};

static int squareBonus(char type, int row, int col) {
    switch (type) {
        case 'P': return PAWN_TABLE[row][col];
        case 'N': return KNIGHT_TABLE[row][col];
        case 'B': return BISHOP_TABLE[row][col];
        case 'R': return ROOK_TABLE[row][col];
        case 'Q': return QUEEN_TABLE[row][col];
        case 'K': return KING_TABLE[row][col];
        default:  return 0;
    }
}

// ---------------------------------------------------------------------------------------------

HardBot::HardBot(int maxDepth, double timeLimitSeconds)
    : maxDepth(maxDepth), timeLimit(timeLimitSeconds), outOfTime(false), lastDepth(0) {}

std::string HardBot::getName() const {
    return "Hard";
}

int HardBot::getLastDepth() const {
    return lastDepth;
}

bool HardBot::timeIsUp() {
    std::chrono::duration<double> used = std::chrono::steady_clock::now() - startTime;
    if (used.count() > timeLimit) {
        outOfTime = true;
    }
    return outOfTime;
}

// Iterative deepening: search depth 1, then 2, then 3 ... Each finished depth gives a complete
// answer, so when time runs out we simply use the answer of the last depth that finished.
Move HardBot::chooseMove(const Board& board, Color side) {
    Board work;
    work.copyPositionFrom(board);

    std::vector<Move> moves = legalMoves(work, side);
    if (moves.empty()) {
        throw InvalidMoveException("The bot has no legal move - the game is already over.");
    }
    orderMoves(work, moves);

    startTime = std::chrono::steady_clock::now();
    outOfTime = false;
    lastDepth = 0;
    Move best = moves[0];

    for (int depth = 1; depth <= maxDepth; depth++) {
        int alpha = -INFINITE_SCORE;
        size_t bestIndex = 0;
        for (size_t i = 0; i < moves.size(); i++) {
            Move done = work.applyMove(moves[i].getFrom(), moves[i].getTo(), moves[i].getPromotion());
            int score = -search(work, opposite(side), depth - 1, -INFINITE_SCORE, -alpha, 1);
            work.undoMove(done);
            if (outOfTime) {
                break;
            }
            if (score > alpha) {
                alpha = score;
                bestIndex = i;
            }
        }
        if (outOfTime) {
            break;  // this depth did not finish: keep the previous answer
        }

        best = moves[bestIndex];
        lastDepth = depth;
        // Look at this depth's best move first next time: alpha-beta then skips much more
        std::rotate(moves.begin(), moves.begin() + bestIndex, moves.begin() + bestIndex + 1);
        if (alpha >= MATE_SCORE - 100) {
            break;  // a forced mate was found; looking deeper cannot do better
        }
    }
    return best;
}

// Negamax form of minimax: a position that is +3 for White is -3 for Black, so one function
// works for both sides: "my score = minus the opponent's best score".
int HardBot::search(Board& board, Color side, int depth, int alpha, int beta, int ply) {
    if (timeIsUp()) {
        return 0;  // the caller throws this unfinished result away
    }
    if (depth == 0) {
        return evaluate(board, side);
    }

    std::vector<Move> moves = legalMoves(board, side);
    if (moves.empty()) {
        // Checkmate (we lose; later is better for us) or stalemate (a draw)
        return board.isInCheck(side) ? -(MATE_SCORE - ply) : 0;
    }
    orderMoves(board, moves);

    for (size_t i = 0; i < moves.size(); i++) {
        Move done = board.applyMove(moves[i].getFrom(), moves[i].getTo(), moves[i].getPromotion());
        int score = -search(board, opposite(side), depth - 1, -beta, -alpha, ply + 1);
        board.undoMove(done);
        if (outOfTime) {
            return 0;
        }
        if (score >= beta) {
            return beta;  // alpha-beta cut: the opponent will never allow this line
        }
        if (score > alpha) {
            alpha = score;
        }
    }
    return alpha;
}

// Material + square bonuses, from the point of view of 'side'
int HardBot::evaluate(const Board& board, Color side) const {
    int whiteScore = 0;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = board.getPiece(Position(row, col));
            if (piece == nullptr) {
                continue;
            }
            bool isWhite = (piece->getColor() == Color::WHITE);
            int tableRow = isWhite ? row : 7 - row;  // mirror the table for Black
            // OOP: runtime polymorphism — getValue() and getType() come from the real piece object
            int value = piece->getValue() * 100 + squareBonus(piece->getType(), tableRow, col);
            whiteScore += isWhite ? value : -value;
        }
    }
    return (side == Color::WHITE) ? whiteScore : -whiteScore;
}

// Good moves first make alpha-beta much faster: try captures of big pieces with small pieces first,
// then promotions, then everything else.
struct MoveWithScore {
    int score;
    Move move;
};

static bool higherScoreFirst(const MoveWithScore& a, const MoveWithScore& b) {
    return a.score > b.score;
}

void HardBot::orderMoves(const Board& board, std::vector<Move>& moves) const {
    std::vector<MoveWithScore> scored;
    for (size_t i = 0; i < moves.size(); i++) {
        int score = 0;
        Piece* victim = board.getPiece(moves[i].getTo());
        Piece* attacker = board.getPiece(moves[i].getFrom());
        if (victim != nullptr) {
            score = 10 * victim->getValue() - attacker->getValue() + 100;
        }
        if (moves[i].getPromotion() == 'Q') {
            score += 90;
        }
        scored.push_back(MoveWithScore{score, moves[i]});
    }
    std::stable_sort(scored.begin(), scored.end(), higherScoreFirst);  // OOP: STL — std::stable_sort
    for (size_t i = 0; i < moves.size(); i++) {
        moves[i] = scored[i].move;
    }
}
