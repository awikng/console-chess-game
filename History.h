#ifndef HISTORY_H
#define HISTORY_H

#include <stdexcept>
#include <vector>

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

#endif
