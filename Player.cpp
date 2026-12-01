#include "Player.h"

#include <sstream>

Player::Player() : name(""), color(Color::WHITE), wins(0), losses(0), draws(0) {}

Player::Player(const std::string& name, Color color)
    : name(name), color(color), wins(0), losses(0), draws(0) {}

std::string Player::getName() const {
    return name;
}

Color Player::getColor() const {
    return color;
}

void Player::addCaptured(Piece* piece) {
    captured.push_back(piece);
}

void Player::removeLastCaptured() {
    if (!captured.empty()) {
        captured.pop_back();
    }
}

const std::vector<Piece*>& Player::getCaptured() const {
    return captured;
}

int Player::getMaterial() const {
    int total = 0;
    for (size_t i = 0; i < captured.size(); i++) {
        total += captured[i]->getValue();  // OOP: runtime polymorphism
    }
    return total;
}

std::string Player::getCapturedText() const {
    if (captured.empty()) {
        return "-";
    }
    std::ostringstream out;
    for (size_t i = 0; i < captured.size(); i++) {
        if (i > 0) {
            out << ' ';
        }
        out << *captured[i];  // OOP: operator<< for Piece
    }
    return out.str();
}

int Player::getWins() const {
    return wins;
}

int Player::getLosses() const {
    return losses;
}

int Player::getDraws() const {
    return draws;
}

int Player::getGamesPlayed() const {
    return wins + losses + draws;
}

void Player::setRecord(int newWins, int newLosses, int newDraws) {
    wins = newWins;
    losses = newLosses;
    draws = newDraws;
}

void Player::addLoss() {
    losses++;
}

void Player::addDraw() {
    draws++;
}

// OOP: operator overloading — prefix ++ adds a win and returns the updated player
Player& Player::operator++() {
    wins++;
    return *this;
}

// OOP: operator overloading — postfix ++ adds a win but returns the player as it was before
Player Player::operator++(int) {
    Player before = *this;
    wins++;
    return before;
}
