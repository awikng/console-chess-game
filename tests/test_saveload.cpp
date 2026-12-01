// Save -> load round trip and broken-file tests (tests only, not part of the game).

#include "../FileException.h"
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

