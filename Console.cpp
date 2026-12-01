#include "Console.h"

#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX  // stop windows.h from defining min/max macros
#endif
#include <windows.h>
#endif

void Console::setColor(int foreground, int background) {
    // Text still waiting in cout's buffer must be printed BEFORE the colour changes
    std::cout.flush();
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(console, static_cast<WORD>(foreground + background * 16));
#else
    // Windows colour order -> ANSI colour order
    const int ansi[8] = {0, 4, 2, 6, 1, 5, 3, 7};
    int foregroundCode = (foreground >= 8 ? 90 : 30) + ansi[foreground % 8];
    int backgroundCode = (background >= 8 ? 100 : 40) + ansi[background % 8];
    std::cout << "\033[" << foregroundCode << ";" << backgroundCode << "m";
#endif
}

void Console::resetColor() {
#ifdef _WIN32
    setColor(GRAY, BLACK);
#else
    std::cout << "\033[0m";
#endif
}

void Console::clearScreen() {
    std::cout.flush();
#ifdef _WIN32
    std::system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
}
