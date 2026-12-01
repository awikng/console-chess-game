// Automated tests for the chess engine. This file has its own main() and is NOT part of the game.
//
// Build (from the repo root):
//   g++ -std=c++17 -Wall -Wextra -O2 -o run_tests tests/*.cpp Position.cpp Piece.cpp Pawn.cpp Knight.cpp
//       King.cpp Rook.cpp Bishop.cpp Queen.cpp Board.cpp Move.cpp Player.cpp Game.cpp FileManager.cpp
//       Console.cpp InvalidMoveException.cpp InvalidInputException.cpp FileException.cpp
// (that is: every game .cpp file except main.cpp). See README.md for a one-line version.

#include "../Board.h"
#include "../InvalidInputException.h"
#include "../InvalidMoveException.h"
#include "../Queen.h"
#include "TestHelpers.h"

#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

static int passed = 0;
static int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        passed++;
        std::cout << "  [PASS] " << name << "\n";
    } else {
        failed++;
        std::cout << "  [FAIL] " << name << "\n";
    }
}

// ---------------------------------------------------------------------------
// FEN loader (tests only). Example: "r3k2r/p1ppqpb1/... w KQkq -"
// ---------------------------------------------------------------------------
static Color loadFen(Board& board, const std::string& fen) {
    std::istringstream in(fen);
    std::string placement, side, castling, enPassant;
    in >> placement >> side >> castling >> enPassant;

    board.clear();
    int row = 7;
    int col = 0;
    for (size_t i = 0; i < placement.size(); i++) {
        char ch = placement[i];
        if (ch == '/') {
            row--;
            col = 0;
        } else if (std::isdigit(static_cast<unsigned char>(ch))) {
            col += ch - '0';
        } else {
            Piece* piece = Board::createPiece(ch, Position(row, col));
            char type = piece->getType();
            // Pawns off their start rank have moved; kings/rooks get their flag from the castling field below
            piece->setMoved(type == 'K' || type == 'R');
            board.placePiece(piece, Position(row, col));
            col++;
        }
    }

    // Castling rights: mark the king and that rook as "never moved"
    for (size_t i = 0; i < castling.size(); i++) {
        char right = castling[i];
        int homeRow = std::isupper(static_cast<unsigned char>(right)) ? 0 : 7;
        int rookCol = (std::toupper(static_cast<unsigned char>(right)) == 'K') ? 7 : 0;
        Piece* king = board.getPiece(Position(homeRow, 4));
        Piece* rook = board.getPiece(Position(homeRow, rookCol));
        if (king != nullptr) king->setMoved(false);
        if (rook != nullptr) rook->setMoved(false);
    }

    board.setEnPassantTarget(enPassant == "-" || enPassant.empty() ? Position() : Position(enPassant));
    return side == "b" ? Color::BLACK : Color::WHITE;
}

// ---------------------------------------------------------------------------
// Perft: count every legal move sequence of a given length. Compared with known
// correct numbers, it proves that the move rules (incl. castling, en passant,
// promotion, check) are exactly right.
// ---------------------------------------------------------------------------
static long long perft(Board& board, Color turn, int depth) {
    std::vector<Move> moves = board.generateLegalMoves(turn);
    if (depth == 1) {
        return static_cast<long long>(moves.size());
    }
    long long total = 0;
    for (size_t i = 0; i < moves.size(); i++) {
        Move done = board.applyMove(moves[i].getFrom(), moves[i].getTo(), moves[i].getPromotion());
        total += perft(board, opposite(turn), depth - 1);
        board.undoMove(done);
    }
    return total;
}

static void perftCheck(const std::string& name, const std::string& fen, int depth, long long expected) {
    Board board;
    Color turn = loadFen(board, fen);
    long long result = perft(board, turn, depth);
    check(result == expected, name + " depth " + std::to_string(depth) + " = " + std::to_string(result) +
                                  " (expected " + std::to_string(expected) + ")");
}

static void testPerft() {
    std::cout << "\nPerft (move generation):\n";
    const std::string start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -";
    perftCheck("Start position", start, 1, 20);
    perftCheck("Start position", start, 2, 400);
    perftCheck("Start position", start, 3, 8902);
    perftCheck("Start position", start, 4, 197281);

    const std::string kiwipete = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -";
    perftCheck("Kiwipete", kiwipete, 1, 48);
    perftCheck("Kiwipete", kiwipete, 2, 2039);
    perftCheck("Kiwipete", kiwipete, 3, 97862);

    // Extra well-known positions: en passant pins and promotions
    const std::string position3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -";
    perftCheck("Position 3", position3, 3, 2812);
    perftCheck("Position 3", position3, 4, 43238);
    const std::string position4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq -";
    perftCheck("Position 4", position4, 3, 9467);
}

// ---------------------------------------------------------------------------
// Snapshot: everything undo must restore (pieces, hasMoved flags, en passant square)
// ---------------------------------------------------------------------------
static std::string snapshot(const Board& board) {
    std::ostringstream out;
    out << board;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = board.getPiece(Position(row, col));
            out << (piece == nullptr ? '.' : (piece->hasMoved() ? 'm' : '-'));
        }
    }
    out << " ep=" << board.getEnPassantTarget().toString() << " count=" << Piece::pieceCount;
    return out.str();
}

static void undoCheck(const std::string& name, const std::string& fen, const std::string& moveText,
                      const std::string& expectedSquareAfter, char expectedSymbolAfter) {
    Board board;
    loadFen(board, fen);
    std::string before = snapshot(board);
    Move move = board.movePiece(moveText);
    Piece* after = board.getPiece(Position(expectedSquareAfter));
    bool movedRight = after != nullptr && after->getSymbol() == expectedSymbolAfter;
    board.undoMove(move);
    check(movedRight && snapshot(board) == before, "Undo " + name + " (" + moveText + ")");
}

static void testUndoSpecialMoves() {
    std::cout << "\nUndo of special moves:\n";
    const std::string castle = "r3k2r/8/8/8/8/8/8/R3K2R w KQkq -";
    undoCheck("white king-side castling", castle, "e1g1", "f1", 'R');
    undoCheck("white queen-side castling", castle, "e1c1", "d1", 'R');
    undoCheck("black king-side castling", "r3k2r/8/8/8/8/8/8/R3K2R b KQkq -", "e8g8", "f8", 'r');
    undoCheck("black queen-side castling", "r3k2r/8/8/8/8/8/8/R3K2R b KQkq -", "e8c8", "d8", 'r');
    undoCheck("en passant", "4k3/8/8/3pP3/8/8/8/4K3 w - d6", "e5d6", "d6", 'P');
    undoCheck("promotion to queen", "4k3/P7/8/8/8/8/8/4K3 w - -", "a7a8q", "a8", 'Q');
    undoCheck("promotion to knight", "4k3/P7/8/8/8/8/8/4K3 w - -", "a7a8n", "a8", 'N');
    undoCheck("capture + promotion", "1r2k3/P7/8/8/8/8/8/4K3 w - -", "a7b8r", "b8", 'R');
    undoCheck("black promotion", "4k3/8/8/8/8/8/p7/4K3 b - -", "a2a1b", "a1", 'b');
    undoCheck("normal capture", "4k3/8/8/3p4/4P3/8/8/4K3 w - -", "e4d5", "d5", 'P');
    undoCheck("pawn double step", "4k3/8/8/8/8/8/4P3/4K3 w - -", "e2e4", "e4", 'P');

    // En passant is only allowed immediately after the two-square move
    Board board;
    board.movePiece("e2e4");
    board.movePiece("a7a6");
    board.movePiece("e4e5");
    board.movePiece("d7d5");
    check(board.isLegalMove(Position("e5"), Position("d6")), "En passant allowed right after d7-d5");
    board.movePiece("a2a3");
    board.movePiece("a6a5");
    check(!board.isLegalMove(Position("e5"), Position("d6")), "En passant NOT allowed one move later");
}

// ---------------------------------------------------------------------------
static void testCheckmateAndStalemate() {
    std::cout << "\nCheck, checkmate and stalemate:\n";
    Board board;
    board.movePiece("f2f3");
    board.movePiece("e7e5");
    board.movePiece("g2g4");
    board.movePiece("d8h4");  // Fool's mate
    check(board.isInCheck(Color::WHITE), "Fool's mate: White is in check");
    check(board.generateLegalMoves(Color::WHITE).empty(), "Fool's mate: White has no legal moves (checkmate)");

    Board stale;
    Color turn = loadFen(stale, "7k/5Q2/6K1/8/8/8/8/8 b - -");
    check(!stale.isInCheck(turn), "Stalemate: Black is not in check");
    check(stale.generateLegalMoves(turn).empty(), "Stalemate: Black has no legal moves");

    Board pinned;
    loadFen(pinned, "4k3/4r3/8/8/8/8/4B3/4K3 w - -");
    bool threw = false;
    try {
        pinned.movePiece("e2d3");
    } catch (const InvalidMoveException&) {
        threw = true;
    }
    check(threw, "Pinned bishop cannot move (would expose the king)");

    Board castleThroughCheck;
    loadFen(castleThroughCheck, "4k3/8/8/8/8/8/5r2/4K2R w K -");
    check(!castleThroughCheck.isLegalMove(Position("e1"), Position("g1")), "Cannot castle through an attacked square");
}

// ---------------------------------------------------------------------------
template <class ExceptionType>
static bool throwsWhenParsingSquare(const std::string& text) {
    try {
        Position p(text);
    } catch (const ExceptionType&) {
        return true;
    }
    return false;
}

template <class ExceptionType>
static bool throwsWhenMoving(const std::string& text) {
    Board board;
    try {
        board.movePiece(text);
    } catch (const ExceptionType&) {
        return true;
    }
    return false;
}

static void testInvalidInput() {
    std::cout << "\nInvalid input:\n";
    check(Position("e2") == Position(1, 4), "\"e2\" -> Position(1, 4)");
    check(Position("H8") == Position(7, 7), "\"H8\" -> Position(7, 7) (case-insensitive)");
    check(Position(0, 0).toString() == "a1", "Position(0, 0).toString() == \"a1\"");
    const char* badSquares[] = {"z9", "e", "", "e22", "i1", "a0", "a9", "99", "ee"};
    for (const char* text : badSquares) {
        check(throwsWhenParsingSquare<InvalidInputException>(text),
              std::string("Square \"") + text + "\" throws InvalidInputException");
    }
    check(throwsWhenMoving<InvalidInputException>("hello"), "Move \"hello\" throws InvalidInputException");
    check(throwsWhenMoving<InvalidInputException>("e2e9"), "Move \"e2e9\" throws InvalidInputException");
    check(throwsWhenMoving<InvalidInputException>("e7e8x"), "Move \"e7e8x\" throws InvalidInputException");
    check(throwsWhenMoving<InvalidMoveException>("e2e5"), "Move \"e2e5\" throws InvalidMoveException");
    check(throwsWhenMoving<InvalidMoveException>("e3e4"), "Move from empty square throws InvalidMoveException");
    check(throwsWhenMoving<InvalidMoveException>("a1a2"), "Rook capturing own pawn throws InvalidMoveException");
    check(throwsWhenMoving<InvalidMoveException>("e1g1"), "Castling through pieces throws InvalidMoveException");
}

// ---------------------------------------------------------------------------
static void testOopDetails() {
    std::cout << "\nOOP details:\n";
    int before = Piece::pieceCount;
    {
        Board board;
        check(Piece::pieceCount == before + 32, "Board constructor creates 32 pieces (pieceCount)");
        board.movePiece("e2e4");
        board.movePiece("d7d5");
        board.movePiece("e4d5");  // a capture: the black pawn is now off the board but still owned
        check(Piece::pieceCount == before + 32, "Captured piece is kept (for undo), not deleted");
    }
    check(Piece::pieceCount == before, "Board destructor deletes every piece, including captured ones");

    Queen* queen = new Queen(Color::WHITE, Position(0, 3));
    check(Piece::pieceCount == before + 1, "Queen is counted ONCE (virtual inheritance: one Piece inside)");
    Piece* asPiece = queen;
    check(asPiece->getSymbol() == 'Q' && asPiece->getValue() == 9, "Queen overrides symbol and value");
    delete asPiece;  // virtual destructor
    check(Piece::pieceCount == before, "Deleting a Queen through Piece* runs the right destructor");
}

int main() {
    std::cout << "Console Chess - automated tests\n";
    testInvalidInput();
    testOopDetails();
    testCheckmateAndStalemate();
    testUndoSpecialMoves();
    testPerft();

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
