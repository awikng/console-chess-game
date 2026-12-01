#include "Position.h"
#include "InvalidInputException.h"

#include <cctype>

Position::Position() : row(-1), col(-1) {}

Position::Position(int row, int col) : row(row), col(col) {}

Position::Position(const std::string& text) : row(-1), col(-1) {
    std::string help = "'" + text + "' is not a square. Use a letter a-h then a number 1-8, like e2.";
    if (text.size() != 2) {
        throw InvalidInputException(help);
    }

    char file = static_cast<char>(std::tolower(static_cast<unsigned char>(text[0])));
    char rank = text[1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
        throw InvalidInputException(help);
    }

    col = file - 'a';
    row = rank - '1';
}

bool Position::isValid() const {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

std::string Position::toString() const {
    if (!isValid()) {
        return "--";
    }
    std::string text;
    text += static_cast<char>('a' + col);
    text += static_cast<char>('1' + row);
    return text;
}

bool Position::operator==(const Position& other) const {
    return row == other.row && col == other.col;
}

bool Position::operator!=(const Position& other) const {
    return !(*this == other);
}
