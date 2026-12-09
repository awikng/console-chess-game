// Bots.cpp - the code of the classes declared in Bots.h (who decides the moves):
//   Opponent, LocalPlayer, Bot, EasyBot, MediumBot, HardBot

#include <algorithm>
#include <functional>

#include "Bots.h"
#include "Exceptions.h"

// =============================================================================================
//  Opponent
// =============================================================================================

Opponent::~Opponent() {}

void Opponent::movePlayed(const Move&, Color) {}

void Opponent::cancelTurn() {}

bool Opponent::usesMouse() const {
    return false;
}

bool Opponent::allowsUndo() const {
    return true;
}

// =============================================================================================
//  LocalPlayer
// =============================================================================================

void LocalPlayer::beginTurn(const Board&, Color) {}

// The person's move is played straight from the mouse click, so there is never one waiting here
bool LocalPlayer::pollMove(Move&) {
    return false;
}

bool LocalPlayer::usesMouse() const {
    return true;
}

std::string LocalPlayer::describe() const {
    return "";
}

// =============================================================================================
//  Bot
// =============================================================================================

Bot::Bot() : thinkBoard(nullptr) {}

Bot::~Bot() {
    cancelTurn();
    delete thinkBoard;  // deleting nullptr is allowed and does nothing
}

// The bot gets its own copy of the position (thinkBoard), so the two threads never touch the same Board.
// While it thinks, the game must not change any pieces (the window locks the board and the buttons).
void Bot::beginTurn(const Board& board, Color side) {
    cancelTurn();
    if (thinkBoard == nullptr) {
        thinkBoard = new Board();
    }
    thinkBoard->copyPositionFrom(board);
    turnStart = std::chrono::steady_clock::now();
    // OOP: runtime polymorphism — chooseMove runs EasyBot's, MediumBot's or HardBot's version
    answer = std::async(std::launch::async, &Bot::chooseMove, this, std::cref(*thinkBoard), side);
}

bool Bot::pollMove(Move& move) {
    if (!answer.valid()) {
        return false;
    }
    // wait_for(0) only LOOKS whether the answer is there; it never blocks
    bool ready = answer.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
    bool shownLongEnough = std::chrono::steady_clock::now() - turnStart >= std::chrono::milliseconds(600);
    if (!ready || !shownLongEnough) {
        return false;
    }
    move = answer.get();  // passes on an exception thrown on the other thread
    return true;
}

void Bot::cancelTurn() {
    if (answer.valid()) {
        answer.wait();
        answer = std::future<Move>();
    }
}

std::string Bot::describe() const {
    return "computer";
}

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

// =============================================================================================
//  EasyBot
// =============================================================================================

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

// =============================================================================================
//  MediumBot
// =============================================================================================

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

// =============================================================================================
//  HardBot
// =============================================================================================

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
