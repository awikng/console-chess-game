#ifndef FILEEXCEPTION_H
#define FILEEXCEPTION_H

#include <exception>
#include <string>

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

#endif
