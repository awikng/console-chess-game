#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <vector>

#include "Pieces.h"

class Player {
private:
    std::string name;
    Color color;
    std::vector<Piece*> captured;  // OOP: STL — pieces this player has taken (the Board still owns them)
    int wins;
    int losses;
    int draws;

public:
    Player();  // needed by std::map<std::string, Player>
    Player(const std::string& name, Color color);

    std::string getName() const;
    Color getColor() const;

    void addCaptured(Piece* piece);
    void removeLastCaptured();               // used by undo
    const std::vector<Piece*>& getCaptured() const;
    int getMaterial() const;                 // total value of captured pieces
    std::string getCapturedText() const;     // e.g. "q r p p"

    int getWins() const;
    int getLosses() const;
    int getDraws() const;
    int getGamesPlayed() const;
    void setRecord(int wins, int losses, int draws);
    void addLoss();
    void addDraw();

    // OOP: operator overloading — ++player adds a win
    Player& operator++();     // prefix:  ++player
    Player operator++(int);   // postfix: player++
};

#endif
