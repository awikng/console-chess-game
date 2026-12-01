#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include <string>

// Shared by the test files (tests only, not part of the game).
void check(bool condition, const std::string& name);
void testSaveLoad();    // in test_saveload.cpp
void testDemoFiles();   // in test_saveload.cpp

#endif
