#ifndef TEMPLATES_H
#define TEMPLATES_H

// Templates.h - our two templates. Templates must live completely in a header, so there is no .cpp.
// In this file (each one starts at a banner below):
//   History<T>     class template: a stack (the game uses History<Move>)
//   getInput<T>    function template: safe keyboard input (with its helpers readLine() and askYesNo())

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Exceptions.h"

// =============================================================================================
//  History<T>
// =============================================================================================

// OOP: class template — a stack that can hold any type. The game uses History<Move>.
// Templates must live completely in the header so the compiler can see all the code.
template <class T>
class History {
private:
    std::vector<T> items;  // OOP: STL — std::vector stores the items, newest at the back

public:
    void push(const T& item) {
        items.push_back(item);
    }

    // Removes and returns the newest item. Callers should check empty() first.
    T pop() {
        if (items.empty()) {
            throw std::out_of_range("History::pop() called on an empty history");
        }
        T last = items.back();
        items.pop_back();
        return last;
    }

    // Looks at the newest item without removing it.
    const T& top() const {
        if (items.empty()) {
            throw std::out_of_range("History::top() called on an empty history");
        }
        return items.back();
    }

    int size() const {
        return static_cast<int>(items.size());
    }

    bool empty() const {
        return items.empty();
    }

    // Oldest first — used to print the move list and to write the save file.
    const std::vector<T>& getAll() const {
        return items;
    }

    void clear() {
        items.clear();
    }
};

// =============================================================================================
//  getInput<T> (with readLine and askYesNo)
// =============================================================================================

// Reads one whole line from the keyboard and trims spaces at both ends.
// Reading whole lines means a bad answer can never get "stuck" inside std::cin.
inline std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::cout.flush();

    std::string line;
    if (!std::getline(std::cin, line)) {
        if (std::cin.eof()) {
            // Keyboard input was closed (Ctrl+Z / Ctrl+D). Leave politely instead of looping forever.
            std::cout << "\nInput closed. Goodbye!\n";
            std::exit(0);
        }
        std::cin.clear();  // clear the error state so std::cin works again
        return "";
    }

    size_t first = line.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = line.find_last_not_of(" \t\r\n");
    return line.substr(first, last - first + 1);
}

// OOP: function template — safely reads ONE value of any type: getInput<int>, getInput<char>, ...
// Throws InvalidInputException if the answer is not exactly one value of type T.
template <class T>
T getInput(const std::string& prompt) {
    std::string line = readLine(prompt);
    std::istringstream in(line);

    T value;
    std::string extra;
    bool readOk = static_cast<bool>(in >> value);
    bool hasExtra = static_cast<bool>(in >> extra);
    if (!readOk || hasExtra) {
        throw InvalidInputException("'" + line + "' is not a valid answer here.");
    }
    return value;
}

// Asks until the user answers y or n.
inline bool askYesNo(const std::string& question) {
    while (true) {
        try {
            char answer = getInput<char>(question + " (y/n): ");
            if (answer == 'y' || answer == 'Y') {
                return true;
            }
            if (answer == 'n' || answer == 'N') {
                return false;
            }
            throw InvalidInputException("Please answer with y or n.");
        } catch (const InvalidInputException& e) {
            std::cout << "  " << e.what() << "\n";
        }
    }
}

#endif
