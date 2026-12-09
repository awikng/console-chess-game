#include "GuiGame.h"
#include "IconData.h"
#include "Ui.h"

#include "../Bots.h"
#include "../Exceptions.h"
#include "../Pieces.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <functional>
#include <sstream>

// OOP: static member definition
int GuiGame::gamesFinished = 0;

// ----- layout of the 1000 x 680 canvas -----
static const float PANEL_X = 648.0f;      // side panel
static const float PANEL_W = 332.0f;
static const float DIALOG_W = 460.0f;
static const int MOVE_ROWS = 9;           // rows visible in the move list

// The computer's player names, by level (0 = Easy, 1 = Medium, 2 = Hard).
// They are saved in save files and the leaderboard like any other name, so people may not use them.
static const char* const COMPUTER_NAMES[3] = {"EasyBot", "MediumBot", "HardBot"};
static const char* const LEVEL_TEXT[3] = {"Easy: plays random legal moves. Good for beginners.",
                                          "Medium: looks one move ahead and grabs free pieces.",
                                          "Hard: thinks 4 moves ahead (minimax + alpha-beta)."};

static sf::FloatRect centeredCard(float width, float height) {
    return sf::FloatRect((Ui::WIDTH - width) / 2.0f, (Ui::HEIGHT - height) / 2.0f, width, height);
}

static sf::FloatRect panelButton(int index) {  // 3 x 2 grid at the bottom of the side panel
    float width = (PANEL_W - 20.0f) / 3.0f;
    float x = PANEL_X + (index % 3) * (width + 10.0f);
    float y = 548.0f + (index / 3) * 56.0f;
    return sf::FloatRect(x, y, width, 46.0f);
}

static std::string removeSpaces(const std::string& text) {
    std::string result;
    for (size_t i = 0; i < text.size(); i++) {
        if (!std::isspace(static_cast<unsigned char>(text[i]))) {
            result += text[i];
        }
    }
    return result;
}

static std::string toLower(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

// Is this one of the computer's names? Not case-sensitive, so "hardbot" is refused too.
static bool isComputerName(const std::string& name) {
    for (int i = 0; i < 3; i++) {
        if (toLower(name) == toLower(COMPUTER_NAMES[i])) {
            return true;
        }
    }
    return false;
}

// The level of a computer name exactly as we write it ("HardBot" -> 2), or -1 for a person
static int computerLevelOf(const std::string& name) {
    for (int i = 0; i < 3; i++) {
        if (name == COMPUTER_NAMES[i]) {
            return i;
        }
    }
    return -1;
}

static bool isLeftClick(const sf::Event& event) {
    return event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left;
}

static bool isKey(const sf::Event& event, sf::Keyboard::Key key) {
    return event.type == sf::Event::KeyPressed && event.key.code == key;
}

GuiGame::GuiGame()
    : handCursorShown(false), quitRequested(false),
      white("White", Color::WHITE), black("Black", Color::BLACK),
      turn(Color::WHITE), outcome(Outcome::ONGOING),
      computer(nullptr), network(nullptr), computerColor(Color::BLACK), turnStarted(false),
      connection(nullptr), hosting(false), onlineColor(Color::WHITE), drawOfferSent(false),
      drawOfferReceived(false), rematchOfferSent(false), rematchOfferReceived(false), rematchPossible(false),
      screen(Screen::MENU), dialog(Dialog::NONE), leaderboardReturn(Screen::MENU),
      messageIsError(false), historyScroll(0), chosenColor(Color::WHITE), chosenLevel(1),
      boardView(52.0f, 40.0f, 70.0f),
      friendButton(sf::FloatRect(350, 244, 300, 46), "Play with Friend", ButtonStyle::PRIMARY),
      computerButton(sf::FloatRect(350, 300, 300, 46), "Play with Computer", ButtonStyle::PRIMARY),
      menuLoadButton(sf::FloatRect(350, 412, 300, 46), "Load Game"),
      menuLeaderboardButton(sf::FloatRect(350, 468, 300, 46), "Leaderboard"),
      onlineButton(sf::FloatRect(350, 356, 300, 46), "Play Online", ButtonStyle::PRIMARY),
      exitButton(sf::FloatRect(350, 534, 300, 46), "Exit", ButtonStyle::DANGER),
      whiteNameBox(sf::FloatRect(330, 208, 340, 44), "one word, e.g. Owais", 12),
      blackNameBox(sf::FloatRect(330, 300, 340, 44), "one word, e.g. Haris", 12),
      friendStartButton(sf::FloatRect(330, 392, 340, 50), "Start Game", ButtonStyle::PRIMARY),
      friendBackButton(sf::FloatRect(330, 454, 340, 42), "Back"),
      humanNameBox(sf::FloatRect(300, 184, 400, 44), "one word, e.g. Owais", 12),
      playWhiteButton(sf::FloatRect(300, 274, 196, 42), "White (move first)"),
      playBlackButton(sf::FloatRect(504, 274, 196, 42), "Black"),
      computerStartButton(sf::FloatRect(300, 478, 400, 50), "Start Game", ButtonStyle::PRIMARY),
      computerBackButton(sf::FloatRect(300, 540, 400, 42), "Back"),
      onlineNameBox(sf::FloatRect(300, 184, 400, 44), "one word, e.g. Owais", 12),
      hostIpBox(sf::FloatRect(300, 386, 400, 44), "the host's IP, e.g. 192.168.1.5", 40),
      hostButton(sf::FloatRect(300, 274, 400, 46), "Host Game (you play White)", ButtonStyle::PRIMARY),
      joinButton(sf::FloatRect(300, 440, 400, 46), "Join Game (you play Black)", ButtonStyle::PRIMARY),
      onlineBackButton(sf::FloatRect(300, 540, 400, 42), "Back"),
      cancelOnlineButton(sf::FloatRect(400, 444, 200, 46), "Cancel", ButtonStyle::DANGER),
      undoButton(panelButton(0), "Undo"),
      saveButton(panelButton(1), "Save"),
      loadButton(panelButton(2), "Load"),
      newGameButton(panelButton(3), "New Game"),
      resignButton(panelButton(4), "Resign", ButtonStyle::DANGER),
      drawButton(panelButton(5), "Draw"),
      yesButton(sf::FloatRect(0, 0, 180, 46), "Yes", ButtonStyle::PRIMARY),
      noButton(sf::FloatRect(0, 0, 180, 46), "No"),
      fileNameBox(sf::FloatRect(0, 0, DIALOG_W - 60, 44), "savegame.txt", 60),
      fileOkButton(sf::FloatRect(0, 0, 180, 46), "OK", ButtonStyle::PRIMARY),
      fileCancelButton(sf::FloatRect(0, 0, 180, 46), "Cancel"),
      promotionCancelButton(sf::FloatRect(0, 0, 180, 42), "Cancel"),
      playAgainButton(sf::FloatRect(0, 0, 150, 48), "Play Again", ButtonStyle::PRIMARY),
      endLeaderboardButton(sf::FloatRect(0, 0, 150, 48), "Leaderboard"),
      endMenuButton(sf::FloatRect(0, 0, 150, 48), "Main Menu"),
      backButton(sf::FloatRect((Ui::WIDTH - 200) / 2.0f, 590, 200, 48), "Back") {
    boardView.setBoard(&board);
    sides[0] = new LocalPlayer();  // two people at this computer, until something else is chosen
    sides[1] = new LocalPlayer();

    const char* levelLabels[3] = {"Easy", "Medium", "Hard"};
    for (int i = 0; i < 3; i++) {
        levelButtons.push_back(Button(sf::FloatRect(300 + i * 136.0f, 362, 128, 42), levelLabels[i]));
    }

    // The demo saves shipped in demo/ (see README.md)
    const char* labels[5] = {"Scholar's mate", "Promotion", "Castling", "En passant", "Stalemate"};
    const char* files[5] = {"demo/scholars_mate.txt", "demo/promotion.txt", "demo/castling.txt",
                            "demo/en_passant.txt", "demo/stalemate.txt"};
    for (int i = 0; i < 5; i++) {
        demoButtons.push_back(Button(sf::FloatRect(0, 0, 128, 36), labels[i]));
        demoFiles.push_back(files[i]);
    }

    // Dialogs and the end screen always sit in the middle of the canvas
    sf::FloatRect confirm = centeredCard(DIALOG_W, 210);
    yesButton.setBounds(sf::FloatRect(confirm.left + 40, confirm.top + 140, 180, 46));
    noButton.setBounds(sf::FloatRect(confirm.left + confirm.width - 220, confirm.top + 140, 180, 46));

    sf::FloatRect promotion = centeredCard(DIALOG_W, 250);
    promotionCancelButton.setBounds(
        sf::FloatRect(promotion.left + (promotion.width - 180) / 2.0f, promotion.top + 186, 180, 42));

    sf::FloatRect end = centeredCard(540, 250);
    float buttonY = end.top + end.height - 72;
    playAgainButton.setBounds(sf::FloatRect(end.left + 30, buttonY, 150, 48));
    endLeaderboardButton.setBounds(sf::FloatRect(end.left + 195, buttonY, 150, 48));
    endMenuButton.setBounds(sf::FloatRect(end.left + 360, buttonY, 150, 48));
}

GuiGame::~GuiGame() {
    deleteSides();       // a Bot that is still thinking finishes first
    delete connection;   // deleting nullptr is allowed and does nothing
    for (size_t i = 0; i < closingConnections.size(); i++) {
        delete closingConnections[i];  // waits for a connect attempt that is still running
    }
}

// =============================================================================================
//  Window and main loop
// =============================================================================================

void GuiGame::run() {
    openWindow();
    if (!Ui::loadFonts()) {
        Ui::showError("Could not load the font (assets/DejaVuSans.ttf).");
        window.close();
        return;
    }
    if (!PieceArt::load()) {
        Ui::showError("Could not draw the chess pieces (the graphics card refused a texture).");
        Ui::unloadFonts();
        window.close();
        return;
    }

    while (window.isOpen() && !quitRequested) {
        processEvents();
        update();

        window.clear(Ui::LETTERBOX);  // the bars beside the canvas when the window has another shape
        draw(window);
        window.display();
    }

    // Free the textures and fonts while the window (and its OpenGL context) still exists
    PieceArt::unload();
    Ui::unloadFonts();
    window.close();
}

void GuiGame::openWindow() {
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;  // smooth edges on circles and slanted lines
    window.create(sf::VideoMode(static_cast<unsigned int>(Ui::WIDTH), static_cast<unsigned int>(Ui::HEIGHT)),
                  "Royal Chess", sf::Style::Default, settings);
    window.setFramerateLimit(60);
    setWindowIcon();
    arrowCursor.loadFromSystem(sf::Cursor::Arrow);
    handCursor.loadFromSystem(sf::Cursor::Hand);
    updateView(window.getSize().x, window.getSize().y);
}

// The icon PNG is compiled into the exe (gui/IconData.h), so no icon file has to sit next to it.
void GuiGame::setWindowIcon() {
    sf::Image icon;
    if (icon.loadFromMemory(ICON_32_PNG, sizeof(ICON_32_PNG))) {
        window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
    }
}

// Everything is laid out on a 1000 x 680 canvas. The view scales the canvas to fit the window
// and centres it (grey bars fill the rest), so the game also looks right maximised on a projector.
void GuiGame::updateView(unsigned int width, unsigned int height) {
    if (width == 0 || height == 0) {
        return;  // minimised
    }
    float scale = std::min(width / Ui::WIDTH, height / Ui::HEIGHT);
    float viewWidth = Ui::WIDTH * scale / width;     // part of the window the canvas uses (0..1)
    float viewHeight = Ui::HEIGHT * scale / height;

    canvasView.setSize(Ui::WIDTH, Ui::HEIGHT);
    canvasView.setCenter(Ui::WIDTH / 2.0f, Ui::HEIGHT / 2.0f);
    canvasView.setViewport(sf::FloatRect((1.0f - viewWidth) / 2.0f, (1.0f - viewHeight) / 2.0f, viewWidth, viewHeight));
    window.setView(canvasView);
    Ui::setRenderScale(scale);
}

// A mouse position in window pixels -> the same point on the canvas. Because every click goes through
// here, clicks land on the right square and button after resizing or maximising.
sf::Vector2f GuiGame::toCanvas(int x, int y) const {
    return window.mapPixelToCoords(sf::Vector2i(x, y), canvasView);
}

// =============================================================================================
//  Chess actions
// =============================================================================================

Player& GuiGame::playerOf(Color color) {
    return color == Color::WHITE ? white : black;
}

const Player& GuiGame::playerOf(Color color) const {
    return color == Color::WHITE ? white : black;
}

void GuiGame::showMessage(const std::string& text, bool isError) {
    message = text;
    messageIsError = isError;
}

void GuiGame::validateName(const std::string& name) const {
    if (name.empty()) {
        throw InvalidInputException("Please type your name.");
    }
    if (isComputerName(name)) {
        throw InvalidInputException("\"" + name + "\" is the computer's name. Please choose another one.");
    }
}

void GuiGame::validateNames(const std::string& whiteName, const std::string& blackName) const {
    if (whiteName.empty() || blackName.empty()) {
        throw InvalidInputException("Please type a name for both players.");
    }
    validateName(whiteName);
    validateName(blackName);
    if (whiteName == blackName) {
        throw InvalidInputException("The two players need different names.");
    }
}

void GuiGame::startGame(const std::string& whiteName, const std::string& blackName) {
    sides[0]->cancelTurn();  // a Bot still thinking about the old game stops (its answer is thrown away)
    sides[1]->cancelTurn();
    turnStarted = false;
    board.reset();
    history.clear();
    white = Player(whiteName, Color::WHITE);
    black = Player(blackName, Color::BLACK);
    turn = Color::WHITE;
    outcome = Outcome::ONGOING;
    selected = Position();
    targets.clear();
    historyScroll = 0;
    if (computer != nullptr) {
        humanNameBox.setText(playerOf(opposite(computerColor)).getName());
    } else if (network != nullptr) {
        onlineNameBox.setText(playerOf(onlineColor).getName());
    } else {
        whiteNameBox.setText(whiteName);
        blackNameBox.setText(blackName);
    }
    showMessage("", false);
    screen = Screen::PLAYING;
    dialog = Dialog::NONE;
}

// Click on your own piece = select it. Click on a highlighted square = move there.
void GuiGame::clickSquare(Position square) {
    bool isTarget = std::find(targets.begin(), targets.end(), square) != targets.end();  // OOP: STL — std::find
    if (selected.isValid() && isTarget) {
        if (board.isPromotionMove(selected, square)) {
            promotionFrom = selected;
            promotionTo = square;
            openDialog(Dialog::PROMOTION);
        } else {
            playMove(selected, square, 'Q');
        }
        return;
    }

    Piece* piece = board.getPiece(square);
    if (piece != nullptr && piece->getColor() == turn && square != selected) {
        selected = square;
        targets = board.getLegalTargets(square);
        if (targets.empty()) {
            showMessage("That " + piece->getName() + " has no legal moves.", true);
        } else {
            showMessage("", false);
        }
        return;
    }
    selected = Position();
    targets.clear();
}

void GuiGame::playMove(Position from, Position to, char promotion) {
    // OOP: exception handling — Board refuses illegal moves with an InvalidMoveException
    try {
        // OOP: function overloading — the (Position, Position, char) version of Board::movePiece
        Move move = board.movePiece(from, to, promotion);
        if (move.getCapturedPiece() != nullptr) {
            playerOf(turn).addCaptured(move.getCapturedPiece());
        }
        history.push(move);
        Color mover = turn;
        turn = opposite(turn);
        turnStarted = false;
        showMessage("", false);
        // Both sides hear about every move (a NetworkPlayer sends OUR moves to the other computer)
        sides[0]->movePlayed(move, mover);
        sides[1]->movePlayed(move, mover);
    } catch (const InvalidMoveException& e) {
        showMessage(e.what(), true);
    }
    selected = Position();
    targets.clear();
    historyScroll = 0;
    updateOutcome();
}

Move GuiGame::undoOneMove() {
    Move last = history.pop();
    board.undoMove(last);
    turn = opposite(turn);
    if (last.getCapturedPiece() != nullptr) {
        playerOf(turn).removeLastCaptured();
    }
    return last;
}

// Takes back moves until it is the turn of a person at this computer again: against a friend that is
// one move, against the computer it is the computer's reply AND your own move.
void GuiGame::undoLastMove() {
    if (!canUndo()) {
        showMessage("There are no moves to undo.", true);
        return;
    }
    sideOf(turn)->cancelTurn();
    turnStarted = false;
    Move last = undoOneMove();
    int undone = 1;
    while (!sideOf(turn)->usesMouse() && !history.empty()) {
        undoOneMove();
        undone++;
    }
    if (undone == 2) {
        showMessage("Took back your last move and the computer's reply.", false);
    } else {
        showMessage("Took back " + colorName(turn) + "'s move " + last.toString() + ".", false);
    }
    selected = Position();
    targets.clear();
    historyScroll = 0;
}

// Undo needs a move made at THIS computer to take back. Online it is never allowed.
bool GuiGame::canUndo() const {
    // OOP: runtime polymorphism — LocalPlayer and Bot allow undo, NetworkPlayer does not
    if (!sides[0]->allowsUndo() || !sides[1]->allowsUndo()) {
        return false;
    }
    // Games always start from the normal position, so White made moves 1, 3, 5, ... and Black 2, 4, 6, ...
    for (int i = 0; i < history.size(); i++) {
        Color mover = (i % 2 == 0) ? Color::WHITE : Color::BLACK;
        if (sideOf(mover)->usesMouse()) {
            return true;
        }
    }
    return false;
}

// Against the computer: it accepts a draw only if it is behind on material (it has captured less)
void GuiGame::offerDrawToComputer() {
    const Player& computer = playerOf(computerColor);
    const Player& human = playerOf(opposite(computerColor));
    if (computer.getMaterial() < human.getMaterial()) {
        outcome = Outcome::DRAW;
        resultTitle = "Draw agreed";
        resultDetail = computer.getName() + " accepted your draw offer.";
        finishGame();
    } else {
        showMessage(computer.getName() + " declined the draw. Play on!", false);
    }
}

// Checkmate, stalemate, or only the two kings left
void GuiGame::updateOutcome() {
    if (board.getPieces(Color::WHITE).size() == 1 && board.getPieces(Color::BLACK).size() == 1) {
        outcome = Outcome::DRAW;
        resultTitle = "Draw";
        resultDetail = "Only the two Kings are left - nobody can win.";
        finishGame();
        return;
    }
    if (!board.generateLegalMoves(turn).empty()) {
        return;
    }
    if (board.isInCheck(turn)) {
        outcome = (turn == Color::WHITE) ? Outcome::BLACK_WINS : Outcome::WHITE_WINS;
        resultTitle = "Checkmate!";
        resultDetail = playerOf(opposite(turn)).getName() + " (" + colorName(opposite(turn)) + ") wins.";
    } else {
        outcome = Outcome::DRAW;
        resultTitle = "Stalemate";
        resultDetail = playerOf(turn).getName() + " has no legal move but is not in check. It's a draw.";
    }
    finishGame();
}

void GuiGame::finishGame() {
    gamesFinished++;
    sides[0]->cancelTurn();
    sides[1]->cancelTurn();
    turnStarted = false;
    if (network != nullptr) {
        network->endGame();  // moves that still arrive are ignored now
        drawOfferSent = false;
        drawOfferReceived = false;
        rematchOfferSent = false;
        rematchOfferReceived = false;
        rematchPossible = true;
        onlineNote = "";
    }
    recordResultInLeaderboard();
    selected = Position();
    targets.clear();
    dialog = Dialog::NONE;
    screen = Screen::GAME_OVER;
}

void GuiGame::recordResultInLeaderboard() {
    try {
        // OOP: STL — std::map<std::string, Player> read from leaderboard.txt by FileManager
        std::map<std::string, Player> table = fileManager.loadLeaderboard();
        std::string whiteName = white.getName();
        std::string blackName = black.getName();
        if (table.find(whiteName) == table.end()) {
            table[whiteName] = Player(whiteName, Color::WHITE);
        }
        if (table.find(blackName) == table.end()) {
            table[blackName] = Player(blackName, Color::BLACK);
        }

        if (outcome == Outcome::WHITE_WINS) {
            ++table[whiteName];  // OOP: operator++ adds a win
            table[blackName].addLoss();
        } else if (outcome == Outcome::BLACK_WINS) {
            ++table[blackName];
            table[whiteName].addLoss();
        } else {
            table[whiteName].addDraw();
            table[blackName].addDraw();
        }
        fileManager.saveLeaderboard(table);
        leaderboardNote = "Leaderboard updated.";
    } catch (const FileException& e) {
        leaderboardNote = std::string("Leaderboard NOT updated: ") + e.what();
    }
}

void GuiGame::saveGame(const std::string& fileName) {
    // OOP: file handling — FileManager writes the file with ofstream (throws FileException on failure)
    fileManager.saveGame(fileName, white.getName(), black.getName(), turn, board, history.getAll());
}

// Plays the moves of a save file on 'target', exactly like the console version does.
// Throws FileException if a move is broken or illegal.
std::vector<Move> GuiGame::replayMoves(Board& target, const SaveData& data, const std::string& fileName,
                                       Color& turnAfter) const {
    std::vector<Move> played;
    Color side = Color::WHITE;
    for (size_t i = 0; i < data.moves.size(); i++) {
        std::string where = "Move " + std::to_string(i + 1) + " (\"" + data.moves[i] + "\") in " + fileName;
        try {
            std::string compact = removeSpaces(data.moves[i]);
            if (compact.size() < 4) {
                throw InvalidInputException("it is too short");
            }
            Piece* piece = target.getPiece(Position(compact.substr(0, 2)));
            if (piece == nullptr || piece->getColor() != side) {
                throw InvalidMoveException("it is " + colorName(side) + "'s turn but that is not their piece");
            }
            // OOP: function overloading — the string version of Board::movePiece
            played.push_back(target.movePiece(compact));
            side = opposite(side);
        } catch (const InvalidMoveException& e) {
            throw FileException(where + " is not legal: " + e.what());
        } catch (const InvalidInputException& e) {
            throw FileException(where + " cannot be read: " + e.what());
        }
    }
    turnAfter = side;
    return played;
}

bool GuiGame::boardMatches(const Board& target, const std::vector<std::string>& lines) const {
    std::ostringstream text;
    text << target;  // OOP: operator<< for Board (rank 8 first, the save-file format)
    std::istringstream rows(text.str());
    std::string row;
    for (size_t i = 0; i < lines.size(); i++) {
        std::getline(rows, row);
        if (row != lines[i]) {
            return false;
        }
    }
    return true;
}

void GuiGame::loadGame(const std::string& fileName) {
    SaveData data = fileManager.loadGame(fileName);  // throws FileException

    // 1. Check the whole file on a spare board first, so a broken file never spoils the current game
    {
        Board check;
        Color turnAfter = Color::WHITE;
        replayMoves(check, data, fileName, turnAfter);
        if (!boardMatches(check, data.boardLines)) {
            throw FileException("The board in " + fileName + " does not match its move list. "
                                "Was the file edited by hand?");
        }
        if (turnAfter != data.turn) {
            throw FileException(fileName + " says " + colorName(data.turn) + " moves next, but after its moves it is " +
                                colorName(turnAfter) + "'s turn.");
        }
    }

    // 2. The file is good: replay it for real (this rebuilds castling rights, en passant and undo history).
    //    A player called EasyBot / MediumBot / HardBot means the game was against the computer.
    chooseOpponentFromNames(data.whiteName, data.blackName);
    startGame(data.whiteName, data.blackName);
    Color turnAfter = Color::WHITE;
    std::vector<Move> played = replayMoves(board, data, fileName, turnAfter);
    for (size_t i = 0; i < played.size(); i++) {
        Color mover = (i % 2 == 0) ? Color::WHITE : Color::BLACK;
        if (played[i].getCapturedPiece() != nullptr) {
            playerOf(mover).addCaptured(played[i].getCapturedPiece());
        }
        history.push(played[i]);
    }
    turn = turnAfter;
    showMessage("Loaded " + fileName + " (" + std::to_string(played.size()) + " moves).", false);
    updateOutcome();
}

void GuiGame::openLeaderboard(Screen returnTo) {
    leaderboardReturn = returnTo;
    rankingError = "";
    ranking.clear();
    try {
        ranking = fileManager.getRanking();  // OOP: STL — sorted with std::sort inside FileManager
    } catch (const FileException& e) {
        rankingError = e.what();
    }
    screen = Screen::LEADERBOARD;
}

void GuiGame::openDialog(Dialog newDialog) {
    dialog = newDialog;
    dialogError = "";
    if (dialog != Dialog::SAVE_FILE && dialog != Dialog::LOAD_FILE) {
        return;
    }

    // Lay out the file dialog (the Load version is taller: it also has the demo buttons)
    bool loading = (dialog == Dialog::LOAD_FILE);
    sf::FloatRect card = centeredCard(DIALOG_W, loading ? 330.0f : 230.0f);
    fileNameBox.setBounds(sf::FloatRect(card.left + 30, card.top + 70, card.width - 60, 44));
    fileNameBox.setText("savegame.txt");
    fileNameBox.setFocused(true);
    float buttonY = card.top + card.height - 66;
    fileOkButton.setLabel(loading ? "Load" : "Save");
    fileOkButton.setBounds(sf::FloatRect(card.left + 40, buttonY, 180, 46));
    fileCancelButton.setBounds(sf::FloatRect(card.left + card.width - 220, buttonY, 180, 46));
    for (size_t i = 0; i < demoButtons.size(); i++) {
        float x = card.left + 30 + (i % 3) * 136.0f;
        float y = card.top + 152 + (i / 3) * 44.0f;
        demoButtons[i].setBounds(sf::FloatRect(x, y, 128, 36));
    }
}

// =============================================================================================
//  Who decides the moves: LocalPlayer, Bot or NetworkPlayer, all used through Opponent*
// =============================================================================================

// Deletes the old sides and uses these two (both made with new; GuiGame deletes them later)
void GuiGame::setSides(Opponent* whiteSide, Opponent* blackSide) {
    deleteSides();
    sides[0] = whiteSide;
    sides[1] = blackSide;
    turnStarted = false;
}

void GuiGame::deleteSides() {
    for (int i = 0; i < 2; i++) {
        if (sides[i] != nullptr) {
            sides[i]->cancelTurn();  // a Bot still thinking finishes first
            // OOP: virtual destructor — deleting through Opponent* runs ~Bot / ~NetworkPlayer as well
            delete sides[i];
            sides[i] = nullptr;
        }
    }
    computer = nullptr;
    network = nullptr;
}

Opponent* GuiGame::sideOf(Color color) const {
    return sides[color == Color::WHITE ? 0 : 1];
}

bool GuiGame::isMouseTurn() const {
    return sideOf(turn)->usesMouse();
}

// Called every frame. Tells the side to move that its turn has begun, and plays its move once it has one.
// For a LocalPlayer nothing happens here: the mouse plays its moves (clickSquare).
void GuiGame::updateTurn() {
    if (screen != Screen::PLAYING || outcome != Outcome::ONGOING || dialog != Dialog::NONE) {
        return;
    }
    Opponent* side = sideOf(turn);
    if (!turnStarted) {
        // OOP: runtime polymorphism — LocalPlayer::beginTurn, Bot::beginTurn or NetworkPlayer::beginTurn
        side->beginTurn(board, turn);
        turnStarted = true;
        turnClock.restart();
        selected = Position();
        targets.clear();
    }
    Move move;
    // OOP: runtime polymorphism — a Bot answers when its thread is done, a NetworkPlayer when a MOVE arrived
    if (side->pollMove(move)) {
        char promotion = move.isPromotion() ? move.getPromotion() : 'Q';
        playMove(move.getFrom(), move.getTo(), promotion);
    }
}

// 'side' is the colour the COMPUTER plays
void GuiGame::playAgainstComputer(int level, Color side) {
    Bot* bot = nullptr;
    // OOP: runtime polymorphism — an EasyBot, MediumBot or HardBot, used through a Bot* (made with new)
    if (level == 0) {
        bot = new EasyBot();
    } else if (level == 1) {
        bot = new MediumBot();
    } else {
        bot = new HardBot();
    }
    if (side == Color::WHITE) {
        setSides(bot, new LocalPlayer());
    } else {
        setSides(new LocalPlayer(), bot);
    }
    computer = bot;
    computerColor = side;
}

void GuiGame::playAgainstFriend() {
    setSides(new LocalPlayer(), new LocalPlayer());
}

// A loaded game is against the computer if exactly one player has a computer name
void GuiGame::chooseOpponentFromNames(const std::string& whiteName, const std::string& blackName) {
    int whiteLevel = computerLevelOf(whiteName);
    int blackLevel = computerLevelOf(blackName);
    if (whiteLevel >= 0 && blackLevel < 0) {
        playAgainstComputer(whiteLevel, Color::WHITE);
    } else if (blackLevel >= 0 && whiteLevel < 0) {
        playAgainstComputer(blackLevel, Color::BLACK);
    } else {
        playAgainstFriend();
    }
}

// =============================================================================================
//  Online play (the network classes are in Network.h)
// =============================================================================================

void GuiGame::startHosting() {
    connection = new Connection();
    hosting = true;
    hostAddressText = Connection::localAddress();
    if (connection->host(onlineNameBox.getText())) {
        screen = Screen::ONLINE_WAIT;
    } else {
        setupError = connection->getError();
        retireConnection();
    }
}

void GuiGame::startJoining() {
    joinAddressText = hostIpBox.getText();
    if (joinAddressText.empty()) {
        throw InvalidInputException("Please type the host's IP address (the host's screen shows it).");
    }
    connection = new Connection();
    hosting = false;
    connection->join(onlineNameBox.getText(), joinAddressText);  // gives up after 5 seconds
    screen = Screen::ONLINE_WAIT;
}

// Both computers are connected and know each other's name: start the game
void GuiGame::startOnlineGame(const std::string& myName, const std::string& otherName, Color myColor) {
    NetworkPlayer* remote = new NetworkPlayer(connection, opposite(myColor));
    if (myColor == Color::WHITE) {
        setSides(new LocalPlayer(), remote);
    } else {
        setSides(remote, new LocalPlayer());
    }
    network = remote;
    onlineColor = myColor;
    drawOfferSent = false;
    drawOfferReceived = false;
    rematchOfferSent = false;
    rematchOfferReceived = false;
    rematchPossible = false;
    onlineNote = "";
    remote->startGame();
    if (myColor == Color::WHITE) {
        startGame(myName, otherName);
    } else {
        startGame(otherName, myName);
    }
}

// Same two players, colours swapped
void GuiGame::startRematch() {
    std::string myName = playerOf(onlineColor).getName();
    std::string otherName = playerOf(opposite(onlineColor)).getName();
    startOnlineGame(myName, otherName, opposite(onlineColor));
    showMessage("Rematch! You play " + colorName(onlineColor) + " this time.", false);
}

// The end screen's Rematch button: answer their offer, or make our own
void GuiGame::offerOrAcceptRematch() {
    if (rematchOfferReceived) {
        network->answerRematch(true);
        startRematch();
        return;
    }
    network->offerRematch();
    rematchOfferSent = true;
    onlineNote = "Rematch offered - waiting for " + playerOf(opposite(onlineColor)).getName() + "...";
}

// Stop playing online: back to two local players, and close the connection
void GuiGame::leaveOnline() {
    if (network != nullptr) {
        playAgainstFriend();  // deletes the NetworkPlayer (it points to the connection)
    }
    retireConnection();
    drawOfferSent = false;
    drawOfferReceived = false;
}

void GuiGame::retireConnection() {
    if (connection == nullptr) {
        return;
    }
    connection->close();
    if (connection->isBusy()) {
        closingConnections.push_back(connection);  // still connecting: deleting it now would wait
    } else {
        delete connection;
    }
    connection = nullptr;
}

void GuiGame::deleteClosedConnections() {
    for (size_t i = 0; i < closingConnections.size(); i++) {
        if (!closingConnections[i]->isBusy()) {
            delete closingConnections[i];
            closingConnections.erase(closingConnections.begin() + i);
            return;  // one per frame is plenty
        }
    }
}

void GuiGame::returnToMenuWithError(const std::string& text) {
    leaveOnline();
    menuMessage = text;
    dialog = Dialog::NONE;
    screen = Screen::MENU;
}

// Called every frame
void GuiGame::updateOnline() {
    deleteClosedConnections();
    if (connection == nullptr) {
        return;
    }
    if (screen == Screen::ONLINE_WAIT) {
        updateOnlineWait();
        return;
    }
    if (network == nullptr) {
        return;
    }
    network->update();
    NetEvent event = network->pollEvent();
    while (event != NetEvent::NONE && network != nullptr) {
        handleNetEvent(event);
        event = (network != nullptr) ? network->pollEvent() : NetEvent::NONE;
    }

    // A draw offer is shown as soon as no other dialog is open
    if (drawOfferReceived && dialog == Dialog::NONE && screen == Screen::PLAYING) {
        drawOfferReceived = false;
        openDialog(Dialog::CONFIRM_DRAW);
    }
    if (rematchOfferReceived && !rematchOfferSent && dialog == Dialog::NONE && screen == Screen::GAME_OVER) {
        openDialog(Dialog::CONFIRM_REMATCH);
    }
}

// Waiting for the other computer (host) or for the host to answer (join)
void GuiGame::updateOnlineWait() {
    connection->update();
    if (connection->getState() == ConnectionState::FAILED) {
        setupError = connection->getError();
        retireConnection();
        screen = Screen::SETUP_ONLINE;
        return;
    }
    if (connection->getState() != ConnectionState::READY) {
        return;
    }
    std::string myName = onlineNameBox.getText();
    std::string otherName = connection->getOtherName();
    if (toLower(otherName) == toLower(myName)) {
        setupError = "Both players are called " + myName + ". One of you please choose another name.";
    } else if (isComputerName(otherName)) {
        setupError = "The other player used the computer's name \"" + otherName + "\".";
    } else {
        startOnlineGame(myName, otherName, hosting ? Color::WHITE : Color::BLACK);
        return;
    }
    retireConnection();
    screen = Screen::SETUP_ONLINE;
}

void GuiGame::handleNetEvent(NetEvent event) {
    std::string otherName = playerOf(opposite(onlineColor)).getName();
    bool playing = (screen == Screen::PLAYING && outcome == Outcome::ONGOING);

    if (event == NetEvent::INVALID_MOVE) {
        returnToMenuWithError("Connection closed: opponent sent an invalid move");
    } else if (event == NetEvent::DISCONNECTED) {
        if (playing) {
            returnToMenuWithError("Opponent disconnected");
        } else {
            onlineNote = otherName + " has left the game.";
            rematchPossible = false;
            rematchOfferReceived = false;
            if (dialog == Dialog::CONFIRM_REMATCH) {
                dialog = Dialog::NONE;
            }
        }
    } else if (event == NetEvent::RESIGNED && playing) {
        outcome = (onlineColor == Color::WHITE) ? Outcome::WHITE_WINS : Outcome::BLACK_WINS;
        resultTitle = otherName + " resigned";
        resultDetail = playerOf(onlineColor).getName() + " (" + colorName(onlineColor) + ") wins.";
        finishGame();
    } else if (event == NetEvent::DRAW_OFFERED && playing) {
        drawOfferReceived = true;  // the dialog opens in updateOnline()
    } else if (event == NetEvent::DRAW_ACCEPTED && playing && drawOfferSent) {
        outcome = Outcome::DRAW;
        resultTitle = "Draw agreed";
        resultDetail = otherName + " accepted your draw offer.";
        finishGame();
    } else if (event == NetEvent::DRAW_DECLINED && drawOfferSent) {
        drawOfferSent = false;
        showMessage(otherName + " declined the draw. Play on!", false);
    } else if (event == NetEvent::REMATCH_OFFERED && rematchPossible) {
        if (rematchOfferSent) {
            startRematch();  // we both asked at the same time
        } else {
            rematchOfferReceived = true;  // the question opens in updateOnline()
            onlineNote = otherName + " wants a rematch!";
        }
    } else if (event == NetEvent::REMATCH_ACCEPTED && rematchOfferSent) {
        startRematch();
    } else if (event == NetEvent::REMATCH_DECLINED && rematchOfferSent) {
        rematchOfferSent = false;
        onlineNote = otherName + " does not want a rematch.";
    }
}

// =============================================================================================
//  Input (events)
// =============================================================================================

void GuiGame::processEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            quitRequested = true;
            return;
        }
        if (event.type == sf::Event::Resized) {
            updateView(event.size.width, event.size.height);
        } else if (event.type == sf::Event::MouseMoved) {
            mouse = toCanvas(event.mouseMove.x, event.mouseMove.y);
        } else if (event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) {
            mouse = toCanvas(event.mouseButton.x, event.mouseButton.y);
        } else if (event.type == sf::Event::MouseLeft) {
            mouse = sf::Vector2f(-1000.0f, -1000.0f);  // nothing is hovered
        }
        handleEvent(event);
    }
}

void GuiGame::handleEvent(const sf::Event& event) {
    if (dialog == Dialog::PROMOTION) {
        handlePromotionEvent(event);
    } else if (dialog == Dialog::SAVE_FILE || dialog == Dialog::LOAD_FILE) {
        handleFileEvent(event);
    } else if (dialog != Dialog::NONE) {
        handleConfirmEvent(event);
    } else if (screen == Screen::MENU) {
        handleMenuEvent(event);
    } else if (screen == Screen::SETUP_FRIEND) {
        handleFriendSetupEvent(event);
    } else if (screen == Screen::SETUP_COMPUTER) {
        handleComputerSetupEvent(event);
    } else if (screen == Screen::SETUP_ONLINE) {
        handleOnlineSetupEvent(event);
    } else if (screen == Screen::ONLINE_WAIT) {
        handleOnlineWaitEvent(event);
    } else if (screen == Screen::PLAYING) {
        handleGameEvent(event);
    } else if (screen == Screen::GAME_OVER) {
        handleEndEvent(event);
    } else {
        handleLeaderboardEvent(event);
    }
}

void GuiGame::sendEvent(const std::vector<Widget*>& widgets, const sf::Event& event) {
    for (size_t i = 0; i < widgets.size(); i++) {
        widgets[i]->handleEvent(event, mouse);  // OOP: runtime polymorphism — Button or TextBox::handleEvent
    }
}

void GuiGame::handleMenuEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);
    if (isLeftClick(event)) {
        menuMessage = "";  // "Opponent disconnected" has been seen
    }
    if (friendButton.wasClicked()) {
        setupError = "";
        whiteNameBox.setFocused(true);
        blackNameBox.setFocused(false);
        screen = Screen::SETUP_FRIEND;
    } else if (computerButton.wasClicked()) {
        setupError = "";
        humanNameBox.setFocused(true);
        screen = Screen::SETUP_COMPUTER;
    } else if (onlineButton.wasClicked()) {
        setupError = "";
        onlineNameBox.setFocused(true);
        hostIpBox.setFocused(false);
        screen = Screen::SETUP_ONLINE;
    } else if (menuLoadButton.wasClicked()) {
        openDialog(Dialog::LOAD_FILE);
    } else if (menuLeaderboardButton.wasClicked()) {
        openLeaderboard(Screen::MENU);
    } else if (exitButton.wasClicked()) {
        quitRequested = true;
    }
}

void GuiGame::handleFriendSetupEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);

    // Tab jumps between the two name boxes
    if (isKey(event, sf::Keyboard::Tab)) {
        bool whiteHadFocus = whiteNameBox.isFocused();
        whiteNameBox.setFocused(!whiteHadFocus);
        blackNameBox.setFocused(whiteHadFocus);
    }

    if (friendStartButton.wasClicked() || isKey(event, sf::Keyboard::Enter)) {
        // OOP: exception handling — bad names are reported with InvalidInputException
        try {
            validateNames(whiteNameBox.getText(), blackNameBox.getText());
            setupError = "";
            playAgainstFriend();
            startGame(whiteNameBox.getText(), blackNameBox.getText());
        } catch (const InvalidInputException& e) {
            setupError = e.what();
        }
    } else if (friendBackButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        screen = Screen::MENU;
    }
}

void GuiGame::handleComputerSetupEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);
    humanNameBox.setFocused(true);  // the only text box here: typing always goes to it

    if (playWhiteButton.wasClicked()) {
        chosenColor = Color::WHITE;
    } else if (playBlackButton.wasClicked()) {
        chosenColor = Color::BLACK;
    }
    for (int i = 0; i < 3; i++) {
        if (levelButtons[i].wasClicked()) {
            chosenLevel = i;
        }
    }

    if (computerStartButton.wasClicked() || isKey(event, sf::Keyboard::Enter)) {
        // OOP: exception handling — a missing name or a computer's name is refused with InvalidInputException
        try {
            std::string name = humanNameBox.getText();
            validateName(name);
            setupError = "";
            playAgainstComputer(chosenLevel, opposite(chosenColor));
            std::string computerName = COMPUTER_NAMES[chosenLevel];
            if (chosenColor == Color::WHITE) {
                startGame(name, computerName);
            } else {
                startGame(computerName, name);
            }
        } catch (const InvalidInputException& e) {
            setupError = e.what();
        }
    } else if (computerBackButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        screen = Screen::MENU;
    }
}

void GuiGame::handleOnlineSetupEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);

    // Tab jumps between the two boxes
    if (isKey(event, sf::Keyboard::Tab)) {
        bool nameHadFocus = onlineNameBox.isFocused();
        onlineNameBox.setFocused(!nameHadFocus);
        hostIpBox.setFocused(nameHadFocus);
    }

    // Enter in the IP box joins; Enter in the name box hosts
    bool enter = isKey(event, sf::Keyboard::Enter);
    bool host = hostButton.wasClicked() || (enter && !hostIpBox.isFocused());
    bool join = joinButton.wasClicked() || (enter && hostIpBox.isFocused());
    if (host || join) {
        // OOP: exception handling — a missing name or IP is refused with InvalidInputException
        try {
            validateName(onlineNameBox.getText());
            setupError = "";
            if (host) {
                startHosting();
            } else {
                startJoining();
            }
        } catch (const InvalidInputException& e) {
            setupError = e.what();
        }
    } else if (onlineBackButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        screen = Screen::MENU;
    }
}

void GuiGame::handleOnlineWaitEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);
    if (cancelOnlineButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        retireConnection();
        setupError = "";
        screen = Screen::SETUP_ONLINE;
    }
}

void GuiGame::handleGameEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);

    if (undoButton.wasClicked()) {
        undoLastMove();
    } else if (saveButton.wasClicked()) {
        openDialog(Dialog::SAVE_FILE);
    } else if (loadButton.wasClicked()) {
        openDialog(Dialog::LOAD_FILE);
    } else if (newGameButton.wasClicked()) {
        openDialog(Dialog::CONFIRM_NEW_GAME);
    } else if (resignButton.wasClicked()) {
        openDialog(Dialog::CONFIRM_RESIGN);
    } else if (drawButton.wasClicked()) {
        if (computer != nullptr) {
            offerDrawToComputer();  // the computer answers straight away
        } else if (network != nullptr) {
            network->offerDraw();   // the answer arrives later (see handleNetEvent)
            drawOfferSent = true;
        } else {
            openDialog(Dialog::CONFIRM_DRAW);
        }
    }

    // The board
    if (isLeftClick(event) && boardIsClickable()) {
        Position square = boardView.squareAt(mouse);
        if (square.isValid()) {
            clickSquare(square);
        }
    }
    if (isKey(event, sf::Keyboard::Escape)) {
        selected = Position();
        targets.clear();
    }

    // Mouse wheel scrolls the move list
    if (event.type == sf::Event::MouseWheelScrolled) {
        int rows = (history.size() + 1) / 2;
        historyScroll += static_cast<int>(event.mouseWheelScroll.delta);
        historyScroll = std::max(0, std::min(historyScroll, std::max(0, rows - MOVE_ROWS)));
    }
}

void GuiGame::handleEndEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);
    if (playAgainButton.wasClicked()) {
        if (network != nullptr) {
            offerOrAcceptRematch();  // the button says "Rematch" online
        } else {
            startGame(white.getName(), black.getName());  // same players, same computer level
        }
    } else if (endLeaderboardButton.wasClicked()) {
        openLeaderboard(Screen::GAME_OVER);
    } else if (endMenuButton.wasClicked()) {
        leaveOnline();  // (does nothing when not online)
        screen = Screen::MENU;
    }
}

void GuiGame::handleLeaderboardEvent(const sf::Event& event) {
    sendEvent(screenWidgets(), event);
    if (backButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        screen = leaderboardReturn;
    }
}

sf::FloatRect GuiGame::promotionTile(int index) const {
    sf::FloatRect card = centeredCard(DIALOG_W, 250);
    float size = 90.0f;
    float gap = (card.width - 4 * size) / 5.0f;
    return sf::FloatRect(card.left + gap + index * (size + gap), card.top + 70, size, size);
}

void GuiGame::handlePromotionEvent(const sf::Event& event) {
    sendEvent(dialogWidgets(), event);

    const char choices[4] = {'Q', 'R', 'B', 'N'};
    for (int i = 0; i < 4; i++) {
        if (isLeftClick(event) && promotionTile(i).contains(mouse)) {
            dialog = Dialog::NONE;
            playMove(promotionFrom, promotionTo, choices[i]);
            return;
        }
    }
    if (promotionCancelButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        dialog = Dialog::NONE;
    }
}

void GuiGame::handleConfirmEvent(const sf::Event& event) {
    sendEvent(dialogWidgets(), event);

    bool yes = yesButton.wasClicked();
    bool no = noButton.wasClicked() || isKey(event, sf::Keyboard::Escape);
    if (!yes && !no) {
        return;
    }

    Dialog answered = dialog;
    dialog = Dialog::NONE;
    // Online it is always OUR side that resigns; at one computer it is the side to move
    Color resigner = (network != nullptr) ? onlineColor : turn;
    if (answered == Dialog::CONFIRM_RESIGN && yes) {
        if (network != nullptr) {
            network->sendResign();
        }
        outcome = (resigner == Color::WHITE) ? Outcome::BLACK_WINS : Outcome::WHITE_WINS;
        resultTitle = playerOf(resigner).getName() + " resigned";
        resultDetail = playerOf(opposite(resigner)).getName() + " (" + colorName(opposite(resigner)) + ") wins.";
        finishGame();
    } else if (answered == Dialog::CONFIRM_DRAW) {
        if (network != nullptr) {
            network->answerDraw(yes);
        }
        if (yes) {
            outcome = Outcome::DRAW;
            resultTitle = "Draw agreed";
            resultDetail = "Both players agreed to a draw.";
            finishGame();
        } else if (network != nullptr) {
            showMessage("You declined the draw. Play on!", false);
        } else {
            showMessage(playerOf(opposite(turn)).getName() + " declined the draw. Play on!", false);
        }
    } else if (answered == Dialog::CONFIRM_REMATCH) {
        rematchOfferReceived = false;
        if (network != nullptr && rematchPossible) {
            network->answerRematch(yes);
            if (yes) {
                startRematch();
            } else {
                onlineNote = "You said no to a rematch.";
            }
        }
    } else if (answered == Dialog::CONFIRM_NEW_GAME && yes) {
        leaveOnline();  // (does nothing when not online)
        screen = Screen::MENU;  // the names stay filled in
    }
}

void GuiGame::handleFileEvent(const sf::Event& event) {
    bool loading = (dialog == Dialog::LOAD_FILE);
    sendEvent(dialogWidgets(), event);
    fileNameBox.setFocused(true);  // typing always goes to the file name

    for (size_t i = 0; i < demoButtons.size() && loading; i++) {
        if (demoButtons[i].wasClicked()) {
            fileNameBox.setText(demoFiles[i]);
        }
    }

    if (fileCancelButton.wasClicked() || isKey(event, sf::Keyboard::Escape)) {
        dialog = Dialog::NONE;
        return;
    }
    if (!fileOkButton.wasClicked() && !isKey(event, sf::Keyboard::Enter)) {
        return;
    }

    std::string fileName = fileNameBox.getText().empty() ? "savegame.txt" : fileNameBox.getText();
    // OOP: exception handling — any file problem arrives as a FileException and is shown in the dialog
    try {
        if (loading) {
            loadGame(fileName);  // switches to the game (or end) screen on success
        } else {
            saveGame(fileName);
            showMessage("Game saved to " + fileName + ".", false);
        }
        dialog = Dialog::NONE;
    } catch (const FileException& e) {
        dialogError = e.what();
    }
}

// =============================================================================================
//  Once per frame
// =============================================================================================

void GuiGame::update() {
    updateOnline();
    updateTurn();
    updateButtons();
    updateHover();
    if (screen == Screen::PLAYING || screen == Screen::GAME_OVER) {
        boardView.setHighlights(makeHighlights());
    }
}

// Which buttons can be pressed right now
void GuiGame::updateButtons() {
    // While the computer thinks, the player waits: no undo, save, load, ... until its move is made.
    // Online: no undo, save or load at all; Resign and New Game also work on the opponent's turn.
    bool online = (network != nullptr);
    bool myTurn = isMouseTurn();
    undoButton.setEnabled(myTurn && canUndo());
    saveButton.setEnabled(myTurn && !online);
    loadButton.setEnabled(myTurn && !online);
    newGameButton.setEnabled(myTurn || online);
    resignButton.setEnabled(myTurn || online);
    drawButton.setEnabled(myTurn && !drawOfferSent);

    playAgainButton.setLabel(online ? "Rematch" : "Play Again");
    playAgainButton.setEnabled(!online || (rematchPossible && !rematchOfferSent));

    playWhiteButton.setSelected(chosenColor == Color::WHITE);
    playBlackButton.setSelected(chosenColor == Color::BLACK);
    for (int i = 0; i < 3; i++) {
        levelButtons[i].setSelected(chosenLevel == i);
    }
}

// Hover effects, and the hand cursor over anything clickable
void GuiGame::updateHover() {
    bool pointer = false;
    sf::Vector2f nowhere(-1000.0f, -1000.0f);

    // Behind an open dialog nothing reacts to the mouse
    std::vector<Widget*> widgets = screenWidgets();
    for (size_t i = 0; i < widgets.size(); i++) {
        widgets[i]->updateHover(dialog == Dialog::NONE ? mouse : nowhere);
        pointer = pointer || widgets[i]->isHovered();
    }
    widgets = dialogWidgets();
    for (size_t i = 0; i < widgets.size(); i++) {
        widgets[i]->updateHover(mouse);
        pointer = pointer || widgets[i]->isHovered();
    }

    if (boardIsClickable()) {
        Position hover = boardView.squareAt(mouse);
        if (hover.isValid()) {
            Piece* piece = board.getPiece(hover);
            bool ownPiece = piece != nullptr && piece->getColor() == turn;
            bool isTarget = std::find(targets.begin(), targets.end(), hover) != targets.end();
            pointer = pointer || ownPiece || isTarget;
        }
    }
    if (dialog == Dialog::PROMOTION) {
        for (int i = 0; i < 4; i++) {
            pointer = pointer || promotionTile(i).contains(mouse);
        }
    }

    if (pointer != handCursorShown) {
        window.setMouseCursor(pointer ? handCursor : arrowCursor);
        handCursorShown = pointer;
    }
}

std::vector<Widget*> GuiGame::screenWidgets() {
    if (screen == Screen::MENU) {
        return {&friendButton, &computerButton, &onlineButton, &menuLoadButton, &menuLeaderboardButton, &exitButton};
    }
    if (screen == Screen::SETUP_ONLINE) {
        return {&onlineNameBox, &hostIpBox, &hostButton, &joinButton, &onlineBackButton};
    }
    if (screen == Screen::ONLINE_WAIT) {
        return {&cancelOnlineButton};
    }
    if (screen == Screen::SETUP_FRIEND) {
        return {&whiteNameBox, &blackNameBox, &friendStartButton, &friendBackButton};
    }
    if (screen == Screen::SETUP_COMPUTER) {
        return {&humanNameBox, &playWhiteButton, &playBlackButton, &levelButtons[0], &levelButtons[1],
                &levelButtons[2], &computerStartButton, &computerBackButton};
    }
    if (screen == Screen::PLAYING) {
        return {&undoButton, &saveButton, &loadButton, &newGameButton, &resignButton, &drawButton};
    }
    if (screen == Screen::GAME_OVER) {
        return {&playAgainButton, &endLeaderboardButton, &endMenuButton};
    }
    return {&backButton};
}

std::vector<Widget*> GuiGame::dialogWidgets() {
    if (dialog == Dialog::NONE) {
        return {};
    }
    if (dialog == Dialog::PROMOTION) {
        return {&promotionCancelButton};
    }
    if (dialog == Dialog::SAVE_FILE) {
        return {&fileNameBox, &fileOkButton, &fileCancelButton};
    }
    if (dialog == Dialog::LOAD_FILE) {
        std::vector<Widget*> widgets = {&fileNameBox, &fileOkButton, &fileCancelButton};
        for (size_t i = 0; i < demoButtons.size(); i++) {
            widgets.push_back(&demoButtons[i]);
        }
        return widgets;
    }
    return {&yesButton, &noButton};
}

bool GuiGame::boardIsClickable() const {
    return screen == Screen::PLAYING && dialog == Dialog::NONE && outcome == Outcome::ONGOING && isMouseTurn() &&
           !drawOfferSent;
}

BoardHighlights GuiGame::makeHighlights() const {
    BoardHighlights highlights;
    highlights.selected = selected;
    highlights.targets = targets;
    if (!history.empty()) {
        highlights.lastFrom = history.top().getFrom();
        highlights.lastTo = history.top().getTo();
    }
    if (board.isInCheck(turn)) {
        highlights.kingInCheck = board.findKing(turn);
    }
    if (boardIsClickable()) {
        highlights.hover = boardView.squareAt(mouse);
    }
    return highlights;
}

// =============================================================================================
//  Drawing
// =============================================================================================

void GuiGame::draw(sf::RenderTarget& target) const {
    Ui::rect(target, sf::FloatRect(0, 0, Ui::WIDTH, Ui::HEIGHT), Ui::BACKGROUND);
    if (screen == Screen::MENU) {
        drawMenuScreen(target);
    } else if (screen == Screen::SETUP_FRIEND) {
        drawFriendSetupScreen(target);
    } else if (screen == Screen::SETUP_COMPUTER) {
        drawComputerSetupScreen(target);
    } else if (screen == Screen::SETUP_ONLINE) {
        drawOnlineSetupScreen(target);
    } else if (screen == Screen::ONLINE_WAIT) {
        drawOnlineWaitScreen(target);
    } else if (screen == Screen::PLAYING) {
        drawGameScreen(target);
    } else if (screen == Screen::GAME_OVER) {
        drawEndScreen(target);
    } else {
        drawLeaderboardScreen(target);
    }
    if (dialog != Dialog::NONE) {
        drawDialog(target);
    }
}

void GuiGame::drawTitle(sf::RenderTarget& target, const std::string& title) const {
    Ui::textCentered(target, title, sf::FloatRect(0, 40, Ui::WIDTH, 70), 46, Ui::TEXT, true);
}

void GuiGame::drawMenuScreen(sf::RenderTarget& target) const {
    Ui::textCentered(target, "ROYAL CHESS", sf::FloatRect(0, 46, Ui::WIDTH, 80), 76, Ui::TEXT, true);

    // A row of pieces as decoration
    const char row[8] = {'R', 'N', 'B', 'Q', 'k', 'b', 'n', 'r'};
    for (int i = 0; i < 8; i++) {
        PieceArt::draw(target, row[i], sf::Vector2f(Ui::WIDTH / 2.0f + (i - 3.5f) * 62.0f, 172), 60);
    }

    Ui::panel(target, sf::FloatRect(330, 226, 340, 372), Ui::PANEL);
    // OOP: runtime polymorphism — window.draw(button) calls Button::draw (sf::Drawable::draw is virtual)
    target.draw(friendButton);
    target.draw(computerButton);
    target.draw(onlineButton);
    target.draw(menuLoadButton);
    target.draw(menuLeaderboardButton);
    target.draw(exitButton);

    if (!menuMessage.empty()) {
        Ui::textCentered(target, menuMessage, sf::FloatRect(0, 610, Ui::WIDTH, 24), 18, Ui::ERROR_TEXT, true);
    }
    if (gamesFinished > 0) {
        Ui::textCentered(target, "Games finished this session: " + std::to_string(gamesFinished),
                         sf::FloatRect(0, 644, Ui::WIDTH, 22), 15, Ui::TEXT_DIM);
    }
}

void GuiGame::drawFriendSetupScreen(sf::RenderTarget& target) const {
    drawTitle(target, "Play with Friend");
    sf::FloatRect card(300, 150, 400, 370);
    Ui::panel(target, card, Ui::PANEL);
    Ui::text(target, "White player", 330, 180, 18, Ui::TEXT_DIM, true);
    Ui::text(target, "Black player", 330, 272, 18, Ui::TEXT_DIM, true);
    if (!setupError.empty()) {
        Ui::textCentered(target, setupError, sf::FloatRect(card.left, 350, card.width, 30), 15, Ui::ERROR_TEXT);
    }
    target.draw(whiteNameBox);
    target.draw(blackNameBox);
    target.draw(friendStartButton);
    target.draw(friendBackButton);

    Ui::textCentered(target, "Names are one word (no spaces) - Tab switches box - Enter starts - Esc goes back",
                     sf::FloatRect(0, 560, Ui::WIDTH, 22), 15, Ui::TEXT_DIM);
}

void GuiGame::drawComputerSetupScreen(sf::RenderTarget& target) const {
    drawTitle(target, "Play with Computer");
    sf::FloatRect card(270, 130, 460, 470);
    Ui::panel(target, card, Ui::PANEL);
    Ui::text(target, "Your name", 300, 156, 18, Ui::TEXT_DIM, true);
    Ui::text(target, "You play", 300, 246, 18, Ui::TEXT_DIM, true);
    Ui::text(target, "Computer level", 300, 334, 18, Ui::TEXT_DIM, true);
    Ui::textCentered(target, LEVEL_TEXT[chosenLevel], sf::FloatRect(card.left, 410, card.width, 26), 15, Ui::TEXT);
    if (!setupError.empty()) {
        float size = 15;
        while (size > 11 && Ui::textWidth(setupError, size) > card.width - 30) {
            size -= 1;  // shrink long messages so they fit
        }
        Ui::textCentered(target, setupError, sf::FloatRect(card.left, 440, card.width, 30), size, Ui::ERROR_TEXT);
    }
    target.draw(humanNameBox);
    target.draw(playWhiteButton);
    target.draw(playBlackButton);
    for (size_t i = 0; i < levelButtons.size(); i++) {
        target.draw(levelButtons[i]);
    }
    target.draw(computerStartButton);
    target.draw(computerBackButton);

    Ui::textCentered(target, "Your name is one word (no spaces) - Enter starts - Esc goes back",
                     sf::FloatRect(0, 622, Ui::WIDTH, 22), 15, Ui::TEXT_DIM);
}

void GuiGame::drawError(sf::RenderTarget& target, const std::string& text, sf::FloatRect box) const {
    float size = 15;
    while (size > 11 && Ui::textWidth(text, size) > box.width - 30) {
        size -= 1;  // shrink long messages so they fit
    }
    Ui::textCentered(target, text, box, size, Ui::ERROR_TEXT);
}

void GuiGame::drawOnlineSetupScreen(sf::RenderTarget& target) const {
    drawTitle(target, "Play Online");
    sf::FloatRect card(270, 130, 460, 470);
    Ui::panel(target, card, Ui::PANEL);
    Ui::text(target, "Your name", 300, 156, 18, Ui::TEXT_DIM, true);
    Ui::text(target, "Host: wait for the other player", 300, 246, 18, Ui::TEXT_DIM, true);
    Ui::text(target, "Join: connect to a waiting host", 300, 358, 18, Ui::TEXT_DIM, true);
    if (!setupError.empty()) {
        drawError(target, setupError, sf::FloatRect(card.left, 496, card.width, 30));
    }
    target.draw(onlineNameBox);
    target.draw(hostButton);
    target.draw(hostIpBox);
    target.draw(joinButton);
    target.draw(onlineBackButton);

    Ui::textCentered(target, "Both computers must be on the same network (see README) - Tab switches box - Esc goes back",
                     sf::FloatRect(0, 622, Ui::WIDTH, 22), 15, Ui::TEXT_DIM);
}

void GuiGame::drawOnlineWaitScreen(sf::RenderTarget& target) const {
    drawTitle(target, "Play Online");
    sf::FloatRect card(250, 170, 500, 340);
    Ui::panel(target, card, Ui::PANEL);
    int dots = (turnClock.getElapsedTime().asMilliseconds() / 400) % 4;  // . .. ... (animated)
    std::string heading = hosting ? "Waiting for opponent" : "Connecting to " + joinAddressText;
    float headingWidth = Ui::textWidth(heading + "...", 24, true);
    Ui::text(target, heading + std::string(dots, '.'), card.left + (card.width - headingWidth) / 2.0f, card.top + 28,
             24, Ui::ACCENT, true);

    if (hosting) {
        Ui::textCentered(target, "The other player clicks Join Game and types:",
                         sf::FloatRect(card.left, card.top + 84, card.width, 24), 17, Ui::TEXT_DIM);
        Ui::textCentered(target, hostAddressText, sf::FloatRect(card.left, card.top + 116, card.width, 50), 40,
                         Ui::TEXT, true);
        Ui::textCentered(target, "(port " + std::to_string(Protocol::PORT) + ")  -  you play White",
                         sf::FloatRect(card.left, card.top + 172, card.width, 24), 16, Ui::TEXT_DIM);
        Ui::textCentered(target, "If Windows Firewall asks, allow access on Private networks.",
                         sf::FloatRect(card.left, card.top + 212, card.width, 24), 15, Ui::TEXT_DIM);
    } else {
        Ui::textCentered(target, "Waiting for the host to answer (up to 5 seconds).",
                         sf::FloatRect(card.left, card.top + 100, card.width, 24), 17, Ui::TEXT_DIM);
        Ui::textCentered(target, "You will play Black.", sf::FloatRect(card.left, card.top + 136, card.width, 24),
                         17, Ui::TEXT_DIM);
    }
    target.draw(cancelOnlineButton);
}

void GuiGame::drawGameScreen(sf::RenderTarget& target) const {
    // OOP: runtime polymorphism — window.draw(boardView) calls BoardView::draw
    target.draw(boardView);

    // Side panel: Black on top, White below (like the board)
    drawPlayerCard(target, Color::BLACK, 20);
    drawPlayerCard(target, Color::WHITE, 112);
    drawStatus(target, sf::FloatRect(PANEL_X, 206, PANEL_W, 46));
    drawMoveList(target, sf::FloatRect(PANEL_X, 262, PANEL_W, 274));
    target.draw(undoButton);
    target.draw(saveButton);
    target.draw(loadButton);
    target.draw(newGameButton);
    target.draw(resignButton);
    target.draw(drawButton);
}

void GuiGame::drawPlayerCard(sf::RenderTarget& target, Color side, float y) const {
    const Player& player = playerOf(side);
    bool toMove = (side == turn) && screen == Screen::PLAYING;
    sf::FloatRect box(PANEL_X, y, PANEL_W, 84);
    Ui::panel(target, box, toMove ? Ui::PANEL_LIGHT : Ui::PANEL);
    if (toMove) {
        Ui::roundedRect(target, sf::FloatRect(PANEL_X, y + 8, 5, 68), 1.0f, Ui::ACCENT);
    }

    PieceArt::draw(target, side == Color::WHITE ? 'K' : 'k', sf::Vector2f(PANEL_X + 34, y + 34), 46);
    Ui::text(target, player.getName(), PANEL_X + 66, y + 9, 22, Ui::TEXT, true);
    std::string label = colorName(side);
    // OOP: runtime polymorphism — describe() says "computer", "online" or nothing
    std::string kind = sideOf(side)->describe();
    if (network != nullptr && side == onlineColor) {
        kind = "you";
    }
    if (!kind.empty()) {
        label += "  -  " + kind;
    }
    if (toMove) {
        label += "  -  to move";
    }
    Ui::text(target, label, PANEL_X + 66, y + 37, 15, toMove ? Ui::ACCENT : Ui::TEXT_DIM);

    // Captured pieces, drawn small
    const std::vector<Piece*>& captured = player.getCaptured();
    for (size_t i = 0; i < captured.size(); i++) {
        // OOP: runtime polymorphism — each captured Piece* tells us its own symbol
        PieceArt::draw(target, captured[i]->getSymbol(), sf::Vector2f(PANEL_X + 76 + i * 15.0f, y + 66), 22);
    }
    int lead = player.getMaterial() - playerOf(opposite(side)).getMaterial();
    if (lead > 0) {
        Ui::text(target, "+" + std::to_string(lead), PANEL_X + PANEL_W - 40, y + 56, 18, Ui::OK_TEXT, true);
    }
}

void GuiGame::drawStatus(sf::RenderTarget& target, sf::FloatRect box) const {
    bool inCheck = board.isInCheck(turn);
    Ui::panel(target, box, inCheck ? Ui::CHECK_PANEL : Ui::PANEL);

    // Waiting for the computer or for the other computer: an animated "..." after the text
    bool waiting = screen == Screen::PLAYING && outcome == Outcome::ONGOING && (!isMouseTurn() || drawOfferSent);
    std::string waitText;
    if (drawOfferSent) {
        waitText = "Draw offered - waiting for " + playerOf(opposite(onlineColor)).getName();
    } else if (computer != nullptr) {
        waitText = "Computer is thinking";
    } else {
        waitText = "Opponent's turn - waiting for " + playerOf(turn).getName();
    }
    std::string checkText = (inCheck && !drawOfferSent) ? "CHECK!  " : "";

    std::string text;
    sf::Color color = Ui::TEXT;
    if (waiting) {
        int dots = (turnClock.getElapsedTime().asMilliseconds() / 300) % 4;  // . .. ... (animated)
        text = checkText + waitText + std::string(dots, '.');
        color = inCheck ? Ui::TEXT : Ui::ACCENT;
    } else if (inCheck) {
        text = "CHECK!  " + playerOf(turn).getName() + " must save the King";
    } else if (!message.empty()) {
        text = message;
        color = messageIsError ? Ui::ERROR_TEXT : Ui::OK_TEXT;
    } else {
        text = playerOf(turn).getName() + " (" + colorName(turn) + ") to move";
        color = Ui::TEXT_DIM;
    }
    float size = 17;
    std::string widest = waiting ? checkText + waitText + "..." : text;
    while (size > 11 && Ui::textWidth(widest, size, inCheck) > box.width - 20) {
        size -= 1;  // shrink long messages so they fit
    }
    if (waiting) {
        // Left-aligned, so the text does not jump around while the dots change
        float width = Ui::textWidth(checkText + waitText + "...", size, inCheck);
        Ui::text(target, text, box.left + (box.width - width) / 2.0f, box.top + (box.height - size) / 2.0f, size,
                 color, inCheck);
    } else {
        Ui::textCentered(target, text, box, size, color, inCheck);
    }
}

void GuiGame::drawMoveList(sf::RenderTarget& target, sf::FloatRect box) const {
    Ui::panel(target, box, Ui::PANEL);
    Ui::text(target, "Moves", box.left + 14, box.top + 10, 18, Ui::TEXT, true);

    const std::vector<Move>& moves = history.getAll();
    int rows = static_cast<int>(moves.size() + 1) / 2;
    if (rows == 0) {
        Ui::text(target, "No moves yet. White starts.", box.left + 14, box.top + 44, 16, Ui::TEXT_DIM);
        return;
    }

    int firstRow = std::max(0, rows - MOVE_ROWS - historyScroll);
    int lastRow = std::min(rows, firstRow + MOVE_ROWS);
    for (int r = firstRow; r < lastRow; r++) {
        float y = box.top + 42 + (r - firstRow) * 25.0f;
        if (r % 2 == 1) {
            Ui::rect(target, sf::FloatRect(box.left + 6, y - 3, box.width - 12, 25), Ui::PANEL_LIGHT);
        }
        Ui::text(target, std::to_string(r + 1) + ".", box.left + 14, y, 16, Ui::TEXT_DIM);
        Ui::text(target, moves[2 * r].toString(), box.left + 64, y, 16, Ui::TEXT);
        if (2 * r + 1 < static_cast<int>(moves.size())) {
            Ui::text(target, moves[2 * r + 1].toString(), box.left + 184, y, 16, Ui::TEXT);
        }
    }
    if (rows > MOVE_ROWS) {
        Ui::text(target, "scroll", box.left + box.width - 56, box.top + 12, 14, Ui::TEXT_DIM);
    }
}

void GuiGame::drawEndScreen(sf::RenderTarget& target) const {
    drawGameScreen(target);  // the final position stays visible behind the result
    Ui::rect(target, sf::FloatRect(0, 0, Ui::WIDTH, Ui::HEIGHT), Ui::SHADE);

    sf::FloatRect card = centeredCard(540, 250);
    Ui::panel(target, card, Ui::PANEL);
    sf::Color titleColor = (outcome == Outcome::DRAW) ? Ui::TEXT : Ui::ACCENT;
    Ui::textCentered(target, resultTitle, sf::FloatRect(card.left, card.top + 22, card.width, 50), 38, titleColor, true);
    Ui::textCentered(target, resultDetail, sf::FloatRect(card.left, card.top + 82, card.width, 26), 19, Ui::TEXT);
    bool noteIsError = leaderboardNote.find("NOT") != std::string::npos;
    Ui::textCentered(target, leaderboardNote, sf::FloatRect(card.left, card.top + 116, card.width, 24), 15,
                     noteIsError ? Ui::ERROR_TEXT : Ui::TEXT_DIM);
    if (network != nullptr && !onlineNote.empty()) {
        Ui::textCentered(target, onlineNote, sf::FloatRect(card.left, card.top + 144, card.width, 24), 16, Ui::ACCENT,
                         true);
    }
    target.draw(playAgainButton);
    target.draw(endLeaderboardButton);
    target.draw(endMenuButton);
}

void GuiGame::drawLeaderboardScreen(sf::RenderTarget& target) const {
    Ui::textCentered(target, "Leaderboard", sf::FloatRect(0, 30, Ui::WIDTH, 60), 46, Ui::TEXT, true);
    sf::FloatRect card(180, 106, 640, 464);
    Ui::panel(target, card, Ui::PANEL);

    if (!rankingError.empty()) {
        Ui::textCentered(target, rankingError, sf::FloatRect(card.left, card.top + 40, card.width, 30), 16,
                         Ui::ERROR_TEXT);
    } else if (ranking.empty()) {
        Ui::textCentered(target, "No finished games yet. Play one!",
                         sf::FloatRect(card.left, card.top + 40, card.width, 30), 20, Ui::TEXT_DIM);
    } else {
        const float columns[6] = {card.left + 30, card.left + 90, card.left + 300, card.left + 385, card.left + 475,
                                  card.left + 555};
        const char* headings[6] = {"#", "Player", "Wins", "Losses", "Draws", "Games"};
        for (int c = 0; c < 6; c++) {
            Ui::text(target, headings[c], columns[c], card.top + 20, 17, Ui::ACCENT, true);
        }
        size_t shown = std::min(ranking.size(), static_cast<size_t>(14));
        for (size_t i = 0; i < shown; i++) {
            const Player& p = ranking[i];
            float y = card.top + 56 + i * 28.0f;
            if (i % 2 == 0) {
                Ui::rect(target, sf::FloatRect(card.left + 12, y - 4, card.width - 24, 28), Ui::PANEL_LIGHT);
            }
            Ui::text(target, std::to_string(i + 1), columns[0], y, 17, Ui::TEXT_DIM);
            Ui::text(target, p.getName(), columns[1], y, 17, Ui::TEXT, i == 0);
            Ui::text(target, std::to_string(p.getWins()), columns[2], y, 17, Ui::TEXT);
            Ui::text(target, std::to_string(p.getLosses()), columns[3], y, 17, Ui::TEXT);
            Ui::text(target, std::to_string(p.getDraws()), columns[4], y, 17, Ui::TEXT);
            Ui::text(target, std::to_string(p.getGamesPlayed()), columns[5], y, 17, Ui::TEXT);
        }
    }
    target.draw(backButton);
}

void GuiGame::drawDialog(sf::RenderTarget& target) const {
    Ui::rect(target, sf::FloatRect(0, 0, Ui::WIDTH, Ui::HEIGHT), Ui::SHADE);
    if (dialog == Dialog::PROMOTION) {
        drawPromotionDialog(target);
    } else if (dialog == Dialog::SAVE_FILE || dialog == Dialog::LOAD_FILE) {
        drawFileDialog(target);
    } else {
        drawConfirmDialog(target);
    }
}

void GuiGame::drawDialogCard(sf::RenderTarget& target, sf::FloatRect card, const std::string& title) const {
    Ui::panel(target, card, Ui::PANEL);
    Ui::textCentered(target, title, sf::FloatRect(card.left, card.top + 16, card.width, 34), 26, Ui::TEXT, true);
}

void GuiGame::drawPromotionDialog(sf::RenderTarget& target) const {
    sf::FloatRect card = centeredCard(DIALOG_W, 250);
    drawDialogCard(target, card, "Promote your pawn to:");
    const char choices[4] = {'Q', 'R', 'B', 'N'};
    for (int i = 0; i < 4; i++) {
        sf::FloatRect tile = promotionTile(i);
        bool hover = tile.contains(mouse);
        Ui::roundedRect(target, tile, 0.15f, hover ? Ui::LIGHT_SQUARE : Ui::DARK_SQUARE);
        char symbol = (turn == Color::WHITE) ? choices[i] : static_cast<char>(std::tolower(choices[i]));
        PieceArt::draw(target, symbol, sf::Vector2f(tile.left + tile.width / 2, tile.top + tile.height / 2), 80);
    }
    target.draw(promotionCancelButton);
}

void GuiGame::drawConfirmDialog(sf::RenderTarget& target) const {
    sf::FloatRect card = centeredCard(DIALOG_W, 210);
    std::string title;
    std::string question;
    if (dialog == Dialog::CONFIRM_RESIGN) {
        title = "Resign?";
        Color resigner = (network != nullptr) ? onlineColor : turn;
        question = playerOf(resigner).getName() + ", do you really want to give up?";
    } else if (dialog == Dialog::CONFIRM_DRAW && network != nullptr) {
        title = "Draw offered";
        question = playerOf(opposite(onlineColor)).getName() + " offers a draw. Do you accept?";
    } else if (dialog == Dialog::CONFIRM_DRAW) {
        title = "Draw offered";
        question = playerOf(opposite(turn)).getName() + ", " + playerOf(turn).getName() +
                   " offers a draw. Do you accept?";
    } else if (dialog == Dialog::CONFIRM_REMATCH) {
        title = "Rematch?";
        question = playerOf(opposite(onlineColor)).getName() + " wants a rematch (colours swap). Play again?";
    } else if (network != nullptr) {
        title = "Leave this game?";
        question = "This ends the online game for both of you.";
    } else {
        title = "Leave this game?";
        question = "Moves you have not saved will be lost.";
    }
    drawDialogCard(target, card, title);
    float size = 18;
    while (size > 12 && Ui::textWidth(question, size) > card.width - 40) {
        size -= 1;
    }
    Ui::textCentered(target, question, sf::FloatRect(card.left, card.top + 72, card.width, 40), size, Ui::TEXT_DIM);
    target.draw(yesButton);
    target.draw(noButton);
}

void GuiGame::drawFileDialog(sf::RenderTarget& target) const {
    bool loading = (dialog == Dialog::LOAD_FILE);
    sf::FloatRect card = centeredCard(DIALOG_W, loading ? 330.0f : 230.0f);
    drawDialogCard(target, card, loading ? "Load a game" : "Save the game");

    target.draw(fileNameBox);
    target.draw(fileOkButton);
    target.draw(fileCancelButton);
    if (loading) {
        Ui::text(target, "Demo games:", card.left + 30, card.top + 126, 15, Ui::TEXT_DIM, true);
        for (size_t i = 0; i < demoButtons.size(); i++) {
            target.draw(demoButtons[i]);
        }
    }

    if (!dialogError.empty()) {
        float size = 15;
        while (size > 10 && Ui::textWidth(dialogError, size) > card.width - 30) {
            size -= 1;
        }
        float errorY = card.top + card.height - 96;
        Ui::textCentered(target, dialogError, sf::FloatRect(card.left, errorY, card.width, 24), size, Ui::ERROR_TEXT);
    }
}
