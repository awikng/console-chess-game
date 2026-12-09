// Royal Chess (console version) — OOP Lab Project, BSE-3A, Bahria University H-11
// Muhammad Owais Khan (09-131252-055) and Haris Essa Khan (09-131252-023)
//
// Build:  g++ -std=c++17 -Wall -Wextra -o chess *.cpp

#include "Game.h"

#include <exception>
#include <iostream>

int main() {
    // OOP: object — the whole program is one Game object
    Game game;
    try {
        game.run();
    } catch (const std::exception& e) {
        // Last safety net: every expected error is handled inside Game, so this should never happen
        std::cerr << "\nUnexpected error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
