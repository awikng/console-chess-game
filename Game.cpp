#include "Game.h"

#include "Console.h"
#include "Exceptions.h"
#include "Templates.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

// OOP: static member definition
int Game::totalGames = 0;

// Board colours (standard Windows console colour numbers, see Console.h)
static const int LIGHT_SQUARE = Console::DARK_YELLOW;
static const int DARK_SQUARE = Console::DARK_GREEN;
static const int LAST_MOVE_SQUARE = Console::DARK_CYAN;
static const int TARGET_SQUARE = Console::GREEN;
static const int SELECTED_SQUARE = Console::BLUE;
static const int CHECK_SQUARE = Console::RED;
static const int WHITE_PIECE = Console::WHITE;
static const int BLACK_PIECE = Console::BLACK;

static std::string toLower(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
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

Game::Game()
    : white("White", Color::WHITE), black("Black", Color::BLACK),
      turn(Color::WHITE), result(GameResult::ONGOING) {}

// =====================================================================
//  Main menu
// =====================================================================

void Game::printBigBanner() const {
    Console::setColor(Console::YELLOW);
    std::cout << R"BANNER(
   ____    ___  __   __    _     _         ____  _   _  _____  ____   ____
  |  _ \  / _ \ \ \ / /   / \   | |       / ___|| | | || ____|/ ___| / ___|
  | |_) || | | | \ V /   / _ \  | |      | |    | |_| ||  _|  \___ \ \___ \
  |  _ < | |_| |  | |   / ___ \ | |___   | |___ |  _  || |___  ___) | ___) |
  |_| \_\ \___/   |_|  /_/   \_\|_____|   \____||_| |_||_____||____/ |____/
)BANNER";
    Console::setColor(Console::DARK_GRAY);
    std::cout << "   Object-Oriented Programming Lab  |  BSE-3A  |  Bahria University H-11\n\n";
    Console::resetColor();
}

void Game::run() {
    std::string menuMessage;
    while (true) {
        Console::clearScreen();
        printBigBanner();
        std::cout << "   1. New Game\n";
        std::cout << "   2. Load Game\n";
        std::cout << "   3. Leaderboard\n";
        std::cout << "   4. Exit\n\n";
        Console::setColor(Console::DARK_GRAY);
        std::cout << "   Games finished this session: " << totalGames << "\n\n";
        Console::resetColor();
        if (!menuMessage.empty()) {
            Console::setColor(Console::RED);
            std::cout << "   " << menuMessage << "\n\n";
            Console::resetColor();
            menuMessage = "";
        }

        try {
            int choice = getInput<int>("   Choose an option (1-4): ");
            if (choice == 1) {
                newGameMenu();
            } else if (choice == 2) {
                loadGameMenu();
            } else if (choice == 3) {
                showLeaderboard();
            } else if (choice == 4) {
                std::cout << "\n   Thanks for playing. Goodbye!\n";
                return;
            } else {
                throw InvalidInputException("Please choose a number from 1 to 4.");
            }
        } catch (const InvalidInputException& e) {  // OOP: exception handling keeps the menu running
            menuMessage = e.what();
        } catch (const FileException& e) {
            menuMessage = e.what();
        }
    }
}

std::string Game::readPlayerName(const std::string& prompt, const std::string& otherName) const {
    while (true) {
        try {
            std::string name = readLine(prompt);
            if (name.empty()) {
                throw InvalidInputException("Please type a name.");
            }
            if (name.find(' ') != std::string::npos || name.find('\t') != std::string::npos) {
                throw InvalidInputException("Names must be ONE word (no spaces), because leaderboard.txt stores "
                                            "each player as: name wins losses draws");
            }
            if (name.size() > 12) {
                throw InvalidInputException("Please use at most 12 characters so the name fits beside the board.");
            }
            if (name == otherName) {
                throw InvalidInputException("The two players need different names (the leaderboard tells them "
                                            "apart by name).");
            }
            return name;
        } catch (const InvalidInputException& e) {
            Console::setColor(Console::RED);
            std::cout << "   " << e.what() << "\n";
            Console::resetColor();
        }
    }
}

void Game::newGameMenu() {
    Console::clearScreen();
    printBigBanner();
    std::cout << "   NEW GAME\n\n";
    std::string whiteName = readPlayerName("   White player's name: ", "");
    std::string blackName = readPlayerName("   Black player's name: ", whiteName);
    startNewGame(whiteName, blackName);
    message = "New game! " + whiteName + " plays White and moves first.";
    playLoop();
}

void Game::loadGameMenu() {
    Console::clearScreen();
    printBigBanner();
    std::cout << "   LOAD GAME\n\n";
    Console::setColor(Console::DARK_GRAY);
    std::cout << "   Demo games: demo/scholars_mate.txt  demo/promotion.txt  demo/castling.txt\n";
    std::cout << "               demo/en_passant.txt     demo/stalemate.txt\n\n";
    Console::resetColor();

    std::string fileName = readLine("   File to load [savegame.txt]: ");
    if (fileName.empty()) {
        fileName = "savegame.txt";
    }
    loadFromFile(fileName);  // throws FileException -> caught in run(), shown on the menu
    playLoop();
}

void Game::showLeaderboard() {
    Console::clearScreen();
    printBigBanner();
    std::cout << "   LEADERBOARD\n\n";

    std::vector<Player> ranking = fileManager.getRanking();  // may throw FileException
    if (ranking.empty()) {
        std::cout << "   No finished games yet. Play one!\n\n";
    } else {
        Console::setColor(Console::YELLOW);
        std::cout << "   " << std::left << std::setw(6) << "Rank" << std::setw(14) << "Player" << std::right
                  << std::setw(6) << "Wins" << std::setw(8) << "Losses" << std::setw(7) << "Draws"
                  << std::setw(8) << "Games" << "\n";
        std::cout << "   " << std::string(49, '-') << "\n";
        Console::resetColor();
        for (size_t i = 0; i < ranking.size(); i++) {
            const Player& p = ranking[i];
            std::cout << "   " << std::left << std::setw(6) << (std::to_string(i + 1) + ".") << std::setw(14)
                      << p.getName() << std::right << std::setw(6) << p.getWins() << std::setw(8) << p.getLosses()
                      << std::setw(7) << p.getDraws() << std::setw(8) << p.getGamesPlayed() << "\n";
        }
        std::cout << "\n";
    }
    waitForEnter();
}

// =====================================================================
//  Game state (also used directly by the tests)
// =====================================================================

void Game::startNewGame(const std::string& whiteName, const std::string& blackName) {
    board.reset();
    history.clear();
    white = Player(whiteName, Color::WHITE);
    black = Player(blackName, Color::BLACK);
    turn = Color::WHITE;
    result = GameResult::ONGOING;
    resultText = "";
    message = "";
    markedSquares.clear();
    selectedSquare = Position();
}

void Game::checkOwnPiece(Position from) const {
    Piece* piece = board.getPiece(from);
    if (piece == nullptr) {
        throw InvalidMoveException("There is no piece on " + from.toString() + ".");
    }
    if (piece->getColor() != turn) {
        throw InvalidMoveException("The " + piece->getName() + " on " + from.toString() + " belongs to " +
                                   colorName(piece->getColor()) + ". It is " + colorName(turn) + "'s turn.");
    }
}

void Game::playMoveText(const std::string& text) {
    std::string compact = toLower(removeSpaces(text));
    if (compact.size() < 4) {
        throw InvalidInputException("'" + text + "' is not a move. Type the from-square then the to-square, "
                                    "like e2 e4. Type 'help' for all commands.");
    }
    checkOwnPiece(Position(compact.substr(0, 2)));

    // OOP: function overloading — the string version of Board::movePiece
    Move move = board.movePiece(compact);

    if (move.getCapturedPiece() != nullptr) {
        playerOf(turn).addCaptured(move.getCapturedPiece());
    }
    history.push(move);
    turn = opposite(turn);
}

void Game::undoLastMove() {
    if (history.empty()) {
        throw InvalidMoveException("There are no moves to undo.");
    }
    Move last = history.pop();
    board.undoMove(last);
    turn = opposite(turn);  // it is the turn of the player who made that move again
    if (last.getCapturedPiece() != nullptr) {
        playerOf(turn).removeLastCaptured();
    }
    message = "Took back " + colorName(turn) + "'s move " + last.toString() + ".";
}

void Game::saveToFile(const std::string& fileName) const {
    fileManager.saveGame(fileName, white.getName(), black.getName(), turn, board, history.getAll());
}

// The file's move list is replayed from the starting position. This rebuilds castling rights,
// en passant and the undo history. Then the result must match the board written in the file.
void Game::loadFromFile(const std::string& fileName) {
    SaveData data = fileManager.loadGame(fileName);
    startNewGame(data.whiteName, data.blackName);

    for (size_t i = 0; i < data.moves.size(); i++) {
        try {
            playMoveText(data.moves[i]);
        } catch (const InvalidMoveException& e) {
            throw FileException("Move " + std::to_string(i + 1) + " (\"" + data.moves[i] + "\") in '" + fileName +
                                "' is not legal: " + e.what());
        } catch (const InvalidInputException& e) {
            throw FileException("Move " + std::to_string(i + 1) + " (\"" + data.moves[i] + "\") in '" + fileName +
                                "' cannot be read: " + e.what());
        }
    }

    std::ostringstream boardText;
    boardText << board;  // OOP: operator<< for Board
    std::istringstream lines(boardText.str());
    std::string line;
    for (int i = 0; i < 8; i++) {
        std::getline(lines, line);
        if (line != data.boardLines[i]) {
            throw FileException("The board in '" + fileName + "' does not match its move list (rank " +
                                std::to_string(8 - i) + " differs). Was the file edited by hand?");
        }
    }
    if (turn != data.turn) {
        throw FileException("'" + fileName + "' says " + colorName(data.turn) + " moves next, but after its moves "
                            "it is " + colorName(turn) + "'s turn.");
    }
    message = "Loaded '" + fileName + "' (" + std::to_string(data.moves.size()) + " moves replayed).";
}

const Board& Game::getBoard() const {
    return board;
}

Color Game::getTurn() const {
    return turn;
}

int Game::getMoveCount() const {
    return history.size();
}

std::string Game::getWhiteName() const {
    return white.getName();
}

std::string Game::getBlackName() const {
    return black.getName();
}

Player& Game::playerOf(Color color) {
    return color == Color::WHITE ? white : black;
}

const Player& Game::playerOf(Color color) const {
    return color == Color::WHITE ? white : black;
}

void Game::waitForEnter() const {
    readLine("   Press Enter to continue...");
}

// =====================================================================
//  The game loop
// =====================================================================

void Game::playLoop() {
    while (true) {
        if (result == GameResult::ONGOING) {
            updateResult();
        }
        if (result != GameResult::ONGOING) {
            finishGame();
            return;
        }

        drawScreen();
        std::string prompt = "  " + playerOf(turn).getName() + " (" + colorName(turn) + ") > ";
        std::string input = readLine(prompt);

        // OOP: exception handling — a bad command shows a message and the game simply continues
        try {
            markedSquares.clear();
            selectedSquare = Position();
            message = "";
            if (!handleCommand(input)) {
                return;  // back to the main menu
            }
        } catch (const InvalidMoveException& e) {
            message = std::string("Illegal move: ") + e.what();
        } catch (const InvalidInputException& e) {
            message = e.what();
        } catch (const FileException& e) {
            message = e.what();
        }
    }
}

bool Game::handleCommand(const std::string& input) {
    std::string lower = toLower(input);
    std::istringstream words(lower);
    std::string command;
    words >> command;

    if (command.empty()) {
        return true;
    }
    if (command == "help") {
        showHelp();
    } else if (command == "moves") {
        std::string square;
        words >> square;
        showMoves(square);
    } else if (command == "undo") {
        undoLastMove();
    } else if (command == "history") {
        showHistory();
    } else if (command == "save") {
        saveCommand();
    } else if (command == "resign") {
        return resignCommand();
    } else if (command == "draw") {
        return drawCommand();
    } else if (command == "menu" || command == "quit" || command == "exit") {
        return !askYesNo("  Leave this game and go back to the menu? Moves you have not saved will be lost.");
    } else {
        handleMove(lower);
    }
    return true;
}

void Game::handleMove(const std::string& text) {
    std::string compact = removeSpaces(text);
    // A move is 4 characters ("e2e4"), or 5 when it ends with a promotion letter ("e7e8q")
    bool looksLikeMove = compact.size() == 4 ||
                         (compact.size() == 5 && std::string("qrbn").find(compact[4]) != std::string::npos);
    if (!looksLikeMove) {
        throw InvalidInputException("I don't understand '" + text + "'. Type a move like e2 e4, or 'help' "
                                    "to see all commands.");
    }
    Position from(compact.substr(0, 2));  // throws InvalidInputException for things like "z9"
    Position to(compact.substr(2, 2));
    checkOwnPiece(from);

    // Pawn reaching the last rank: ask which piece it becomes (only if the move itself is legal)
    if (compact.size() == 4 && board.isPromotionMove(from, to) && board.isLegalMove(from, to)) {
        compact += askPromotionPiece();
    }

    std::string moverName = playerOf(turn).getName();
    playMoveText(compact);
    message = moverName + " played " + history.top().toString() + ".";
    if (history.top().isCastling()) {
        message += " (castling)";
    } else if (history.top().isEnPassant()) {
        message += " (en passant!)";
    } else if (history.top().isPromotion()) {
        message += " (pawn promoted)";
    }
}

char Game::askPromotionPiece() const {
    const std::string prompt = "  Pawn promotion! Choose Q (Queen), R (Rook), B (Bishop) or N (Knight): ";
    for (int attempt = 1; attempt <= 2; attempt++) {
        try {
            char choice = static_cast<char>(std::toupper(static_cast<unsigned char>(getInput<char>(prompt))));
            if (choice == 'Q' || choice == 'R' || choice == 'B' || choice == 'N') {
                return choice;
            }
            throw InvalidInputException("Please type Q, R, B or N.");
        } catch (const InvalidInputException& e) {
            std::cout << "  " << e.what() << "\n";
        }
    }
    std::cout << "  No valid choice - the pawn becomes a Queen.\n";
    return 'Q';
}

void Game::showMoves(const std::string& squareText) {
    if (squareText.empty()) {
        throw InvalidInputException("Tell me which piece, for example: moves e2");
    }
    Position from(squareText);  // throws InvalidInputException
    Piece* piece = board.getPiece(from);
    if (piece == nullptr) {
        throw InvalidInputException("There is no piece on " + from.toString() + ".");
    }

    markedSquares = board.getLegalTargets(from);
    selectedSquare = from;
    std::string owner = colorName(piece->getColor()) + " " + piece->getName() + " on " + from.toString();
    if (markedSquares.empty()) {
        message = owner + " has no legal moves.";
        return;
    }
    message = owner + " can move to:";
    for (size_t i = 0; i < markedSquares.size(); i++) {
        message += " " + markedSquares[i].toString();
    }
}

void Game::showHistory() const {
    Console::clearScreen();
    printBigBanner();
    std::cout << "   MOVE HISTORY  (" << white.getName() << " vs " << black.getName() << ")\n\n";

    const std::vector<Move>& moves = history.getAll();
    if (moves.empty()) {
        std::cout << "   No moves yet.\n";
    } else {
        Console::setColor(Console::YELLOW);
        std::cout << "   " << std::left << std::setw(6) << "#" << std::setw(12) << "White" << "Black\n";
        Console::resetColor();
        for (size_t i = 0; i < moves.size(); i += 2) {
            std::cout << "   " << std::left << std::setw(6) << (std::to_string(i / 2 + 1) + ".") << std::setw(12)
                      << moves[i].toString();
            if (i + 1 < moves.size()) {
                std::cout << moves[i + 1].toString();
            }
            std::cout << "\n";
        }
    }
    std::cout << "\n";
    waitForEnter();
}

void Game::showHelp() const {
    Console::clearScreen();
    printBigBanner();
    std::cout << "   COMMANDS (not case-sensitive)\n\n";
    const char* lines[][2] = {
        {"e2 e4  or  e2e4", "move the piece on e2 to e4"},
        {"e7 e8 q", "move + promote straight away (q, r, b or n)"},
        {"e1 g1", "castle: move the King two squares"},
        {"moves e2", "show where the piece on e2 can go"},
        {"undo", "take back the last move"},
        {"history", "list all moves of this game"},
        {"save", "save the game to a file"},
        {"draw", "offer a draw (the other player says y/n)"},
        {"resign", "give up - the other player wins"},
        {"help", "show this screen"},
        {"menu", "go back to the main menu"},
    };
    for (const auto& line : lines) {
        Console::setColor(Console::CYAN);
        std::cout << "   " << std::left << std::setw(18) << line[0];
        Console::resetColor();
        std::cout << line[1] << "\n";
    }
    std::cout << "\n   Board: UPPERCASE = White, lowercase = Black.  P pawn, N knight, B bishop,\n"
              << "          R rook, Q queen, K king.  The last move is highlighted.\n\n";
    waitForEnter();
}

void Game::saveCommand() {
    std::string fileName = readLine("  Save as [savegame.txt]: ");
    if (fileName.empty()) {
        fileName = "savegame.txt";
    }
    saveToFile(fileName);  // throws FileException if it fails
    message = "Game saved to '" + fileName + "'.";
}

bool Game::resignCommand() {
    std::string name = playerOf(turn).getName();
    if (!askYesNo("  " + name + ", do you really want to resign?")) {
        message = "Resignation cancelled.";
        return true;
    }
    result = (turn == Color::WHITE) ? GameResult::BLACK_WINS : GameResult::WHITE_WINS;
    resultText = name + " resigned. " + playerOf(opposite(turn)).getName() + " wins!";
    return true;  // the loop sees the result and ends the game
}

bool Game::drawCommand() {
    std::string offering = playerOf(turn).getName();
    std::string other = playerOf(opposite(turn)).getName();
    if (askYesNo("  " + other + ", " + offering + " offers a draw. Do you accept?")) {
        result = GameResult::DRAW;
        resultText = "Draw agreed by both players.";
    } else {
        message = other + " declined the draw. Play on!";
    }
    return true;
}

// Checkmate, stalemate, or only the two kings left
void Game::updateResult() {
    if (board.getPieces(Color::WHITE).size() == 1 && board.getPieces(Color::BLACK).size() == 1) {
        result = GameResult::DRAW;
        resultText = "Only the two Kings are left - nobody can win. It's a draw.";
        return;
    }

    std::vector<Move> legalMoves = board.generateLegalMoves(turn);
    if (!legalMoves.empty()) {
        return;
    }
    if (board.isInCheck(turn)) {
        result = (turn == Color::WHITE) ? GameResult::BLACK_WINS : GameResult::WHITE_WINS;
        resultText = "CHECKMATE! " + playerOf(opposite(turn)).getName() + " (" + colorName(opposite(turn)) +
                     ") wins!";
    } else {
        result = GameResult::DRAW;
        resultText = "STALEMATE! " + playerOf(turn).getName() + " has no legal move but is not in check. "
                     "It's a draw.";
    }
}

void Game::recordResultInLeaderboard(std::string& note) {
    try {
        std::map<std::string, Player> table = fileManager.loadLeaderboard();
        std::string whiteName = white.getName();
        std::string blackName = black.getName();
        if (table.find(whiteName) == table.end()) {
            table[whiteName] = Player(whiteName, Color::WHITE);
        }
        if (table.find(blackName) == table.end()) {
            table[blackName] = Player(blackName, Color::BLACK);
        }

        if (result == GameResult::WHITE_WINS) {
            ++table[whiteName];  // OOP: operator++ adds a win
            table[blackName].addLoss();
        } else if (result == GameResult::BLACK_WINS) {
            ++table[blackName];
            table[whiteName].addLoss();
        } else {
            table[whiteName].addDraw();
            table[blackName].addDraw();
        }
        fileManager.saveLeaderboard(table);
        note = "Leaderboard updated.";
    } catch (const FileException& e) {
        note = std::string("Leaderboard NOT updated: ") + e.what();
    }
}

void Game::finishGame() {
    totalGames++;
    std::string note;
    recordResultInLeaderboard(note);

    markedSquares.clear();
    selectedSquare = Position();
    Console::clearScreen();
    printBigBanner();
    drawBoard();
    std::cout << "\n";
    Console::setColor(Console::BLACK, result == GameResult::DRAW ? Console::CYAN : Console::YELLOW);
    std::cout << "   " << resultText << "   ";
    Console::resetColor();
    std::cout << "\n\n   " << note << "  Games finished this session: " << totalGames << "\n\n";
    waitForEnter();
}

// =====================================================================
//  Drawing the board
// =====================================================================

void Game::drawScreen() {
    Console::clearScreen();
    Console::setColor(Console::WHITE, Console::DARK_BLUE);
    std::string title = "  ROYAL CHESS   " + white.getName() + " (White)  vs  " + black.getName() + " (Black)  ";
    std::cout << title;
    Console::resetColor();
    std::cout << "\n";

    drawBoard();
    std::cout << "\n";

    if (board.isInCheck(turn)) {
        Console::setColor(Console::WHITE, Console::RED);
        std::cout << "  CHECK!  " << playerOf(turn).getName() << "'s King is under attack!  ";
        Console::resetColor();
        std::cout << "\n";
    }
    if (!message.empty()) {
        Console::setColor(Console::YELLOW);
        std::cout << "  " << message << "\n";
        Console::resetColor();
    }
    Console::setColor(Console::DARK_GRAY);
    std::cout << "  Type a move like e2 e4, or 'help' for all commands.\n";
    Console::resetColor();
}

void Game::drawBoard() {
    Position lastFrom;
    Position lastTo;
    if (!history.empty()) {
        lastFrom = history.top().getFrom();
        lastTo = history.top().getTo();
    }
    Position kingInCheck;  // stays red on the final screen too, after checkmate
    if (board.isInCheck(turn)) {
        kingInCheck = board.findKing(turn);
    }

    std::vector<std::string> panel = buildSidePanel();
    std::cout << "\n       a  b  c  d  e  f  g  h\n";
    for (int row = 7; row >= 0; row--) {
        std::cout << "   " << (row + 1) << "  ";
        for (int col = 0; col < 8; col++) {
            drawSquare(Position(row, col), lastFrom, lastTo, kingInCheck);
        }
        Console::resetColor();
        std::cout << "  " << (row + 1) << "    ";

        // Side panel: the line for the player to move is highlighted
        const std::string& line = panel[7 - row];
        bool isTurnLine = (row == 6 && turn == Color::WHITE) || (row == 5 && turn == Color::BLACK);
        if (isTurnLine) {
            Console::setColor(Console::YELLOW);
        }
        std::cout << line;
        Console::resetColor();
        std::cout << "\n";
    }
    std::cout << "       a  b  c  d  e  f  g  h\n";
}

void Game::drawSquare(Position pos, Position lastFrom, Position lastTo, Position kingInCheck) {
    bool isLight = (pos.row + pos.col) % 2 == 1;  // a1 (0,0) is a dark square
    int background = isLight ? LIGHT_SQUARE : DARK_SQUARE;

    bool isTarget = false;
    for (size_t i = 0; i < markedSquares.size(); i++) {
        if (markedSquares[i] == pos) {
            isTarget = true;
        }
    }

    if (pos == lastFrom || pos == lastTo) background = LAST_MOVE_SQUARE;
    if (isTarget) background = TARGET_SQUARE;
    if (pos == selectedSquare) background = SELECTED_SQUARE;
    if (pos == kingInCheck) background = CHECK_SQUARE;

    // OOP: friend class — Game reads Board's private grid directly
    Piece* piece = board.grid[pos.row][pos.col];
    if (piece == nullptr) {
        Console::setColor(BLACK_PIECE, background);
        std::cout << (isTarget ? " * " : "   ");
        return;
    }
    Console::setColor(piece->getColor() == Color::WHITE ? WHITE_PIECE : BLACK_PIECE, background);
    std::cout << ' ';
    piece->display();  // OOP: runtime polymorphism — each piece prints its own letter
    std::cout << ' ';
}

std::vector<std::string> Game::buildSidePanel() const {
    std::vector<std::string> panel(8);
    int moveNumber = history.size() / 2 + 1;
    panel[0] = "Move " + std::to_string(moveNumber) + "   -   " + colorName(turn) + " to move";
    panel[1] = std::string(turn == Color::WHITE ? "> " : "  ") + "White: " + white.getName();
    panel[2] = std::string(turn == Color::BLACK ? "> " : "  ") + "Black: " + black.getName();
    panel[3] = "";
    panel[4] = "Captured by White: " + white.getCapturedText();
    panel[5] = "Captured by Black: " + black.getCapturedText();

    int difference = white.getMaterial() - black.getMaterial();
    if (difference > 0) {
        panel[6] = "Material: White +" + std::to_string(difference);
    } else if (difference < 0) {
        panel[6] = "Material: Black +" + std::to_string(-difference);
    } else {
        panel[6] = "Material: equal";
    }

    if (history.empty()) {
        panel[7] = "Last move: -";
    } else {
        Color lastMover = opposite(turn);
        panel[7] = "Last move: " + colorName(lastMover) + " " + history.top().toString();
    }
    return panel;
}
