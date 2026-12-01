#ifndef POSITION_H
#define POSITION_H

#include <string>

// One square of the board.
//   row 0 = rank 1 (White's side) ... row 7 = rank 8
//   col 0 = file a                ... col 7 = file h
// Example: "e2" is Position(1, 4).
class Position {
public:
    int row;
    int col;

    Position();                                  // "no square" = (-1, -1)
    Position(int row, int col);
    explicit Position(const std::string& text);  // "e2" -> (1, 4), throws InvalidInputException

    bool isValid() const;                        // is it inside the 8x8 board?
    std::string toString() const;                // (1, 4) -> "e2"

    // OOP: operator overloading — compare two squares with == and !=
    bool operator==(const Position& other) const;
    bool operator!=(const Position& other) const;
};

#endif
