#ifndef GAME_H
#define GAME_H

#include <string>
#include <vector>

#include "Board.h"
#include "FileManager.h"
#include "Templates.h"
#include "Position.h"
#include "Player.h"

enum class GameResult { ONGOING, WHITE_WINS, BLACK_WINS, DRAW };

class Game {
private:
    // OOP: composition — a Game is made of a Board and a History of moves
    Board board;
    History<Move> history;  // OOP: template class used with T = Move

    // OOP: association — the Game works with two Player objects
    Player white;
    Player black;

    FileManager fileManager;  // used to save/load games and the leaderboard

    Color turn;
    GameResult result;
    std::string resultText;               // e.g. "Checkmate! Owais wins."
    std::string message;                  // feedback shown under the board
    std::vector<Position> markedSquares;  // targets shown by the "moves e2" command
    Position selectedSquare;

    // --- menu screens ---
    void printBigBanner() const;
    void newGameMenu();
    void loadGameMenu();
    void showLeaderboard();
    std::string readPlayerName(const std::string& prompt, const std::string& otherName) const;

    // --- playing ---
    void playLoop();
    bool handleCommand(const std::string& input);   // false = leave the game loop
    void handleMove(const std::string& text);
    void checkOwnPiece(Position from) const;
    char askPromotionPiece() const;
    void showMoves(const std::string& squareText);
    void showHistory() const;
    void showHelp() const;
    void saveCommand();
    bool resignCommand();
    bool drawCommand();
    void updateResult();
    void finishGame();
    void recordResultInLeaderboard(std::string& note);

    // --- drawing ---
    void drawScreen();
    void drawBoard();
    void drawSquare(Position pos, Position lastFrom, Position lastTo, Position kingInCheck);
    std::vector<std::string> buildSidePanel() const;

    Player& playerOf(Color color);
    const Player& playerOf(Color color) const;
    void waitForEnter() const;

public:
    // OOP: static member — how many games have finished since the program started
    static int totalGames;

    Game();

    void run();  // shows the main menu until the user chooses Exit

    // Public so the automated tests can drive a game without the keyboard
    void startNewGame(const std::string& whiteName, const std::string& blackName);
    void playMoveText(const std::string& text);  // checks whose turn it is, then plays the move
    void undoLastMove();
    void saveToFile(const std::string& fileName) const;
    void loadFromFile(const std::string& fileName);

    const Board& getBoard() const;
    Color getTurn() const;
    int getMoveCount() const;
    std::string getWhiteName() const;
    std::string getBlackName() const;
};

#endif
