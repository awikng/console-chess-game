#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include <string>

#include "../Board.h"

// Shared by the test files (tests only, not part of the game).
void check(bool condition, const std::string& name);
void testSaveLoad();    // in test_saveload.cpp
void testDemoFiles();   // in test_saveload.cpp
void testBots();        // in test_bots.cpp
Color loadFen(Board& board, const std::string& fen);  // in test_main.cpp (tests only)

#endif
