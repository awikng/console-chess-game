#include "PieceArt.h"

#include <cctype>
#include <cmath>

// ---------------------------------------------------------------------------------------------
// How a piece is drawn:
//   Each piece is a few simple shapes on a grid of "units" (about -30..30 wide, -48..40 tall).
//   1. Draw all shapes a little BIGGER in the outline colour   -> a clean dark border
//   2. Draw the same shapes at normal size in the fill colour  -> the piece body
//   3. Draw small details (eye, slit, ...) on top
// ---------------------------------------------------------------------------------------------

// Where the piece is and how big one unit is
struct PieceFrame {
    float centerX;
    float centerY;
    float unit;

    rl::Vector2 at(float x, float y) const {
        return rl::Vector2{centerX + x * unit, centerY + y * unit};
    }
};

// What colour to draw with, and how many pixels to grow every shape (for the outline pass)
struct PiecePen {
    rl::Color color;
    float grow;
};

// raylib only draws a triangle if its corners are in counter-clockwise order on screen.
// We check the order and swap two corners when needed, so any order works.
static void triangle(rl::Vector2 a, rl::Vector2 b, rl::Vector2 c, rl::Color color) {
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0) {
        rl::DrawTriangle(a, c, b, color);
    } else {
        rl::DrawTriangle(a, b, c, color);
    }
}

// A convex shape given by its corner points (in units)
static void polygon(const PieceFrame& f, const float xs[], const float ys[], int count, const PiecePen& pen) {
    for (int i = 1; i + 1 < count; i++) {
        triangle(f.at(xs[0], ys[0]), f.at(xs[i], ys[i]), f.at(xs[i + 1], ys[i + 1]), pen.color);
    }
    if (pen.grow > 0) {
        // Outline pass: thick lines along every edge plus round corners make the shape bigger
        for (int i = 0; i < count; i++) {
            int next = (i + 1) % count;
            rl::DrawLineEx(f.at(xs[i], ys[i]), f.at(xs[next], ys[next]), pen.grow * 2.0f, pen.color);
            rl::DrawCircleV(f.at(xs[i], ys[i]), pen.grow, pen.color);
        }
    }
}

static void quad(const PieceFrame& f, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
                 const PiecePen& pen) {
    const float xs[4] = {x1, x2, x3, x4};
    const float ys[4] = {y1, y2, y3, y4};
    polygon(f, xs, ys, 4, pen);
}

static void rect(const PieceFrame& f, float x, float y, float width, float height, float roundness, const PiecePen& pen) {
    rl::Vector2 corner = f.at(x, y);
    rl::Rectangle box{corner.x - pen.grow, corner.y - pen.grow, width * f.unit + 2 * pen.grow,
                      height * f.unit + 2 * pen.grow};
    rl::DrawRectangleRounded(box, roundness, 8, pen.color);
}

static void circle(const PieceFrame& f, float x, float y, float radius, const PiecePen& pen) {
    rl::DrawCircleV(f.at(x, y), radius * f.unit + pen.grow, pen.color);
}

static void ellipse(const PieceFrame& f, float x, float y, float radiusX, float radiusY, const PiecePen& pen) {
    const int points = 24;
    float xs[points];
    float ys[points];
    for (int i = 0; i < points; i++) {
        float angle = 2.0f * 3.14159265f * static_cast<float>(i) / points;
        xs[i] = x + radiusX * std::cos(angle);
        ys[i] = y + radiusY * std::sin(angle);
    }
    polygon(f, xs, ys, points, pen);
}

static void base(const PieceFrame& f, const PiecePen& pen) {
    rect(f, -30, 28, 60, 12, 0.5f, pen);
}

// ---------------------------------------------------------------------------------------------
// The six shapes
// ---------------------------------------------------------------------------------------------

static void pawnShape(const PieceFrame& f, const PiecePen& pen) {
    base(f, pen);
    quad(f, -18, 30, 18, 30, 8, 0, -8, 0, pen);   // body
    rect(f, -14, -4, 28, 7, 0.5f, pen);           // collar
    circle(f, 0, -16, 13, pen);                   // head
}

static void rookShape(const PieceFrame& f, const PiecePen& pen) {
    base(f, pen);
    quad(f, -20, 30, 20, 30, 16, -10, -16, -10, pen);  // tower
    rect(f, -22, -16, 44, 8, 0.3f, pen);               // ring under the top
    rect(f, -24, -30, 48, 15, 0.15f, pen);             // top
    rect(f, -24, -38, 12, 10, 0.15f, pen);             // three battlements
    rect(f, -6, -38, 12, 10, 0.15f, pen);
    rect(f, 12, -38, 12, 10, 0.15f, pen);
}

static void knightShape(const PieceFrame& f, const PiecePen& pen) {
    base(f, pen);
    quad(f, -16, 30, 24, 30, 20, -14, -6, -2, pen);  // neck and chest
    const float headX[5] = {-4, 16, 20, -22, -30};
    const float headY[5] = {-34, -30, -12, 6, -4};
    polygon(f, headX, headY, 5, pen);                // head, nose pointing left
    const float earX[3] = {4, 14, 10};
    const float earY[3] = {-32, -31, -44};
    polygon(f, earX, earY, 3, pen);                  // ear
}

static void bishopShape(const PieceFrame& f, const PiecePen& pen) {
    base(f, pen);
    quad(f, -18, 30, 18, 30, 7, -2, -7, -2, pen);  // body
    rect(f, -15, -8, 30, 7, 0.5f, pen);            // collar
    ellipse(f, 0, -22, 13, 16, pen);               // mitre (the tall hat)
    circle(f, 0, -41, 5, pen);                     // ball on top
}

static void queenShape(const PieceFrame& f, const PiecePen& pen) {
    base(f, pen);
    quad(f, -20, 30, 20, 30, 9, -6, -9, -6, pen);        // body
    rect(f, -17, -12, 34, 7, 0.5f, pen);                 // collar
    quad(f, -14, -12, 14, -12, 22, -30, -22, -30, pen);  // crown
    const float tipX[5] = {-22, -11, 0, 11, 22};
    const float tipY[5] = {-35, -38, -40, -38, -35};
    for (int i = 0; i < 5; i++) {
        const float spikeX[3] = {tipX[i] - 5, tipX[i] + 5, tipX[i]};
        const float spikeY[3] = {-29, -29, tipY[i]};
        polygon(f, spikeX, spikeY, 3, pen);              // crown points
        circle(f, tipX[i], tipY[i], 4.5f, pen);          // balls on the points
    }
}

static void kingShape(const PieceFrame& f, const PiecePen& pen) {
    base(f, pen);
    quad(f, -20, 30, 20, 30, 10, -8, -10, -8, pen);      // body
    rect(f, -18, -14, 36, 7, 0.5f, pen);                 // collar
    quad(f, -12, -14, 12, -14, 18, -28, -18, -28, pen);  // crown
    rect(f, -18, -32, 36, 6, 0.5f, pen);                 // crown rim
    rect(f, -3.5f, -48, 7, 18, 0.2f, pen);               // cross
    rect(f, -10, -43, 20, 6, 0.2f, pen);
}

static void drawShape(char type, const PieceFrame& f, const PiecePen& pen) {
    switch (type) {
        case 'P': pawnShape(f, pen); break;
        case 'R': rookShape(f, pen); break;
        case 'N': knightShape(f, pen); break;
        case 'B': bishopShape(f, pen); break;
        case 'Q': queenShape(f, pen); break;
        case 'K': kingShape(f, pen); break;
        default: break;
    }
}

// Small lines and dots drawn on top of the finished piece
static void drawDetails(char type, const PieceFrame& f, rl::Color color) {
    float line = 2.5f * f.unit;
    if (type == 'N') {
        rl::DrawCircleV(f.at(-7, -20), 2.8f * f.unit, color);  // eye
        rl::DrawCircleV(f.at(-25, -4), 1.6f * f.unit, color);  // nostril
    } else if (type == 'B') {
        rl::DrawLineEx(f.at(6, -30), f.at(-2, -19), line, color);  // the bishop's slit
    } else if (type == 'R') {
        rl::DrawLineEx(f.at(-21, -16), f.at(21, -16), line * 0.6f, color);
    } else if (type == 'Q' || type == 'K') {
        float collarY = (type == 'Q') ? -8.5f : -10.5f;
        rl::DrawLineEx(f.at(-14, collarY), f.at(14, collarY), line * 0.6f, color);
    }
}

void PieceArt::draw(char symbol, rl::Vector2 center, float size) {
    bool isWhite = std::isupper(static_cast<unsigned char>(symbol)) != 0;
    char type = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    const rl::Color whiteFill{248, 244, 232, 255};
    const rl::Color blackFill{50, 50, 56, 255};
    const rl::Color outline{20, 20, 22, 255};
    const rl::Color whiteDetail{40, 40, 44, 255};
    const rl::Color blackDetail{205, 205, 210, 255};

    PieceFrame frame{center.x, center.y + size * 0.03f, size / 105.0f};
    float outlineWidth = std::fmax(1.2f, 3.0f * frame.unit);

    drawShape(type, frame, PiecePen{outline, outlineWidth});
    drawShape(type, frame, PiecePen{isWhite ? whiteFill : blackFill, 0.0f});
    drawDetails(type, frame, isWhite ? whiteDetail : blackDetail);
}
