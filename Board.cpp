#include "Board.h"

#include "Bishop.h"
#include "InvalidInputException.h"
#include "InvalidMoveException.h"
#include "King.h"
#include "Knight.h"
#include "Pawn.h"
#include "Queen.h"
#include "Rook.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

// ---------- construction / destruction ----------

Board::Board() {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            grid[row][col] = nullptr;
        }
    }
    setupPieces();
}

Board::~Board() {
    deleteAllPieces();
}

void Board::reset() {
    deleteAllPieces();
    setupPieces();
}

void Board::clear() {
    deleteAllPieces();
}

void Board::setupPieces() {
    // Back rank order from file a to file h
    const char backRank[8] = {'R', 'N', 'B', 'Q', 'K', 'B', 'N', 'R'};

    for (int col = 0; col < 8; col++) {
        // OOP: runtime polymorphism — the grid stores Piece*, but each points to a real Rook, Knight, ...
        grid[0][col] = createPiece(backRank[col], Position(0, col));
        grid[1][col] = createPiece('P', Position(1, col));
        grid[6][col] = createPiece('p', Position(6, col));
        grid[7][col] = createPiece(static_cast<char>(std::tolower(backRank[col])), Position(7, col));
    }
    enPassantTarget = Position();
}

void Board::deleteAllPieces() {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            delete grid[row][col];  // OOP: virtual destructor makes this delete the right type
            grid[row][col] = nullptr;
        }
    }
    for (size_t i = 0; i < offBoard.size(); i++) {
        delete offBoard[i];
    }
    offBoard.clear();
    enPassantTarget = Position();
}

void Board::removeFromOffBoard(Piece* piece) {
    // OOP: STL — std::find locates the pointer, erase removes it from the vector
    std::vector<Piece*>::iterator it = std::find(offBoard.begin(), offBoard.end(), piece);
    if (it != offBoard.end()) {
        offBoard.erase(it);
    }
}

void Board::placePiece(Piece* piece, Position pos) {
    delete grid[pos.row][pos.col];
    grid[pos.row][pos.col] = piece;
    piece->setPosition(pos);
}

// The bots think on their own board so the real game is never touched. Copying a Board with
// "=" is forbidden (it would delete pieces twice), so this makes fresh copies of every piece.
void Board::copyPositionFrom(const Board& other) {
    deleteAllPieces();
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* original = other.grid[row][col];
            if (original != nullptr) {
                Piece* copy = createPiece(original->getSymbol(), Position(row, col));
                copy->setMoved(original->hasMoved());  // keeps castling rights exactly the same
                grid[row][col] = copy;
            }
        }
    }
    enPassantTarget = other.enPassantTarget;
}

Piece* Board::createPiece(char letter, Position pos) {
    Color color = std::isupper(static_cast<unsigned char>(letter)) ? Color::WHITE : Color::BLACK;
    switch (std::toupper(static_cast<unsigned char>(letter))) {
        case 'P': return new Pawn(color, pos);
        case 'N': return new Knight(color, pos);
        case 'B': return new Bishop(color, pos);
        case 'R': return new Rook(color, pos);
        case 'Q': return new Queen(color, pos);
        case 'K': return new King(color, pos);
        default:  return nullptr;
    }
}

// ---------- simple queries ----------

Piece* Board::getPiece(Position pos) const {
    if (!pos.isValid()) {
        return nullptr;
    }
    return grid[pos.row][pos.col];
}

bool Board::isEmpty(Position pos) const {
    return getPiece(pos) == nullptr;
}

Position Board::getEnPassantTarget() const {
    return enPassantTarget;
}

void Board::setEnPassantTarget(Position pos) {
    enPassantTarget = pos;
}

// Walks one square at a time from 'from' towards 'to' (straight or diagonal line)
// and checks that every square in between is empty. 'from' and 'to' are not checked.
bool Board::isPathClear(Position from, Position to) const {
    int rowStep = (to.row > from.row) ? 1 : (to.row < from.row ? -1 : 0);
    int colStep = (to.col > from.col) ? 1 : (to.col < from.col ? -1 : 0);

    bool straight = (rowStep == 0 || colStep == 0);
    bool diagonal = std::abs(to.row - from.row) == std::abs(to.col - from.col);
    if (!straight && !diagonal) {
        return false;
    }

    Position current(from.row + rowStep, from.col + colStep);
    while (current != to) {
        if (!isEmpty(current)) {
            return false;
        }
        current.row += rowStep;
        current.col += colStep;
    }
    return true;
}

bool Board::isSquareAttacked(Position square, Color byColor) const {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = grid[row][col];
            // OOP: runtime polymorphism — each piece answers with its own canAttack()
            if (piece != nullptr && piece->getColor() == byColor &&
                piece->canAttack(Position(row, col), square, *this)) {
                return true;
            }
        }
    }
    return false;
}

bool Board::isInCheck(Color color) const {
    Position kingSquare = findKing(color);
    if (!kingSquare.isValid()) {
        return false;  // no king on the board (only happens in test positions)
    }
    return isSquareAttacked(kingSquare, opposite(color));
}

static bool isKingPiece(Piece* piece) {
    return piece->getType() == 'K';
}

Position Board::findKing(Color color) const {
    std::vector<Piece*> pieces = getPieces(color);
    // OOP: STL — std::find_if returns the first piece for which isKingPiece() is true
    std::vector<Piece*>::iterator it = std::find_if(pieces.begin(), pieces.end(), isKingPiece);
    if (it == pieces.end()) {
        return Position();
    }
    return (*it)->getPosition();
}

std::vector<Piece*> Board::getPieces(Color color) const {
    std::vector<Piece*> pieces;  // OOP: STL — std::vector<Piece*>
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (grid[row][col] != nullptr && grid[row][col]->getColor() == color) {
                pieces.push_back(grid[row][col]);
            }
        }
    }
    return pieces;
}

bool Board::isPromotionMove(Position from, Position to) const {
    Piece* piece = getPiece(from);
    return piece != nullptr && piece->getType() == 'P' && (to.row == 7 || to.row == 0);
}

// ---------- legality ----------

bool Board::isLegalMove(Position from, Position to) {
    Piece* piece = getPiece(from);
    if (piece == nullptr || !to.isValid() || from == to) {
        return false;
    }
    // OOP: runtime polymorphism — piece->isValidMove() runs Pawn's, Knight's, Queen's ... rule
    if (!piece->isValidMove(from, to, *this)) {
        return false;
    }

    // Try the move, see if our own king is attacked, then take the move back.
    Move test = applyMove(from, to, 'Q');
    bool kingSafe = !isInCheck(piece->getColor());
    undoMove(test);
    return kingSafe;
}

std::vector<Move> Board::generateLegalMoves(Color color) {
    std::vector<Move> moves;  // OOP: STL — std::vector<Move>
    std::vector<Piece*> pieces = getPieces(color);
    const char promotionChoices[4] = {'Q', 'R', 'B', 'N'};

    for (size_t i = 0; i < pieces.size(); i++) {
        Position from = pieces[i]->getPosition();
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                Position to(row, col);
                if (!isLegalMove(from, to)) {
                    continue;
                }
                if (isPromotionMove(from, to)) {
                    for (int p = 0; p < 4; p++) {
                        moves.push_back(Move(from, to, promotionChoices[p]));
                    }
                } else {
                    moves.push_back(Move(from, to));
                }
            }
        }
    }
    return moves;
}

std::vector<Position> Board::getLegalTargets(Position from) {
    std::vector<Position> targets;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (isLegalMove(from, Position(row, col))) {
                targets.push_back(Position(row, col));
            }
        }
    }
    return targets;
}

// ---------- making moves ----------

Move Board::movePiece(Position from, Position to, char promotion) {
    if (!from.isValid() || !to.isValid()) {
        throw InvalidInputException("That square is not on the board.");
    }
    Piece* piece = getPiece(from);
    if (piece == nullptr) {
        throw InvalidMoveException("There is no piece on " + from.toString() + ".");
    }
    if (from == to) {
        throw InvalidMoveException("A piece must move to a different square.");
    }

    if (!piece->isValidMove(from, to, *this)) {
        Piece* target = getPiece(to);
        bool triedToCastle = piece->getType() == 'K' && from.row == to.row && std::abs(to.col - from.col) == 2;
        if (triedToCastle) {
            throw InvalidMoveException("You cannot castle now. The King and Rook must not have moved, the squares "
                                       "between them must be empty, and the King may not be in check, pass "
                                       "through check, or land in check.");
        }
        if (target != nullptr && target->getColor() == piece->getColor()) {
            throw InvalidMoveException("You cannot capture your own " + target->getName() + " on " +
                                       to.toString() + ".");
        }
        throw InvalidMoveException("A " + piece->getName() + " cannot move from " + from.toString() + " to " +
                                   to.toString() + ".");
    }

    if (!isLegalMove(from, to)) {
        if (isInCheck(piece->getColor())) {
            throw InvalidMoveException("You are in CHECK! That move does not get your King out of check.");
        }
        throw InvalidMoveException("That move would leave your own King in check.");
    }

    return applyMove(from, to, promotion);
}

Move Board::movePiece(const std::string& text) {
    std::string compact;  // the text without spaces, in lowercase
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        if (!std::isspace(ch)) {
            compact += static_cast<char>(std::tolower(ch));
        }
    }

    if (compact.size() != 4 && compact.size() != 5) {
        throw InvalidInputException("'" + text + "' is not a move. Type the from-square then the to-square, like e2 e4.");
    }

    Position from(compact.substr(0, 2));  // throws InvalidInputException for things like "z9"
    Position to(compact.substr(2, 2));

    char promotion = 'Q';
    if (compact.size() == 5) {
        promotion = static_cast<char>(std::toupper(static_cast<unsigned char>(compact[4])));
        if (promotion != 'Q' && promotion != 'R' && promotion != 'B' && promotion != 'N') {
            throw InvalidInputException("A pawn can only promote to Q, R, B or N.");
        }
    }
    return movePiece(from, to, promotion);
}

Move Board::applyMove(Position from, Position to, char promotion) {
    Piece* piece = getPiece(from);
    Move move(from, to);
    move.movedPiece = piece;
    move.previousHasMoved = piece->hasMoved();
    move.previousEnPassant = enPassantTarget;

    // 1. Capture. En passant is special: the captured pawn is beside us, not on 'to'.
    bool isPawn = (piece->getType() == 'P');
    if (isPawn && from.col != to.col && isEmpty(to)) {
        move.enPassant = true;
        move.capturedSquare = Position(from.row, to.col);
    }
    move.capturedPiece = getPiece(move.capturedSquare);
    if (move.capturedPiece != nullptr) {
        grid[move.capturedSquare.row][move.capturedSquare.col] = nullptr;
        offBoard.push_back(move.capturedPiece);  // keep it alive for undo; the destructor deletes it
    }

    // 2. Move the piece itself
    grid[to.row][to.col] = piece;
    grid[from.row][from.col] = nullptr;
    piece->setPosition(to);
    piece->setMoved(true);

    // 3. Castling: the rook jumps to the other side of the king
    if (piece->getType() == 'K' && std::abs(to.col - from.col) == 2) {
        move.castling = true;
        bool kingSide = (to.col == 6);
        Position rookFrom(from.row, kingSide ? 7 : 0);
        Position rookTo(from.row, kingSide ? 5 : 3);
        Piece* rook = getPiece(rookFrom);
        grid[rookTo.row][rookTo.col] = rook;
        grid[rookFrom.row][rookFrom.col] = nullptr;
        rook->setPosition(rookTo);
        rook->setMoved(true);
    }

    // 4. Promotion: replace the pawn with a new piece
    if (isPawn && (to.row == 7 || to.row == 0)) {
        char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(promotion)));
        if (letter != 'Q' && letter != 'R' && letter != 'B' && letter != 'N') {
            letter = 'Q';
        }
        move.promotion = letter;
        char symbol = (piece->getColor() == Color::WHITE) ? letter : static_cast<char>(std::tolower(letter));
        Piece* newPiece = createPiece(symbol, to);
        newPiece->setMoved(true);
        grid[to.row][to.col] = newPiece;
        offBoard.push_back(piece);  // the pawn leaves the board but is kept for undo
        move.promotedPiece = newPiece;
    }

    // 5. A two-square pawn move lets the opponent capture en passant on the NEXT move only
    enPassantTarget = Position();
    if (isPawn && std::abs(to.row - from.row) == 2) {
        enPassantTarget = Position((from.row + to.row) / 2, from.col);
    }
    return move;
}

void Board::undoMove(const Move& move) {
    Position from = move.from;
    Position to = move.to;
    Piece* piece = move.movedPiece;

    // Undo a promotion: delete the new piece, the pawn comes back
    if (move.promotedPiece != nullptr) {
        delete move.promotedPiece;
        removeFromOffBoard(piece);
    }

    // Move the piece back and restore its hasMoved flag
    grid[to.row][to.col] = nullptr;
    grid[from.row][from.col] = piece;
    piece->setPosition(from);
    piece->setMoved(move.previousHasMoved);

    // Bring back the captured piece (for en passant it goes beside us, not on 'to')
    if (move.capturedPiece != nullptr) {
        removeFromOffBoard(move.capturedPiece);
        grid[move.capturedSquare.row][move.capturedSquare.col] = move.capturedPiece;
        move.capturedPiece->setPosition(move.capturedSquare);
    }

    // Put the castling rook back in its corner (it had never moved before castling)
    if (move.castling) {
        bool kingSide = (to.col == 6);
        Position rookHome(from.row, kingSide ? 7 : 0);
        Position rookNow(from.row, kingSide ? 5 : 3);
        Piece* rook = getPiece(rookNow);
        grid[rookHome.row][rookHome.col] = rook;
        grid[rookNow.row][rookNow.col] = nullptr;
        rook->setPosition(rookHome);
        rook->setMoved(false);
    }

    enPassantTarget = move.previousEnPassant;
}

// ---------- printing ----------

// Prints rank 8 first, one line per rank: uppercase = White, lowercase = Black, '.' = empty.
// This is exactly the board format of savegame.txt.
std::ostream& operator<<(std::ostream& out, const Board& board) {
    for (int row = 7; row >= 0; row--) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = board.grid[row][col];  // friend: may read the private grid
            if (piece == nullptr) {
                out << '.';
            } else {
                out << *piece;  // OOP: operator<< for Piece
            }
        }
        out << '\n';
    }
    return out;
}
