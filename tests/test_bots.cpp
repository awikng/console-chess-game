// Tests for the computer opponents (tests only, not part of the game).

#include "../Board.h"
#include "../Bot.h"
#include "../EasyBot.h"
#include "../HardBot.h"
#include "../InvalidMoveException.h"
#include "../MediumBot.h"
#include "TestHelpers.h"

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------------------------
// Bot-vs-bot games
// ---------------------------------------------------------------------------------------------

struct GameReport {
    std::string ending;    // "checkmate", "stalemate", "two kings" or "move limit"
    int plies = 0;
    int illegalMoves = 0;  // moves the Board refused, or that were not legal for the side to move
    int badPromotions = 0; // promotions to anything but a Queen
    bool crashed = false;  // an unexpected exception
};

// Plays one game with the real Board rules. Every bot move goes through Board::movePiece, which
// throws InvalidMoveException for an illegal move, so nothing illegal can slip through.
static GameReport playGame(Bot& whiteBot, Bot& blackBot, int maxPlies) {
    GameReport report;
    Board board;
    Color turn = Color::WHITE;

    while (true) {
        if (board.getPieces(Color::WHITE).size() == 1 && board.getPieces(Color::BLACK).size() == 1) {
            report.ending = "two kings";
            return report;
        }
        if (board.generateLegalMoves(turn).empty()) {
            report.ending = board.isInCheck(turn) ? "checkmate" : "stalemate";
            return report;
        }
        if (report.plies >= maxPlies) {
            report.ending = "move limit";
            return report;
        }

        // OOP: runtime polymorphism — the same call runs EasyBot, MediumBot or HardBot code
        Bot& bot = (turn == Color::WHITE) ? whiteBot : blackBot;
        try {
            Move move = bot.chooseMove(board, turn);
            Piece* piece = board.getPiece(move.getFrom());
            if (piece == nullptr || piece->getColor() != turn || !board.isLegalMove(move.getFrom(), move.getTo())) {
                report.illegalMoves++;
                return report;
            }
            if (move.getPromotion() != ' ' && move.getPromotion() != 'Q') {
                report.badPromotions++;
            }
            board.movePiece(move.getFrom(), move.getTo(), move.getPromotion());
        } catch (const InvalidMoveException&) {
            report.illegalMoves++;
            return report;
        } catch (...) {
            report.crashed = true;
            return report;
        }
        turn = opposite(turn);
        report.plies++;
    }
}

static void testBotGames() {
    std::cout << "\nBot vs bot (50 games):\n";
    const int maxPlies = 300;  // 150 moves each; a game that long is called a draw by move limit
    int games = 0;
    int illegal = 0;
    int badPromotions = 0;
    int crashes = 0;
    int checkmates = 0;
    int stalemates = 0;
    int otherDraws = 0;
    int piecesBefore = Piece::pieceCount;

    for (int i = 0; i < 50; i++) {
        unsigned int seed = 1000u + static_cast<unsigned int>(i);
        EasyBot easy1(seed);
        EasyBot easy2(seed + 500u);
        MediumBot medium1(seed);
        MediumBot medium2(seed + 500u);
        HardBot hard(2, 1.0);  // shallower search keeps 50 games quick; full strength is tested below

        // OOP: runtime polymorphism — Bot* pointers to different kinds of bots
        Bot* white = &easy1;
        Bot* black = &easy2;
        if (i >= 20 && i < 32) {        // games 20-31: Medium vs Easy, swapping colours
            white = (i % 2 == 0) ? static_cast<Bot*>(&medium1) : static_cast<Bot*>(&easy1);
            black = (i % 2 == 0) ? static_cast<Bot*>(&easy2) : static_cast<Bot*>(&medium1);
        } else if (i >= 32 && i < 40) { // games 32-39: Medium vs Medium
            white = &medium1;
            black = &medium2;
        } else if (i >= 40) {           // games 40-49: Hard vs Easy / Hard vs Medium
            white = (i % 2 == 0) ? static_cast<Bot*>(&hard) : static_cast<Bot*>(&medium1);
            black = (i % 2 == 0) ? static_cast<Bot*>(&easy2) : static_cast<Bot*>(&hard);
        }

        GameReport report = playGame(*white, *black, maxPlies);
        games++;
        illegal += report.illegalMoves;
        badPromotions += report.badPromotions;
        crashes += report.crashed ? 1 : 0;
        if (report.ending == "checkmate") {
            checkmates++;
        } else if (report.ending == "stalemate") {
            stalemates++;
        } else if (!report.ending.empty()) {
            otherDraws++;
        }
    }

    std::cout << "         endings: " << checkmates << " checkmate, " << stalemates << " stalemate, " << otherDraws
              << " two kings / move limit\n";
    check(games == 50 && checkmates + stalemates + otherDraws == 50, "50 bot-vs-bot games all reached an ending");
    check(illegal == 0, "Bots played only legal moves (" + std::to_string(illegal) + " illegal)");
    check(crashes == 0, "No crash in any bot game");
    check(badPromotions == 0, "Bots always promote to a Queen");
    check(Piece::pieceCount == piecesBefore, "No pieces leaked after 50 games (pieceCount back to start)");
}

// ---------------------------------------------------------------------------------------------
// HardBot strength and speed
// ---------------------------------------------------------------------------------------------

static bool isCheckmateAfter(const std::string& fen, const std::string& setupMoves, Bot& bot) {
    Board board;
    Color turn = loadFen(board, fen);
    std::istringstream moves(setupMoves);
    std::string from, to;
    while (moves >> from >> to) {
        board.movePiece(from + to);
        turn = opposite(turn);
    }
    Move move = bot.chooseMove(board, turn);
    board.movePiece(move.getFrom(), move.getTo(), move.getPromotion());
    return board.isInCheck(opposite(turn)) && board.generateLegalMoves(opposite(turn)).empty();
}

static void testMateInOne() {
    std::cout << "\nHardBot finds mate in 1:\n";
    const std::string start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -";
    HardBot hard;
    check(isCheckmateAfter("6k1/5ppp/8/8/8/8/5PPP/R5K1 w - -", "", hard), "Back-rank mate for White (Ra8#)");
    check(isCheckmateAfter("r5k1/5ppp/8/8/8/8/5PPP/6K1 b - -", "", hard), "Back-rank mate for Black (Ra1#)");
    check(isCheckmateAfter(start, "e2 e4 e7 e5 f1 c4 b8 c6 d1 h5 g8 f6", hard), "Scholar's mate (Qxf7#)");
    check(isCheckmateAfter("k7/8/1K6/8/8/8/8/7Q w - -", "", hard), "Queen mate in the corner");
}

// After the bot's move, is its queen still on the board and safe from every enemy piece?
static bool queenSafeAfterMove(const std::string& fen, Bot& bot) {
    Board board;
    Color side = loadFen(board, fen);
    Move move = bot.chooseMove(board, side);
    board.movePiece(move.getFrom(), move.getTo(), move.getPromotion());

    std::vector<Piece*> pieces = board.getPieces(side);
    for (size_t i = 0; i < pieces.size(); i++) {
        if (pieces[i]->getType() == 'Q') {
            return !board.isSquareAttacked(pieces[i]->getPosition(), opposite(side));
        }
    }
    return false;  // the queen is gone
}

static void testQueenSafety() {
    std::cout << "\nHardBot keeps its queen safe:\n";
    HardBot hard;
    check(queenSafeAfterMove("4k3/8/8/8/2n5/8/3Q4/4K3 w - -", hard), "Queen attacked by a knight moves away");
    check(queenSafeAfterMove("4k3/8/3p4/4p3/8/8/4Q3/4K3 w - -", hard), "Queen does not grab a defended pawn");
    check(queenSafeAfterMove("4k3/8/8/4q3/3P4/8/8/4K3 b - -", hard), "Black queen attacked by a pawn escapes");
    check(queenSafeAfterMove("r3k3/8/8/8/8/8/8/Q3K3 w - -", hard), "Queen takes a free rook and stays safe");
}

static void testSpeedAndSafety() {
    std::cout << "\nHardBot speed (full strength) and board safety:\n";
    const char* positions[3] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -",
        "r1bq1rk1/pp2bppp/2n1pn2/3p4/2PP4/2N1PN2/PP3PPP/R2QKB1R w KQ -",
    };
    const char* names[3] = {"start position", "Kiwipete", "middlegame"};
    for (int i = 0; i < 3; i++) {
        Board board;
        Color side = loadFen(board, positions[i]);
        std::ostringstream before;
        before << board;

        HardBot hard;
        auto start = std::chrono::steady_clock::now();
        Move move = hard.chooseMove(board, side);
        std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - start;

        std::ostringstream after;
        after << board;
        std::ostringstream label;
        label.precision(2);
        label << std::fixed << "HardBot moves in under 2 s: " << names[i] << " (" << seconds.count() << " s, depth "
              << hard.getLastDepth() << ", " << move.toString() << ")";
        check(seconds.count() < 2.0 && board.isLegalMove(move.getFrom(), move.getTo()), label.str());
        check(before.str() == after.str(), std::string("chooseMove leaves the real board unchanged: ") + names[i]);
    }

    Board stalemate;
    Color side = loadFen(stalemate, "7k/5Q2/6K1/8/8/8/8/8 b - -");
    EasyBot easy(1u);
    bool threw = false;
    try {
        easy.chooseMove(stalemate, side);
    } catch (const InvalidMoveException&) {
        threw = true;
    }
    check(threw, "A bot with no legal move throws InvalidMoveException");
}

void testBots() {
    testMateInOne();
    testQueenSafety();
    testSpeedAndSafety();
    testBotGames();
}
