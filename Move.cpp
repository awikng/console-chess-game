#include "Move.h"

Move::Move()
    : from(), to(), promotion(' '),
      movedPiece(nullptr), capturedPiece(nullptr), capturedSquare(), promotedPiece(nullptr),
      castling(false), enPassant(false), previousHasMoved(false), previousEnPassant() {}

Move::Move(Position from, Position to, char promotion)
    : from(from), to(to), promotion(promotion),
      movedPiece(nullptr), capturedPiece(nullptr), capturedSquare(to), promotedPiece(nullptr),
      castling(false), enPassant(false), previousHasMoved(false), previousEnPassant() {}

Position Move::getFrom() const {
    return from;
}

Position Move::getTo() const {
    return to;
}

char Move::getPromotion() const {
    return promotion;
}

bool Move::isPromotion() const {
    return promotion != ' ';
}

Piece* Move::getMovedPiece() const {
    return movedPiece;
}

Piece* Move::getCapturedPiece() const {
    return capturedPiece;
}

bool Move::isCastling() const {
    return castling;
}

bool Move::isEnPassant() const {
    return enPassant;
}

std::string Move::toString() const {
    std::string text = from.toString() + " " + to.toString();
    if (isPromotion()) {
        text += " ";
        text += promotion;
    }
    return text;
}
