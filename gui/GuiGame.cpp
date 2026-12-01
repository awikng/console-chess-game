#include "GuiGame.h"
#include "IconData.h"
#include "PieceArt.h"
#include "Ui.h"

#include "../FileException.h"
#include "../InvalidInputException.h"
#include "../InvalidMoveException.h"
#include "../Piece.h"

#include <algorithm>
#include <cctype>
#include <sstream>

// OOP: static member definition
int GuiGame::gamesFinished = 0;

// ----- layout of the 1000 x 680 canvas -----
static const float PANEL_X = 648.0f;      // side panel
static const float PANEL_W = 332.0f;
static const float DIALOG_W = 460.0f;
static const int MOVE_ROWS = 9;           // rows visible in the move list

static rl::Rectangle centeredCard(float width, float height) {
    return rl::Rectangle{(Ui::WIDTH - width) / 2.0f, (Ui::HEIGHT - height) / 2.0f, width, height};
}

static rl::Rectangle panelButton(int index) {  // 3 x 2 grid at the bottom of the side panel
    float width = (PANEL_W - 20.0f) / 3.0f;
    float x = PANEL_X + (index % 3) * (width + 10.0f);
    float y = 548.0f + (index / 3) * 56.0f;
    return rl::Rectangle{x, y, width, 46.0f};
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

GuiGame::GuiGame()
    : white("White", Color::WHITE), black("Black", Color::BLACK),
      turn(Color::WHITE), outcome(Outcome::ONGOING),
      screen(Screen::START), dialog(Dialog::NONE), leaderboardReturn(Screen::START),
      messageIsError(false), historyScroll(0), quitRequested(false), pointerCursor(false),
      boardView(52.0f, 40.0f, 70.0f),
      whiteNameBox(rl::Rectangle{330, 318, 340, 44}, "one word, e.g. Owais", 12),
      blackNameBox(rl::Rectangle{330, 398, 340, 44}, "one word, e.g. Haris", 12),
      fileNameBox(rl::Rectangle{(Ui::WIDTH - DIALOG_W) / 2.0f + 30, 0, DIALOG_W - 60, 44}, "savegame.txt", 60),
      startButton(rl::Rectangle{330, 478, 340, 50}, "Start Game", ButtonStyle::PRIMARY),
      startLoadButton(rl::Rectangle{330, 540, 108, 42}, "Load Game"),
      startLeaderboardButton(rl::Rectangle{446, 540, 108, 42}, "Leaderboard"),
      quitButton(rl::Rectangle{562, 540, 108, 42}, "Quit"),
      undoButton(panelButton(0), "Undo"),
      saveButton(panelButton(1), "Save"),
      loadButton(panelButton(2), "Load"),
      newGameButton(panelButton(3), "New Game"),
      resignButton(panelButton(4), "Resign", ButtonStyle::DANGER),
      drawButton(panelButton(5), "Draw"),
      yesButton(rl::Rectangle{0, 0, 180, 46}, "Yes", ButtonStyle::PRIMARY),
      noButton(rl::Rectangle{0, 0, 180, 46}, "No"),
      fileOkButton(rl::Rectangle{0, 0, 180, 46}, "OK", ButtonStyle::PRIMARY),
      fileCancelButton(rl::Rectangle{0, 0, 180, 46}, "Cancel"),
      promotionCancelButton(rl::Rectangle{0, 0, 180, 42}, "Cancel"),
      playAgainButton(rl::Rectangle{0, 0, 150, 48}, "Play Again", ButtonStyle::PRIMARY),
      endLeaderboardButton(rl::Rectangle{0, 0, 150, 48}, "Leaderboard"),
      endMenuButton(rl::Rectangle{0, 0, 150, 48}, "Main Menu"),
      backButton(rl::Rectangle{(Ui::WIDTH - 200) / 2.0f, 590, 200, 48}, "Back") {
    // The demo saves shipped in demo/ (see README.md)
    const char* labels[5] = {"Scholar's mate", "Promotion", "Castling", "En passant", "Stalemate"};
    const char* files[5] = {"demo/scholars_mate.txt", "demo/promotion.txt", "demo/castling.txt",
                            "demo/en_passant.txt", "demo/stalemate.txt"};
    for (int i = 0; i < 5; i++) {
        demoButtons.push_back(Button(rl::Rectangle{0, 0, 128, 36}, labels[i]));
        demoFiles.push_back(files[i]);
    }
    whiteNameBox.setFocused(true);  // ready to type the first name straight away
}

// =============================================================================================
//  Main loop
// =============================================================================================

void GuiGame::run() {
    rl::SetConfigFlags(rl::FLAG_WINDOW_RESIZABLE | rl::FLAG_MSAA_4X_HINT | rl::FLAG_VSYNC_HINT);
    rl::InitWindow(static_cast<int>(Ui::WIDTH), static_cast<int>(Ui::HEIGHT), "Chess - OOP Lab Project");
    rl::SetWindowMinSize(500, 340);
    rl::SetExitKey(rl::KEY_NULL);  // Esc closes dialogs instead of the whole program
    rl::SetTargetFPS(60);
    setWindowIcon();
    Ui::loadFonts();

    while (!rl::WindowShouldClose() && !quitRequested) {
        // Everything is laid out on a 1000 x 680 canvas and scaled to fit the window,
        // so the game also looks right maximised on a projector.
        float scale = std::min(rl::GetScreenWidth() / Ui::WIDTH, rl::GetScreenHeight() / Ui::HEIGHT);
        float offsetX = (rl::GetScreenWidth() - Ui::WIDTH * scale) / 2.0f;
        float offsetY = (rl::GetScreenHeight() - Ui::HEIGHT * scale) / 2.0f;
        rl::SetMouseOffset(static_cast<int>(-offsetX), static_cast<int>(-offsetY));
        rl::SetMouseScale(1.0f / scale, 1.0f / scale);  // mouse positions are now canvas positions

        update();

        rl::BeginDrawing();
        rl::ClearBackground(rl::Color{12, 14, 18, 255});
        rl::rlPushMatrix();
        rl::rlTranslatef(offsetX, offsetY, 0.0f);
        rl::rlScalef(scale, scale, 1.0f);
        draw();
        rl::rlPopMatrix();
        rl::EndDrawing();
    }

    Ui::unloadFonts();
    rl::CloseWindow();
}

// The icon PNGs are compiled into the exe (gui/IconData.h), so no icon file has to sit next to it.
// Several sizes let Windows pick a sharp one for the title bar (small) and the taskbar (bigger).
void GuiGame::setWindowIcon() const {
    rl::Image icons[4] = {
        rl::LoadImageFromMemory(".png", ICON_16_PNG, static_cast<int>(sizeof(ICON_16_PNG))),
        rl::LoadImageFromMemory(".png", ICON_32_PNG, static_cast<int>(sizeof(ICON_32_PNG))),
        rl::LoadImageFromMemory(".png", ICON_48_PNG, static_cast<int>(sizeof(ICON_48_PNG))),
        rl::LoadImageFromMemory(".png", ICON_64_PNG, static_cast<int>(sizeof(ICON_64_PNG))),
    };
    rl::SetWindowIcons(icons, 4);  // raylib copies the pixels, so the images can be freed right away
    for (int i = 0; i < 4; i++) {
        rl::UnloadImage(icons[i]);
    }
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

void GuiGame::validateNames(const std::string& whiteName, const std::string& blackName) const {
    if (whiteName.empty() || blackName.empty()) {
        throw InvalidInputException("Please type a name for both players.");
    }
    if (whiteName == blackName) {
        throw InvalidInputException("The two players need different names.");
    }
}

void GuiGame::startGame(const std::string& whiteName, const std::string& blackName) {
    board.reset();
    history.clear();
    white = Player(whiteName, Color::WHITE);
    black = Player(blackName, Color::BLACK);
    turn = Color::WHITE;
    outcome = Outcome::ONGOING;
    selected = Position();
    targets.clear();
    historyScroll = 0;
    whiteNameBox.setText(whiteName);
    blackNameBox.setText(blackName);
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
        turn = opposite(turn);
        showMessage("", false);
    } catch (const InvalidMoveException& e) {
        showMessage(e.what(), true);
    }
    selected = Position();
    targets.clear();
    historyScroll = 0;
    updateOutcome();
}

void GuiGame::undoLastMove() {
    if (history.empty()) {
        showMessage("There are no moves to undo.", true);
        return;
    }
    Move last = history.pop();
    board.undoMove(last);
    turn = opposite(turn);
    if (last.getCapturedPiece() != nullptr) {
        playerOf(turn).removeLastCaptured();
    }
    selected = Position();
    targets.clear();
    historyScroll = 0;
    showMessage("Took back " + colorName(turn) + "'s move " + last.toString() + ".", false);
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

    // 2. The file is good: replay it for real (this rebuilds castling rights, en passant and undo history)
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
    if (dialog == Dialog::SAVE_FILE || dialog == Dialog::LOAD_FILE) {
        fileNameBox.setText("savegame.txt");
        fileNameBox.setFocused(true);
    }
}

// =============================================================================================
//  Input
// =============================================================================================

void GuiGame::update() {
    pointerCursor = false;
    if (dialog != Dialog::NONE) {
        updateDialog();
    } else if (screen == Screen::START) {
        updateStartScreen();
    } else if (screen == Screen::PLAYING) {
        updateGameScreen();
    } else if (screen == Screen::GAME_OVER) {
        updateEndScreen();
    } else {
        updateLeaderboardScreen();
    }
    rl::SetMouseCursor(pointerCursor ? rl::MOUSE_CURSOR_POINTING_HAND : rl::MOUSE_CURSOR_DEFAULT);
}

void GuiGame::updateWidgets(const std::vector<Widget*>& widgets) {
    for (size_t i = 0; i < widgets.size(); i++) {
        widgets[i]->update();  // OOP: runtime polymorphism — Button::update or TextBox::update
        if (widgets[i]->isHovered()) {
            pointerCursor = true;
        }
    }
}

void GuiGame::updateStartScreen() {
    updateWidgets({&whiteNameBox, &blackNameBox, &startButton, &startLoadButton, &startLeaderboardButton,
                   &quitButton});

    // Tab jumps between the two name boxes
    if (rl::IsKeyPressed(rl::KEY_TAB)) {
        bool whiteHadFocus = whiteNameBox.isFocused();
        whiteNameBox.setFocused(!whiteHadFocus);
        blackNameBox.setFocused(whiteHadFocus);
    }

    if (startButton.wasClicked() || rl::IsKeyPressed(rl::KEY_ENTER)) {
        // OOP: exception handling — bad names are reported with InvalidInputException
        try {
            validateNames(whiteNameBox.getText(), blackNameBox.getText());
            startError = "";
            startGame(whiteNameBox.getText(), blackNameBox.getText());
        } catch (const InvalidInputException& e) {
            startError = e.what();
        }
    } else if (startLoadButton.wasClicked()) {
        openDialog(Dialog::LOAD_FILE);
    } else if (startLeaderboardButton.wasClicked()) {
        openLeaderboard(Screen::START);
    } else if (quitButton.wasClicked()) {
        quitRequested = true;
    }
}

void GuiGame::updateGameScreen() {
    undoButton.setEnabled(!history.empty());
    updateWidgets({&undoButton, &saveButton, &loadButton, &newGameButton, &resignButton, &drawButton});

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
        openDialog(Dialog::CONFIRM_DRAW);
    }

    // The board
    Position hover = boardView.squareAt(rl::GetMousePosition());
    if (hover.isValid()) {
        Piece* piece = board.getPiece(hover);
        bool ownPiece = piece != nullptr && piece->getColor() == turn;
        bool isTarget = std::find(targets.begin(), targets.end(), hover) != targets.end();
        if (ownPiece || isTarget) {
            pointerCursor = true;
        }
        if (rl::IsMouseButtonPressed(rl::MOUSE_BUTTON_LEFT)) {
            clickSquare(hover);
        }
    }
    if (rl::IsKeyPressed(rl::KEY_ESCAPE)) {
        selected = Position();
        targets.clear();
    }

    // Mouse wheel scrolls the move list
    int rows = (history.size() + 1) / 2;
    historyScroll += static_cast<int>(rl::GetMouseWheelMove());
    historyScroll = std::max(0, std::min(historyScroll, std::max(0, rows - MOVE_ROWS)));
}

void GuiGame::updateEndScreen() {
    rl::Rectangle card = centeredCard(540, 250);
    float buttonY = card.y + card.height - 72;
    playAgainButton.setBounds(rl::Rectangle{card.x + 30, buttonY, 150, 48});
    endLeaderboardButton.setBounds(rl::Rectangle{card.x + 195, buttonY, 150, 48});
    endMenuButton.setBounds(rl::Rectangle{card.x + 360, buttonY, 150, 48});
    updateWidgets({&playAgainButton, &endLeaderboardButton, &endMenuButton});

    if (playAgainButton.wasClicked()) {
        startGame(white.getName(), black.getName());
    } else if (endLeaderboardButton.wasClicked()) {
        openLeaderboard(Screen::GAME_OVER);
    } else if (endMenuButton.wasClicked()) {
        screen = Screen::START;
    }
}

void GuiGame::updateLeaderboardScreen() {
    updateWidgets({&backButton});
    if (backButton.wasClicked() || rl::IsKeyPressed(rl::KEY_ESCAPE)) {
        screen = leaderboardReturn;
    }
}

void GuiGame::updateDialog() {
    if (dialog == Dialog::PROMOTION) {
        updatePromotionDialog();
    } else if (dialog == Dialog::SAVE_FILE || dialog == Dialog::LOAD_FILE) {
        updateFileDialog();
    } else {
        updateConfirmDialog();
    }
}

rl::Rectangle GuiGame::promotionTile(int index) const {
    rl::Rectangle card = centeredCard(DIALOG_W, 250);
    float size = 90.0f;
    float gap = (card.width - 4 * size) / 5.0f;
    return rl::Rectangle{card.x + gap + index * (size + gap), card.y + 70, size, size};
}

void GuiGame::updatePromotionDialog() {
    rl::Rectangle card = centeredCard(DIALOG_W, 250);
    promotionCancelButton.setBounds(rl::Rectangle{card.x + (card.width - 180) / 2.0f, card.y + 186, 180, 42});
    updateWidgets({&promotionCancelButton});

    const char choices[4] = {'Q', 'R', 'B', 'N'};
    for (int i = 0; i < 4; i++) {
        if (rl::CheckCollisionPointRec(rl::GetMousePosition(), promotionTile(i))) {
            pointerCursor = true;
            if (rl::IsMouseButtonPressed(rl::MOUSE_BUTTON_LEFT)) {
                dialog = Dialog::NONE;
                playMove(promotionFrom, promotionTo, choices[i]);
                return;
            }
        }
    }
    if (promotionCancelButton.wasClicked() || rl::IsKeyPressed(rl::KEY_ESCAPE)) {
        dialog = Dialog::NONE;
    }
}

void GuiGame::updateConfirmDialog() {
    rl::Rectangle card = centeredCard(DIALOG_W, 210);
    yesButton.setBounds(rl::Rectangle{card.x + 40, card.y + 140, 180, 46});
    noButton.setBounds(rl::Rectangle{card.x + card.width - 220, card.y + 140, 180, 46});
    updateWidgets({&yesButton, &noButton});

    bool yes = yesButton.wasClicked();
    bool no = noButton.wasClicked() || rl::IsKeyPressed(rl::KEY_ESCAPE);
    if (!yes && !no) {
        return;
    }

    Dialog answered = dialog;
    dialog = Dialog::NONE;
    if (answered == Dialog::CONFIRM_RESIGN && yes) {
        outcome = (turn == Color::WHITE) ? Outcome::BLACK_WINS : Outcome::WHITE_WINS;
        resultTitle = playerOf(turn).getName() + " resigned";
        resultDetail = playerOf(opposite(turn)).getName() + " (" + colorName(opposite(turn)) + ") wins.";
        finishGame();
    } else if (answered == Dialog::CONFIRM_DRAW) {
        if (yes) {
            outcome = Outcome::DRAW;
            resultTitle = "Draw agreed";
            resultDetail = "Both players agreed to a draw.";
            finishGame();
        } else {
            showMessage(playerOf(opposite(turn)).getName() + " declined the draw. Play on!", false);
        }
    } else if (answered == Dialog::CONFIRM_NEW_GAME && yes) {
        screen = Screen::START;  // the names stay filled in
    }
}

void GuiGame::updateFileDialog() {
    bool loading = (dialog == Dialog::LOAD_FILE);
    rl::Rectangle card = centeredCard(DIALOG_W, loading ? 330.0f : 230.0f);
    fileNameBox.setBounds(rl::Rectangle{card.x + 30, card.y + 70, card.width - 60, 44});
    float buttonY = card.y + card.height - 66;
    fileOkButton.setLabel(loading ? "Load" : "Save");
    fileOkButton.setBounds(rl::Rectangle{card.x + 40, buttonY, 180, 46});
    fileCancelButton.setBounds(rl::Rectangle{card.x + card.width - 220, buttonY, 180, 46});

    std::vector<Widget*> widgets = {&fileNameBox, &fileOkButton, &fileCancelButton};
    if (loading) {
        for (size_t i = 0; i < demoButtons.size(); i++) {
            float x = card.x + 30 + (i % 3) * 136.0f;
            float y = card.y + 152 + (i / 3) * 44.0f;
            demoButtons[i].setBounds(rl::Rectangle{x, y, 128, 36});
            widgets.push_back(&demoButtons[i]);
        }
    }
    updateWidgets(widgets);
    fileNameBox.setFocused(true);  // typing always goes to the file name

    for (size_t i = 0; i < demoButtons.size() && loading; i++) {
        if (demoButtons[i].wasClicked()) {
            fileNameBox.setText(demoFiles[i]);
        }
    }

    if (fileCancelButton.wasClicked() || rl::IsKeyPressed(rl::KEY_ESCAPE)) {
        dialog = Dialog::NONE;
        return;
    }
    if (!fileOkButton.wasClicked() && !rl::IsKeyPressed(rl::KEY_ENTER)) {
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
//  Drawing
// =============================================================================================

void GuiGame::draw() const {
    rl::DrawRectangleRec(rl::Rectangle{0, 0, Ui::WIDTH, Ui::HEIGHT}, Ui::BACKGROUND);
    if (screen == Screen::START) {
        drawStartScreen();
    } else if (screen == Screen::PLAYING) {
        drawGameScreen();
    } else if (screen == Screen::GAME_OVER) {
        drawEndScreen();
    } else {
        drawLeaderboardScreen();
    }
    if (dialog != Dialog::NONE) {
        drawDialog();
    }
}

void GuiGame::drawWidgets(const std::vector<const Widget*>& widgets) const {
    for (size_t i = 0; i < widgets.size(); i++) {
        widgets[i]->draw();  // OOP: runtime polymorphism — Button::draw or TextBox::draw
    }
}

void GuiGame::drawStartScreen() const {
    Ui::textCentered("CHESS", rl::Rectangle{0, 40, Ui::WIDTH, 80}, 76, Ui::TEXT, true);
    Ui::textCentered("Object-Oriented Programming Lab  -  BSE-3A  -  Bahria University H-11",
                     rl::Rectangle{0, 118, Ui::WIDTH, 24}, 17, Ui::TEXT_DIM);

    // A row of pieces as decoration
    const char row[8] = {'R', 'N', 'B', 'Q', 'k', 'b', 'n', 'r'};
    for (int i = 0; i < 8; i++) {
        PieceArt::draw(row[i], rl::Vector2{Ui::WIDTH / 2.0f + (i - 3.5f) * 62.0f, 192}, 60);
    }

    rl::Rectangle card{300, 250, 400, 350};
    Ui::panel(card, Ui::PANEL);
    Ui::text("White player", 330, 290, 18, Ui::TEXT_DIM, true);
    Ui::text("Black player", 330, 370, 18, Ui::TEXT_DIM, true);
    if (!startError.empty()) {
        Ui::textCentered(startError, rl::Rectangle{card.x, 448, card.width, 26}, 16, Ui::ERROR_TEXT);
    }
    drawWidgets({&whiteNameBox, &blackNameBox, &startButton, &startLoadButton, &startLeaderboardButton,
                 &quitButton});

    Ui::textCentered("Names are one word (no spaces) - Tab switches box - Enter starts",
                     rl::Rectangle{0, 618, Ui::WIDTH, 22}, 15, Ui::TEXT_DIM);
    if (gamesFinished > 0) {
        Ui::textCentered("Games finished this session: " + std::to_string(gamesFinished),
                         rl::Rectangle{0, 642, Ui::WIDTH, 22}, 15, Ui::TEXT_DIM);
    }
}

void GuiGame::drawGameScreen() const {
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
    boardView.draw(board, highlights);

    // Side panel: Black on top, White below (like the board)
    drawPlayerCard(Color::BLACK, 20);
    drawPlayerCard(Color::WHITE, 112);
    drawStatus(rl::Rectangle{PANEL_X, 206, PANEL_W, 46});
    drawMoveList(rl::Rectangle{PANEL_X, 262, PANEL_W, 274});
    drawWidgets({&undoButton, &saveButton, &loadButton, &newGameButton, &resignButton, &drawButton});
}

void GuiGame::drawPlayerCard(Color side, float y) const {
    const Player& player = playerOf(side);
    bool toMove = (side == turn) && screen == Screen::PLAYING;
    rl::Rectangle box{PANEL_X, y, PANEL_W, 84};
    Ui::panel(box, toMove ? Ui::PANEL_LIGHT : Ui::PANEL);
    if (toMove) {
        rl::DrawRectangleRounded(rl::Rectangle{PANEL_X, y + 8, 5, 68}, 1.0f, 4, Ui::ACCENT);
    }

    PieceArt::draw(side == Color::WHITE ? 'K' : 'k', rl::Vector2{PANEL_X + 34, y + 34}, 46);
    Ui::text(player.getName(), PANEL_X + 66, y + 9, 22, Ui::TEXT, true);
    std::string label = colorName(side) + (toMove ? "  -  to move" : "");
    Ui::text(label, PANEL_X + 66, y + 35, 15, toMove ? Ui::ACCENT : Ui::TEXT_DIM);

    // Captured pieces, drawn small
    const std::vector<Piece*>& captured = player.getCaptured();
    for (size_t i = 0; i < captured.size(); i++) {
        // OOP: runtime polymorphism — each captured Piece* tells us its own symbol
        PieceArt::draw(captured[i]->getSymbol(), rl::Vector2{PANEL_X + 76 + i * 15.0f, y + 66}, 22);
    }
    int lead = player.getMaterial() - playerOf(opposite(side)).getMaterial();
    if (lead > 0) {
        Ui::text("+" + std::to_string(lead), PANEL_X + PANEL_W - 40, y + 56, 18, Ui::OK_TEXT, true);
    }
}

void GuiGame::drawStatus(rl::Rectangle box) const {
    bool inCheck = board.isInCheck(turn);
    rl::Color background = inCheck ? rl::Color{150, 40, 40, 255} : Ui::PANEL;
    Ui::panel(box, background);

    std::string text;
    rl::Color color = Ui::TEXT;
    if (inCheck) {
        text = "CHECK!  " + playerOf(turn).getName() + " must save the King";
    } else if (!message.empty()) {
        text = message;
        color = messageIsError ? Ui::ERROR_TEXT : Ui::OK_TEXT;
    } else {
        text = playerOf(turn).getName() + " (" + colorName(turn) + ") to move";
        color = Ui::TEXT_DIM;
    }
    float size = 17;
    while (size > 11 && Ui::textWidth(text, size, inCheck) > box.width - 20) {
        size -= 1;  // shrink long messages so they fit
    }
    Ui::textCentered(text, box, size, color, inCheck);
}

void GuiGame::drawMoveList(rl::Rectangle box) const {
    Ui::panel(box, Ui::PANEL);
    Ui::text("Moves", box.x + 14, box.y + 10, 18, Ui::TEXT, true);

    const std::vector<Move>& moves = history.getAll();
    int rows = static_cast<int>(moves.size() + 1) / 2;
    if (rows == 0) {
        Ui::text("No moves yet. White starts.", box.x + 14, box.y + 44, 16, Ui::TEXT_DIM);
        return;
    }

    int firstRow = std::max(0, rows - MOVE_ROWS - historyScroll);
    int lastRow = std::min(rows, firstRow + MOVE_ROWS);
    for (int r = firstRow; r < lastRow; r++) {
        float y = box.y + 42 + (r - firstRow) * 25.0f;
        if (r % 2 == 1) {
            rl::DrawRectangleRec(rl::Rectangle{box.x + 6, y - 3, box.width - 12, 25}, Ui::PANEL_LIGHT);
        }
        Ui::text(std::to_string(r + 1) + ".", box.x + 14, y, 16, Ui::TEXT_DIM);
        Ui::text(moves[2 * r].toString(), box.x + 64, y, 16, Ui::TEXT);
        if (2 * r + 1 < static_cast<int>(moves.size())) {
            Ui::text(moves[2 * r + 1].toString(), box.x + 184, y, 16, Ui::TEXT);
        }
    }
    if (rows > MOVE_ROWS) {
        Ui::text("scroll", box.x + box.width - 56, box.y + 12, 14, Ui::TEXT_DIM);
    }
}

void GuiGame::drawEndScreen() const {
    drawGameScreen();  // the final position stays visible behind the result
    rl::DrawRectangleRec(rl::Rectangle{0, 0, Ui::WIDTH, Ui::HEIGHT}, Ui::SHADE);

    rl::Rectangle card = centeredCard(540, 250);
    Ui::panel(card, Ui::PANEL);
    rl::Color titleColor = (outcome == Outcome::DRAW) ? Ui::TEXT : Ui::ACCENT;
    Ui::textCentered(resultTitle, rl::Rectangle{card.x, card.y + 22, card.width, 50}, 40, titleColor, true);
    Ui::textCentered(resultDetail, rl::Rectangle{card.x, card.y + 82, card.width, 26}, 19, Ui::TEXT);
    bool noteIsError = leaderboardNote.find("NOT") != std::string::npos;
    Ui::textCentered(leaderboardNote, rl::Rectangle{card.x, card.y + 116, card.width, 24}, 15,
                     noteIsError ? Ui::ERROR_TEXT : Ui::TEXT_DIM);
    drawWidgets({&playAgainButton, &endLeaderboardButton, &endMenuButton});
}

void GuiGame::drawLeaderboardScreen() const {
    Ui::textCentered("Leaderboard", rl::Rectangle{0, 30, Ui::WIDTH, 60}, 46, Ui::TEXT, true);
    rl::Rectangle card{180, 106, 640, 464};
    Ui::panel(card, Ui::PANEL);

    if (!rankingError.empty()) {
        Ui::textCentered(rankingError, rl::Rectangle{card.x, card.y + 40, card.width, 30}, 16, Ui::ERROR_TEXT);
    } else if (ranking.empty()) {
        Ui::textCentered("No finished games yet. Play one!", rl::Rectangle{card.x, card.y + 40, card.width, 30}, 20,
                         Ui::TEXT_DIM);
    } else {
        const float columns[6] = {card.x + 30, card.x + 100, card.x + 330, card.x + 410, card.x + 490, card.x + 565};
        const char* headings[6] = {"#", "Player", "Wins", "Losses", "Draws", "Games"};
        for (int c = 0; c < 6; c++) {
            Ui::text(headings[c], columns[c], card.y + 20, 17, Ui::ACCENT, true);
        }
        size_t shown = std::min(ranking.size(), static_cast<size_t>(14));
        for (size_t i = 0; i < shown; i++) {
            const Player& p = ranking[i];
            float y = card.y + 56 + i * 28.0f;
            if (i % 2 == 0) {
                rl::DrawRectangleRec(rl::Rectangle{card.x + 12, y - 4, card.width - 24, 28}, Ui::PANEL_LIGHT);
            }
            Ui::text(std::to_string(i + 1), columns[0], y, 17, Ui::TEXT_DIM);
            Ui::text(p.getName(), columns[1], y, 17, Ui::TEXT, i == 0);
            Ui::text(std::to_string(p.getWins()), columns[2], y, 17, Ui::TEXT);
            Ui::text(std::to_string(p.getLosses()), columns[3], y, 17, Ui::TEXT);
            Ui::text(std::to_string(p.getDraws()), columns[4], y, 17, Ui::TEXT);
            Ui::text(std::to_string(p.getGamesPlayed()), columns[5], y, 17, Ui::TEXT);
        }
    }
    drawWidgets({&backButton});
}

void GuiGame::drawDialog() const {
    rl::DrawRectangleRec(rl::Rectangle{0, 0, Ui::WIDTH, Ui::HEIGHT}, Ui::SHADE);
    if (dialog == Dialog::PROMOTION) {
        drawPromotionDialog();
    } else if (dialog == Dialog::SAVE_FILE || dialog == Dialog::LOAD_FILE) {
        drawFileDialog();
    } else {
        drawConfirmDialog();
    }
}

void GuiGame::drawDialogCard(rl::Rectangle card, const std::string& title) const {
    Ui::panel(card, Ui::PANEL);
    Ui::textCentered(title, rl::Rectangle{card.x, card.y + 16, card.width, 34}, 26, Ui::TEXT, true);
}

void GuiGame::drawPromotionDialog() const {
    rl::Rectangle card = centeredCard(DIALOG_W, 250);
    drawDialogCard(card, "Promote your pawn to:");
    const char choices[4] = {'Q', 'R', 'B', 'N'};
    for (int i = 0; i < 4; i++) {
        rl::Rectangle tile = promotionTile(i);
        bool hover = rl::CheckCollisionPointRec(rl::GetMousePosition(), tile);
        rl::DrawRectangleRounded(tile, 0.15f, 8, hover ? Ui::LIGHT_SQUARE : Ui::DARK_SQUARE);
        char symbol = (turn == Color::WHITE) ? choices[i] : static_cast<char>(std::tolower(choices[i]));
        PieceArt::draw(symbol, rl::Vector2{tile.x + tile.width / 2, tile.y + tile.height / 2}, 80);
    }
    drawWidgets({&promotionCancelButton});
}

void GuiGame::drawConfirmDialog() const {
    rl::Rectangle card = centeredCard(DIALOG_W, 210);
    std::string title;
    std::string question;
    if (dialog == Dialog::CONFIRM_RESIGN) {
        title = "Resign?";
        question = playerOf(turn).getName() + ", do you really want to give up?";
    } else if (dialog == Dialog::CONFIRM_DRAW) {
        title = "Draw offered";
        question = playerOf(opposite(turn)).getName() + ", " + playerOf(turn).getName() +
                   " offers a draw. Do you accept?";
    } else {
        title = "Leave this game?";
        question = "Moves you have not saved will be lost.";
    }
    drawDialogCard(card, title);
    float size = 18;
    while (size > 12 && Ui::textWidth(question, size) > card.width - 40) {
        size -= 1;
    }
    Ui::textCentered(question, rl::Rectangle{card.x, card.y + 72, card.width, 40}, size, Ui::TEXT_DIM);
    drawWidgets({&yesButton, &noButton});
}

void GuiGame::drawFileDialog() const {
    bool loading = (dialog == Dialog::LOAD_FILE);
    rl::Rectangle card = centeredCard(DIALOG_W, loading ? 330.0f : 230.0f);
    drawDialogCard(card, loading ? "Load a game" : "Save the game");

    std::vector<const Widget*> widgets = {&fileNameBox, &fileOkButton, &fileCancelButton};
    if (loading) {
        Ui::text("Demo games:", card.x + 30, card.y + 126, 15, Ui::TEXT_DIM, true);
        for (size_t i = 0; i < demoButtons.size(); i++) {
            widgets.push_back(&demoButtons[i]);
        }
    }
    drawWidgets(widgets);

    if (!dialogError.empty()) {
        float size = 15;
        while (size > 10 && Ui::textWidth(dialogError, size) > card.width - 30) {
            size -= 1;
        }
        float errorY = card.y + card.height - 96;
        Ui::textCentered(dialogError, rl::Rectangle{card.x, errorY, card.width, 24}, size, Ui::ERROR_TEXT);
    }
}
