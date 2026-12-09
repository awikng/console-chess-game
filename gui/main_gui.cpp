// Royal Chess (graphical version, SFML) — OOP Lab Project, BSE-3A, Bahria University H-11
// Muhammad Owais Khan (09-131252-055) and Haris Essa Khan (09-131252-023)
//
// Build on Windows: run build_gui.bat  ->  chess_gui.exe
// The chess rules come from the same classes as the console version (Board, pieces, Move, Bots, ...).

#include "GuiGame.h"

int main() {
    // OOP: object — the whole graphical program is one GuiGame object
    GuiGame game;
    game.run();
    return 0;
}
