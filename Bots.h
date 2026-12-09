#ifndef BOTS_H
#define BOTS_H

// Bots.h - who decides the moves.
// Classes in this file (each one starts at a banner below):
//   Opponent      abstract base class: whoever decides the moves of one side
//   LocalPlayer   : public Opponent   (the person at this computer, using the mouse)
//   Bot           : public Opponent   (the computer; abstract: pure virtual chooseMove())
//   EasyBot       : public Bot        (random legal move)
//   MediumBot     : public Bot        (looks one move ahead)
//   HardBot       : public Bot        (minimax + alpha-beta)
// (NetworkPlayer, a player on another computer, is the third kind of Opponent: see gui/Network.h.)

#include <chrono>
#include <future>
#include <random>
#include <string>
#include <vector>

#include "Board.h"
#include "Position.h"
#include "Pieces.h"

// =============================================================================================
//  Opponent
// =============================================================================================

// Whoever decides the moves of one side of the board. The graphical game keeps one Opponent* per colour
// and asks it every frame "do you have a move yet?", without knowing which kind it is:
//   LocalPlayer   - the person at this computer (moves come from mouse clicks)
//   Bot           - the computer (thinks on a second thread)
//   NetworkPlayer - a person on another computer (moves arrive over the network, gui/Network.h)
// OOP: abstract class — beginTurn(), pollMove() and describe() are pure virtual
class Opponent {
public:
    // OOP: virtual destructor — opponents are deleted through Opponent* pointers
    virtual ~Opponent();

    // It is now this side's turn. 'board' is the real board; it may only be read during this call.
    // OOP: pure virtual function — every kind of opponent starts its turn its own way
    virtual void beginTurn(const Board& board, Color side) = 0;

    // Called every frame while it is this side's turn. Returns true (once) when 'move' holds the chosen
    // move (from, to and promotion). Never waits: if the move is not ready yet it returns false.
    virtual bool pollMove(Move& move) = 0;

    // Every move that is played on the board, by either side. Default: nothing to do.
    // (A NetworkPlayer overrides it to send OUR moves to the other computer.)
    virtual void movePlayed(const Move& move, Color by);

    // Stop working on a move (the game ended, a move was undone, or the game was left). Default: nothing.
    virtual void cancelTurn();

    virtual bool usesMouse() const;   // true only for the person at this computer. Default: false
    virtual bool allowsUndo() const;  // may moves be taken back in this game? Default: true

    // A word for the player card: "" (a person here), "computer" or "online"
    virtual std::string describe() const = 0;
};

// =============================================================================================
//  LocalPlayer
// =============================================================================================

// The person sitting at this computer. Their moves come from mouse clicks: GuiGame turns a click on a
// highlighted square into a move straight away, so pollMove() never has anything to hand over.
// OOP: single inheritance — a LocalPlayer is an Opponent
class LocalPlayer : public Opponent {
public:
    // OOP: function overriding — the local player's version of each Opponent function
    void beginTurn(const Board& board, Color side) override;
    bool pollMove(Move& move) override;
    bool usesMouse() const override;
    std::string describe() const override;
};

// =============================================================================================
//  Bot
// =============================================================================================

// A computer opponent. Every kind of bot chooses its move in its own way (chooseMove).
// As an Opponent it thinks on a SECOND thread (std::async), so a window using it never freezes.
// OOP: single inheritance — a Bot is an Opponent
// OOP: abstract class — chooseMove() is pure virtual, so only real bots (Easy, Medium, Hard) can exist
class Bot : public Opponent {
private:
    Board* thinkBoard;                 // the bot's own copy of the position (made with new on its first turn)
    std::future<Move> answer;          // the move being worked out on the other thread
    std::chrono::steady_clock::time_point turnStart;

protected:
    // All legal moves for 'side', straight from Board::generateLegalMoves() (our perft-tested
    // generator). A bot always promotes to a Queen, so the R/B/N promotion moves are left out.
    static std::vector<Move> legalMoves(Board& board, Color side);

public:
    Bot();

    // OOP: virtual destructor — bots are used through Bot* / Opponent* pointers.
    // Call cancelTurn() before deleting a bot that may still be thinking.
    virtual ~Bot();

    // Owns a Board and a running thread, so a Bot cannot be copied
    Bot(const Bot&) = delete;
    Bot& operator=(const Bot&) = delete;

    // Picks a move for 'side'. The returned Move has only from, to and promotion filled in; play it
    // with board.movePiece(move.getFrom(), move.getTo(), move.getPromotion()).
    // 'board' is never changed: a bot thinks on its own copy of the position.
    // Throws InvalidMoveException if 'side' has no legal move (the game is already over).
    // OOP: pure virtual function — each bot overrides it with its own way of choosing
    virtual Move chooseMove(const Board& board, Color side) = 0;

    virtual std::string getName() const = 0;  // "Easy", "Medium" or "Hard"

    // As an Opponent: copy the position and start chooseMove() on a second thread
    // OOP: function overriding — the Bot's version of the Opponent functions
    void beginTurn(const Board& board, Color side) override;
    // True once the thread is done AND 0.6 s have passed (so a person sees their own move land first).
    // Passes on an InvalidMoveException from chooseMove().
    bool pollMove(Move& move) override;
    void cancelTurn() override;  // waits until the thread is finished and throws its answer away
    std::string describe() const override;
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
