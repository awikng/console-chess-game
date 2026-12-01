#include "FileManager.h"
#include "FileException.h"

#include <algorithm>
#include <fstream>
#include <sstream>

FileManager::FileManager(const std::string& leaderboardFile) : leaderboardFile(leaderboardFile) {}

// Removes a Windows '\r' and surrounding spaces from a line read with getline
static std::string trim(const std::string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// ---------- save game ----------

void FileManager::saveGame(const std::string& fileName, const std::string& whiteName,
                           const std::string& blackName, Color turn, const Board& board,
                           const std::vector<Move>& moves) const {
    std::ofstream out(fileName);  // OOP: file handling — ofstream writes a text file
    if (!out) {
        throw FileException("Could not create '" + fileName + "'. Check the name and the folder.");
    }

    out << whiteName << " " << blackName << "\n";
    out << (turn == Color::WHITE ? "WHITE" : "BLACK") << "\n";
    out << board;  // OOP: operator<< for Board writes the 8 rank lines
    for (size_t i = 0; i < moves.size(); i++) {
        out << moves[i].toString() << "\n";
    }

    if (!out) {
        throw FileException("Something went wrong while writing '" + fileName + "'.");
    }
}

SaveData FileManager::loadGame(const std::string& fileName) const {
    std::ifstream in(fileName);  // OOP: file handling — ifstream reads a text file
    if (!in) {
        throw FileException("Could not open '" + fileName + "'. Does the file exist?");
    }

    SaveData data;
    std::string line;

    // Line 1: the two player names
    if (!std::getline(in, line)) {
        throw FileException("'" + fileName + "' is empty.");
    }
    std::istringstream names(line);
    std::string extra;
    if (!(names >> data.whiteName >> data.blackName) || (names >> extra)) {
        throw FileException("Line 1 of '" + fileName + "' must be two one-word names, like: Owais Haris");
    }

    // Line 2: who moves next
    if (!std::getline(in, line)) {
        throw FileException("'" + fileName + "' ends after line 1 (expected WHITE or BLACK on line 2).");
    }
    line = trim(line);
    if (line == "WHITE") {
        data.turn = Color::WHITE;
    } else if (line == "BLACK") {
        data.turn = Color::BLACK;
    } else {
        throw FileException("Line 2 of '" + fileName + "' must be WHITE or BLACK, not '" + line + "'.");
    }

    // Lines 3-10: the board, rank 8 first
    const std::string allowed = ".PNBRQKpnbrqk";
    for (int rank = 8; rank >= 1; rank--) {
        if (!std::getline(in, line)) {
            throw FileException("'" + fileName + "' ends before the board is complete (rank " +
                                std::to_string(rank) + " is missing).");
        }
        line = trim(line);
        bool ok = (line.size() == 8);
        for (size_t i = 0; ok && i < line.size(); i++) {
            ok = (allowed.find(line[i]) != std::string::npos);
        }
        if (!ok) {
            throw FileException("Rank " + std::to_string(rank) + " in '" + fileName + "' is broken: '" + line +
                                "'. Expected 8 characters from: " + allowed);
        }
        data.boardLines.push_back(line);
    }

    // Remaining lines: the move list
    while (std::getline(in, line)) {
        line = trim(line);
        if (!line.empty()) {
            data.moves.push_back(line);
        }
    }
    return data;
}

// ---------- leaderboard ----------

std::map<std::string, Player> FileManager::loadLeaderboard() const {
    std::map<std::string, Player> players;
    std::ifstream in(leaderboardFile);
    if (!in) {
        return players;  // no file yet = nobody has finished a game. Not an error.
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        lineNumber++;
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        std::istringstream parts(line);
        std::string name;
        int wins = 0;
        int losses = 0;
        int draws = 0;
        std::string extra;
        if (!(parts >> name >> wins >> losses >> draws) || (parts >> extra) || wins < 0 || losses < 0 || draws < 0) {
            throw FileException("Line " + std::to_string(lineNumber) + " of " + leaderboardFile +
                                " is broken: '" + line + "' (expected: name wins losses draws).");
        }
        Player player(name, Color::WHITE);
        player.setRecord(wins, losses, draws);
        players[name] = player;
    }
    return players;
}

void FileManager::saveLeaderboard(const std::map<std::string, Player>& players) const {
    std::ofstream out(leaderboardFile);
    if (!out) {
        throw FileException("Could not write " + leaderboardFile + ".");
    }
    for (std::map<std::string, Player>::const_iterator it = players.begin(); it != players.end(); ++it) {
        const Player& p = it->second;
        out << p.getName() << " " << p.getWins() << " " << p.getLosses() << " " << p.getDraws() << "\n";
    }
}

// Best player first: most wins, then fewest losses, then most draws, then by name.
static bool ranksHigher(const Player& a, const Player& b) {
    if (a.getWins() != b.getWins()) {
        return a.getWins() > b.getWins();
    }
    if (a.getLosses() != b.getLosses()) {
        return a.getLosses() < b.getLosses();
    }
    if (a.getDraws() != b.getDraws()) {
        return a.getDraws() > b.getDraws();
    }
    return a.getName() < b.getName();
}

std::vector<Player> FileManager::getRanking() const {
    std::map<std::string, Player> players = loadLeaderboard();
    std::vector<Player> ranking;
    for (std::map<std::string, Player>::const_iterator it = players.begin(); it != players.end(); ++it) {
        ranking.push_back(it->second);
    }
    std::sort(ranking.begin(), ranking.end(), ranksHigher);  // OOP: STL — std::sort with our own rule
    return ranking;
}
