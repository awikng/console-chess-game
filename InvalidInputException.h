#ifndef INVALIDINPUTEXCEPTION_H
#define INVALIDINPUTEXCEPTION_H

#include <exception>
#include <string>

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

#endif
