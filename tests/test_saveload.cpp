// Save -> load round trip and broken-file tests (tests only, not part of the game).

#include "../FileException.h"
#include "../FileManager.h"
#include "../Game.h"
#include "TestHelpers.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
static void writeFile(const std::string& name, const std::string& contents) {
    std::ofstream out(name);
    out << contents;
}

template <class ExceptionType>
static bool loadThrows(const std::string& fileName) {
    Game game;
    try {
        game.loadFromFile(fileName);
    } catch (const ExceptionType&) {
        return true;
    }
    return false;
}

void testSaveLoad() {
    std::cout << "\nSave and load:\n";
    const std::string fileName = "test_roundtrip.txt";
    std::string boardBefore;
    {
        Game game;
        game.startNewGame("Owais", "Haris");
        const char* moves[] = {"e2e4", "d7d5", "e4d5", "c7c5", "d5c6", "g8f6", "c6b7", "e7e6",
                               "b7a8n", "f8e7", "g1f3", "e8g8"};  // en passant, promotion, castling
        for (const char* text : moves) {
            game.playMoveText(text);
        }
        std::ostringstream out;
        out << game.getBoard();
        boardBefore = out.str();
        game.saveToFile(fileName);
    }
    {
        Game loaded;
        loaded.loadFromFile(fileName);
        std::ostringstream out;
        out << loaded.getBoard();
        check(out.str() == boardBefore, "Round trip: board after load matches board before save");
        check(loaded.getTurn() == Color::WHITE, "Round trip: side to move restored");
        check(loaded.getMoveCount() == 12, "Round trip: 12 moves restored as undo history");
        check(loaded.getWhiteName() == "Owais" && loaded.getBlackName() == "Haris", "Round trip: names restored");
        loaded.undoLastMove();  // undo castling
        check(loaded.getBoard().getPiece(Position("e8")) != nullptr &&
              loaded.getBoard().getPiece(Position("h8")) != nullptr, "Round trip: castling can be undone after load");
    }

    check(loadThrows<FileException>("no_such_file_12345.txt"), "Missing file throws FileException");

    writeFile("test_broken.txt", "Owais Haris\nWHITE\nrnbqkbnr\npppp\n");
    check(loadThrows<FileException>("test_broken.txt"), "Truncated file throws FileException");

    writeFile("test_illegal.txt",
              "Owais Haris\nBLACK\nrnbqkbnr\npppppppp\n........\n........\n....P...\n........\nPPPP.PPP\nRNBQKBNR\ne2 e5\n");
    check(loadThrows<FileException>("test_illegal.txt"), "Illegal move in file throws FileException");

    writeFile("test_mismatch.txt",
              "Owais Haris\nBLACK\nrnbqkbnr\npppppppp\n........\n........\n........\n....P...\nPPPP.PPP\nRNBQKBNR\ne2 e4\n");
    check(loadThrows<FileException>("test_mismatch.txt"), "Board not matching the moves throws FileException");

    std::remove(fileName.c_str());
    std::remove("test_broken.txt");
    std::remove("test_illegal.txt");
    std::remove("test_mismatch.txt");
}

// ---------------------------------------------------------------------------
// The demo saves used in the live demo: each must load, and its key move must work.
// (Run the tests from the repo root so that demo/ is found.)
// ---------------------------------------------------------------------------

// Replays a save file's moves on a fresh Board, then plays one more move.
static void replayDemo(Board& board, const std::string& fileName, const std::string& keyMove) {
    FileManager files;
    SaveData data = files.loadGame(fileName);
    for (size_t i = 0; i < data.moves.size(); i++) {
        board.movePiece(data.moves[i]);
    }
    board.movePiece(keyMove);
}

static bool demoLoads(const std::string& fileName) {
    Game game;
    try {
        game.loadFromFile(fileName);
    } catch (const FileException& e) {
        std::cout << "         " << e.what() << "\n";
        return false;
    }
    return true;
}

void testDemoFiles() {
    std::cout << "\nDemo files:\n";
    const char* demos[] = {"demo/scholars_mate.txt", "demo/promotion.txt", "demo/castling.txt",
                           "demo/en_passant.txt", "demo/stalemate.txt"};
    for (const char* demo : demos) {
        check(demoLoads(demo), std::string(demo) + " loads without errors");
    }

    Board mate;
    replayDemo(mate, "demo/scholars_mate.txt", "h5 f7");
    check(mate.isInCheck(Color::BLACK) && mate.generateLegalMoves(Color::BLACK).empty(),
          "scholars_mate: Qh5xf7 is checkmate");

    Board promote;
    replayDemo(promote, "demo/promotion.txt", "b7 a8 N");
    check(promote.getPiece(Position("a8")) != nullptr && promote.getPiece(Position("a8"))->getSymbol() == 'N',
          "promotion: b7xa8 promotes to a Knight");

    Board castle;
    replayDemo(castle, "demo/castling.txt", "e1 g1");
    castle.movePiece("e8 c8");
    check(castle.getPiece(Position("f1")) != nullptr && castle.getPiece(Position("d8")) != nullptr &&
          castle.getPiece(Position("d8"))->getSymbol() == 'r', "castling: White O-O then Black O-O-O");

    Board passant;
    replayDemo(passant, "demo/en_passant.txt", "e5 d6");
    check(passant.getPiece(Position("d5")) == nullptr, "en_passant: e5xd6 removes the pawn on d5");

    Board stale;
    replayDemo(stale, "demo/stalemate.txt", "c8 e6");
    check(!stale.isInCheck(Color::BLACK) && stale.generateLegalMoves(Color::BLACK).empty(),
          "stalemate: Qc8-e6 leaves Black with no legal move (stalemate)");
}
