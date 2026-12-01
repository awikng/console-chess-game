#ifndef GUI_GUIGAME_H
#define GUI_GUIGAME_H

#include <string>
#include <vector>

#include "BoardView.h"
#include "Button.h"
#include "RaylibWrapper.h"
#include "TextBox.h"
#include "Widget.h"

#include "../Board.h"
#include "../FileManager.h"
#include "../History.h"
#include "../Move.h"
#include "../Player.h"

enum class Screen { START, PLAYING, GAME_OVER, LEADERBOARD };
enum class Dialog { NONE, PROMOTION, CONFIRM_RESIGN, CONFIRM_DRAW, CONFIRM_NEW_GAME, SAVE_FILE, LOAD_FILE };
enum class Outcome { ONGOING, WHITE_WINS, BLACK_WINS, DRAW };

// The graphical version of the game. The chess rules all come from the same classes the console
// version uses (Board, the pieces, Move, History, Player, FileManager); this class only adds
// windows, mouse clicks and drawing.
class GuiGame {
private:
    // ----- game state -----
    // OOP: composition — the GUI game owns its Board, its History of moves and its BoardView
    Board board;
    History<Move> history;  // OOP: template class used with T = Move
    // OOP: association — the game works with two Player objects
    Player white;
    Player black;
    FileManager fileManager;
    Color turn;
    Outcome outcome;
    std::string resultTitle;
    std::string resultDetail;
    std::string leaderboardNote;

    Position selected;              // the clicked piece
    std::vector<Position> targets;  // its legal moves
    Position promotionFrom;         // a pawn move waiting for the promotion choice
    Position promotionTo;

    // ----- screens -----
    Screen screen;
    Dialog dialog;
    Screen leaderboardReturn;       // where the leaderboard's Back button goes
    std::vector<Player> ranking;
    std::string rankingError;
    std::string startError;
    std::string dialogError;
    std::string message;            // shown in the side panel
    bool messageIsError;
    int historyScroll;              // move list rows scrolled up from the newest move
    bool quitRequested;
    bool pointerCursor;             // show the hand cursor this frame?
    BoardView boardView;

    // ----- widgets -----
    TextBox whiteNameBox;
    TextBox blackNameBox;
    TextBox fileNameBox;
    Button startButton;
    Button startLoadButton;
    Button startLeaderboardButton;
    Button quitButton;
    Button undoButton;
    Button saveButton;
    Button loadButton;
    Button newGameButton;
    Button resignButton;
    Button drawButton;
    Button yesButton;
    Button noButton;
    Button fileOkButton;
    Button fileCancelButton;
    Button promotionCancelButton;
    Button playAgainButton;
    Button endLeaderboardButton;
    Button endMenuButton;
    Button backButton;
    std::vector<Button> demoButtons;      // quick picks in the Load dialog
    std::vector<std::string> demoFiles;

    // ----- chess actions (the same rules as the console Game) -----
    void startGame(const std::string& whiteName, const std::string& blackName);
    void clickSquare(Position square);
    void playMove(Position from, Position to, char promotion);
    void undoLastMove();
    void updateOutcome();
    void finishGame();
    void recordResultInLeaderboard();
    void saveGame(const std::string& fileName);
    void loadGame(const std::string& fileName);
    std::vector<Move> replayMoves(Board& target, const SaveData& data, const std::string& fileName,
                                  Color& turnAfter) const;
    bool boardMatches(const Board& target, const std::vector<std::string>& lines) const;
    void validateNames(const std::string& whiteName, const std::string& blackName) const;
    void setWindowIcon() const;  // title bar / taskbar icon (same art as the exe icon)
    void openLeaderboard(Screen returnTo);
    void openDialog(Dialog newDialog);
    void showMessage(const std::string& text, bool isError);
    Player& playerOf(Color color);
    const Player& playerOf(Color color) const;

    // ----- update (input) -----
    void update();
    void updateWidgets(const std::vector<Widget*>& widgets);
    void updateStartScreen();
    void updateGameScreen();
    void updateEndScreen();
    void updateLeaderboardScreen();
    void updateDialog();
    void updatePromotionDialog();
    void updateConfirmDialog();
    void updateFileDialog();

    // ----- drawing -----
    void draw() const;
    void drawWidgets(const std::vector<const Widget*>& widgets) const;
    void drawStartScreen() const;
    void drawGameScreen() const;
    void drawPlayerCard(Color side, float y) const;
    void drawStatus(rl::Rectangle box) const;
    void drawMoveList(rl::Rectangle box) const;
    void drawEndScreen() const;
    void drawLeaderboardScreen() const;
    void drawDialog() const;
    void drawDialogCard(rl::Rectangle card, const std::string& title) const;
    void drawPromotionDialog() const;
    void drawConfirmDialog() const;
    void drawFileDialog() const;
    rl::Rectangle promotionTile(int index) const;

public:
    // OOP: static member — counts the games finished while the program is open
    static int gamesFinished;

    GuiGame();
    void run();  // opens the window and runs until it is closed
};

#endif
