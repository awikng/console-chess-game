#ifndef GUI_GUIGAME_H
#define GUI_GUIGAME_H

#include <future>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

#include "BoardView.h"
#include "Button.h"
#include "TextBox.h"
#include "Widget.h"

#include "../Board.h"
#include "../Bot.h"
#include "../FileManager.h"
#include "../History.h"
#include "../Move.h"
#include "../Player.h"

enum class Screen { MENU, SETUP_FRIEND, SETUP_COMPUTER, PLAYING, GAME_OVER, LEADERBOARD };
enum class Dialog { NONE, PROMOTION, CONFIRM_RESIGN, CONFIRM_DRAW, CONFIRM_NEW_GAME, SAVE_FILE, LOAD_FILE };
enum class Outcome { ONGOING, WHITE_WINS, BLACK_WINS, DRAW };

// The graphical version of the game (SFML). The chess rules all come from the same classes the console
// version uses (Board, the pieces, Move, History, Player, FileManager, and the Bots); this class only adds
// the window, mouse clicks and drawing.
class GuiGame {
private:
    // ----- window -----
    sf::RenderWindow window;
    sf::View canvasView;            // the 1000 x 680 canvas, scaled to fit the window
    sf::Vector2f mouse;             // mouse position on the canvas
    sf::Cursor arrowCursor;
    sf::Cursor handCursor;
    bool handCursorShown;
    bool quitRequested;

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

    // ----- computer opponent -----
    bool vsComputer;
    Color computerColor;
    int computerLevel;              // 0 = Easy, 1 = Medium, 2 = Hard
    // OOP: runtime polymorphism — an EasyBot, MediumBot or HardBot used through a Bot* (made with new)
    Bot* bot;
    Board botBoard;                 // a copy of the position for the computer to think on
    // The computer's answer, worked out on a second thread so the window never freezes.
    // (Declared after botBoard, so it is destroyed first: the thread is finished before botBoard goes.)
    std::future<Move> botMove;
    bool botThinking;
    sf::Clock thinkClock;

    // ----- screens -----
    Screen screen;
    Dialog dialog;
    Screen leaderboardReturn;       // where the leaderboard's Back button goes
    std::vector<Player> ranking;
    std::string rankingError;
    std::string setupError;
    std::string dialogError;
    std::string message;            // shown in the side panel
    bool messageIsError;
    int historyScroll;              // move list rows scrolled up from the newest move
    Color chosenColor;              // Play with Computer: the side the human wants
    int chosenLevel;                // Play with Computer: 0 = Easy, 1 = Medium, 2 = Hard
    BoardView boardView;

    // ----- widgets -----
    Button friendButton;            // main menu
    Button computerButton;
    Button menuLoadButton;
    Button menuLeaderboardButton;
    Button exitButton;
    TextBox whiteNameBox;           // Play with Friend
    TextBox blackNameBox;
    Button friendStartButton;
    Button friendBackButton;
    TextBox humanNameBox;           // Play with Computer
    Button playWhiteButton;
    Button playBlackButton;
    std::vector<Button> levelButtons;
    Button computerStartButton;
    Button computerBackButton;
    Button undoButton;              // side panel
    Button saveButton;
    Button loadButton;
    Button newGameButton;
    Button resignButton;
    Button drawButton;
    Button yesButton;               // dialogs
    Button noButton;
    TextBox fileNameBox;
    Button fileOkButton;
    Button fileCancelButton;
    Button promotionCancelButton;
    std::vector<Button> demoButtons;      // quick picks in the Load dialog
    std::vector<std::string> demoFiles;
    Button playAgainButton;         // end screen
    Button endLeaderboardButton;
    Button endMenuButton;
    Button backButton;              // leaderboard

    // ----- chess actions (the same rules as the console Game) -----
    void startGame(const std::string& whiteName, const std::string& blackName);
    void clickSquare(Position square);
    void playMove(Position from, Position to, char promotion);
    Move undoOneMove();
    void undoLastMove();
    bool canUndo() const;
    void offerDraw();
    void updateOutcome();
    void finishGame();
    void recordResultInLeaderboard();
    void saveGame(const std::string& fileName);
    void loadGame(const std::string& fileName);
    std::vector<Move> replayMoves(Board& target, const SaveData& data, const std::string& fileName,
                                  Color& turnAfter) const;
    bool boardMatches(const Board& target, const std::vector<std::string>& lines) const;
    void validateName(const std::string& name) const;
    void validateNames(const std::string& whiteName, const std::string& blackName) const;
    void openLeaderboard(Screen returnTo);
    void openDialog(Dialog newDialog);
    void showMessage(const std::string& text, bool isError);
    Player& playerOf(Color color);
    const Player& playerOf(Color color) const;

    // ----- computer opponent -----
    void playAgainstComputer(int level, Color side);
    void playAgainstFriend();
    void chooseOpponentFromNames(const std::string& whiteName, const std::string& blackName);
    bool isComputerTurn() const;
    void updateComputer();
    void startComputerMove();
    void finishComputerMove();
    void waitForComputer();

    // ----- window -----
    void openWindow();
    void setWindowIcon();
    void updateView(unsigned int width, unsigned int height);
    sf::Vector2f toCanvas(int x, int y) const;

    // ----- input (events) -----
    void processEvents();
    void handleEvent(const sf::Event& event);
    void sendEvent(const std::vector<Widget*>& widgets, const sf::Event& event);
    void handleMenuEvent(const sf::Event& event);
    void handleFriendSetupEvent(const sf::Event& event);
    void handleComputerSetupEvent(const sf::Event& event);
    void handleGameEvent(const sf::Event& event);
    void handleEndEvent(const sf::Event& event);
    void handleLeaderboardEvent(const sf::Event& event);
    void handlePromotionEvent(const sf::Event& event);
    void handleConfirmEvent(const sf::Event& event);
    void handleFileEvent(const sf::Event& event);

    // ----- once per frame -----
    void update();
    void updateButtons();
    void updateHover();
    std::vector<Widget*> screenWidgets();  // the widgets that get events and hover on this screen
    std::vector<Widget*> dialogWidgets();
    bool boardIsClickable() const;
    BoardHighlights makeHighlights() const;

    // ----- drawing -----
    void draw(sf::RenderTarget& target) const;
    void drawMenuScreen(sf::RenderTarget& target) const;
    void drawFriendSetupScreen(sf::RenderTarget& target) const;
    void drawComputerSetupScreen(sf::RenderTarget& target) const;
    void drawTitle(sf::RenderTarget& target, const std::string& title) const;
    void drawGameScreen(sf::RenderTarget& target) const;
    void drawPlayerCard(sf::RenderTarget& target, Color side, float y) const;
    void drawStatus(sf::RenderTarget& target, sf::FloatRect box) const;
    void drawMoveList(sf::RenderTarget& target, sf::FloatRect box) const;
    void drawEndScreen(sf::RenderTarget& target) const;
    void drawLeaderboardScreen(sf::RenderTarget& target) const;
    void drawDialog(sf::RenderTarget& target) const;
    void drawDialogCard(sf::RenderTarget& target, sf::FloatRect card, const std::string& title) const;
    void drawPromotionDialog(sf::RenderTarget& target) const;
    void drawConfirmDialog(sf::RenderTarget& target) const;
    void drawFileDialog(sf::RenderTarget& target) const;
    sf::FloatRect promotionTile(int index) const;

public:
    // OOP: static member — counts the games finished while the program is open
    static int gamesFinished;

    GuiGame();
    // OOP: destructor — waits for a computer move still being worked out, then deletes the Bot
    ~GuiGame();

    // Owns a Bot* and a thread result, so copying it makes no sense
    GuiGame(const GuiGame&) = delete;
    GuiGame& operator=(const GuiGame&) = delete;

    void run();  // opens the window and runs until it is closed
};

#endif
