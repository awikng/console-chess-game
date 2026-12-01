#ifndef CONSOLE_H
#define CONSOLE_H

// Small helper for colours and clearing the screen.
//   Windows: uses SetConsoleTextAttribute (Windows API).
//   Linux / macOS: uses ANSI escape codes.
// The colour numbers are the standard Windows console colours 0-15.
class Console {
public:
    enum ColorCode {
        BLACK = 0, DARK_BLUE = 1, DARK_GREEN = 2, DARK_CYAN = 3,
        DARK_RED = 4, DARK_MAGENTA = 5, DARK_YELLOW = 6, GRAY = 7,
        DARK_GRAY = 8, BLUE = 9, GREEN = 10, CYAN = 11,
        RED = 12, MAGENTA = 13, YELLOW = 14, WHITE = 15
    };

    // OOP: static member functions — called as Console::setColor(...), no object needed
    static void setColor(int foreground, int background = BLACK);
    static void resetColor();
    static void clearScreen();
};

#endif
