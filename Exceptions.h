#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

// Exceptions.h - our three exception classes. Each one only stores a message, so the whole
// class fits in this header (the small functions are marked inline, so there is no .cpp).
// Classes in this file (each one starts at a banner below):
//   InvalidMoveException    a move breaks the rules of chess
//   InvalidInputException   the user typed something we cannot understand
//   FileException           a save or leaderboard file is missing, broken or cannot be written
// All three: public std::exception, and they override what().

#include <exception>
#include <string>

// =============================================================================================
//  InvalidMoveException
// =============================================================================================

// Thrown when a move breaks the rules of chess (e.g. "A Bishop cannot move from c1 to c3").
// OOP: inheritance — custom exception class derived from std::exception
class InvalidMoveException : public std::exception {
private:
    std::string message;

public:
    explicit InvalidMoveException(const std::string& message);

    // OOP: function overriding — what() returns our own clear message
    const char* what() const noexcept override;
};

inline InvalidMoveException::InvalidMoveException(const std::string& message) : message(message) {}

inline const char* InvalidMoveException::what() const noexcept {
    return message.c_str();
}

// =============================================================================================
//  InvalidInputException
// =============================================================================================

// Thrown when the user types something we cannot understand (e.g. "z9" or "hello").
// OOP: inheritance — custom exception class derived from std::exception
class InvalidInputException : public std::exception {
private:
    std::string message;

public:
    explicit InvalidInputException(const std::string& message);

    // OOP: function overriding — what() returns our own clear message
    const char* what() const noexcept override;
};

inline InvalidInputException::InvalidInputException(const std::string& message) : message(message) {}

inline const char* InvalidInputException::what() const noexcept {
    return message.c_str();
}

// =============================================================================================
//  FileException
// =============================================================================================

// Thrown when a save or leaderboard file is missing, broken or cannot be written.
// OOP: inheritance — custom exception class derived from std::exception
class FileException : public std::exception {
private:
    std::string message;

public:
    explicit FileException(const std::string& message);

    // OOP: function overriding — what() returns our own clear message
    const char* what() const noexcept override;
};

inline FileException::FileException(const std::string& message) : message(message) {}

inline const char* FileException::what() const noexcept {
    return message.c_str();
}

#endif
