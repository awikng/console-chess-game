#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <map>
#include <string>
#include <vector>

#include "Board.h"
#include "Position.h"
#include "Player.h"

// Everything read from a save file. Game replays 'moves' to rebuild the position.
struct SaveData {
    std::string whiteName;
    std::string blackName;
    Color turn = Color::WHITE;
    std::vector<std::string> boardLines;  // 8 lines, rank 8 first
    std::vector<std::string> moves;       // "e2 e4", "e7 e8 Q", ...
};

// Reads and writes savegame.txt and leaderboard.txt with ofstream / ifstream.
// Every problem is reported with a FileException.
class FileManager {
private:
    std::string leaderboardFile;

public:
    explicit FileManager(const std::string& leaderboardFile = "leaderboard.txt");

    void saveGame(const std::string& fileName, const std::string& whiteName, const std::string& blackName,
                  Color turn, const Board& board, const std::vector<Move>& moves) const;
    SaveData loadGame(const std::string& fileName) const;

    // OOP: STL — std::map — name -> Player, so each player appears only once
    std::map<std::string, Player> loadLeaderboard() const;
    void saveLeaderboard(const std::map<std::string, Player>& players) const;
    std::vector<Player> getRanking() const;  // sorted best first (STL: std::sort)
};

#endif
