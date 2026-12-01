#ifndef INVALIDMOVEEXCEPTION_H
#define INVALIDMOVEEXCEPTION_H

#include <exception>
#include <string>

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

#endif
