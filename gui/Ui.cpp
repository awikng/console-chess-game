// Ui.cpp - the code of the classes declared in Ui.h: Ui, PieceArt

#include <algorithm>
#include <cctype>
#include <cmath>

#include "Ui.h"
#include "Platform.h"

// =============================================================================================
//  Ui
// =============================================================================================

// OOP: static member definitions
sf::Font* Ui::regularFont = nullptr;
sf::Font* Ui::boldFont = nullptr;
float Ui::renderScale = 1.0f;

const sf::Color Ui::BACKGROUND(30, 34, 42);
const sf::Color Ui::LETTERBOX(12, 14, 18);
const sf::Color Ui::PANEL(43, 48, 58);
const sf::Color Ui::PANEL_LIGHT(55, 61, 73);
const sf::Color Ui::BORDER(70, 77, 92);
const sf::Color Ui::TEXT(236, 236, 236);
const sf::Color Ui::TEXT_DIM(160, 166, 178);
const sf::Color Ui::ACCENT(232, 178, 76);
const sf::Color Ui::ERROR_TEXT(240, 110, 100);
const sf::Color Ui::OK_TEXT(130, 205, 130);

const sf::Color Ui::LIGHT_SQUARE(235, 216, 182);
const sf::Color Ui::DARK_SQUARE(177, 133, 99);
const sf::Color Ui::LAST_MOVE(215, 200, 70, 120);
const sf::Color Ui::SELECTED(80, 150, 230, 150);
const sf::Color Ui::TARGET(25, 25, 25, 80);
const sf::Color Ui::HOVER(255, 255, 255, 45);
const sf::Color Ui::CHECK(225, 50, 50, 190);
const sf::Color Ui::CHECK_PANEL(150, 40, 40);

const sf::Color Ui::BUTTON(64, 71, 86);
const sf::Color Ui::BUTTON_HOVER(82, 91, 109);
const sf::Color Ui::BUTTON_PRIMARY(58, 128, 88);
const sf::Color Ui::BUTTON_PRIMARY_HOVER(72, 152, 106);
const sf::Color Ui::BUTTON_DANGER(150, 58, 58);
const sf::Color Ui::BUTTON_DANGER_HOVER(178, 72, 72);
const sf::Color Ui::DISABLED(52, 56, 66);
const sf::Color Ui::SHADE(0, 0, 0, 150);

// First the copy built into the exe (gui/chess_gui.rc), then the file in assets/
static bool loadFont(sf::Font& font, const char* resourceName, const std::string& fileName) {
    const void* data = nullptr;
    std::size_t size = 0;
    // SFML reads the bytes while drawing, so they must stay valid: the exe's own bytes always do
    if (findEmbeddedResource(resourceName, data, size) && font.loadFromMemory(data, size)) {
        return true;
    }
    return font.loadFromFile("assets/" + fileName);
}

bool Ui::loadFonts() {
    unloadFonts();
    regularFont = new sf::Font();
    boldFont = new sf::Font();
    bool ok = loadFont(*regularFont, "FONT_REGULAR", "DejaVuSans.ttf") &&
              loadFont(*boldFont, "FONT_BOLD", "DejaVuSans-Bold.ttf");
    if (!ok) {
        unloadFonts();
    }
    return ok;
}

void Ui::unloadFonts() {
    delete regularFont;
    delete boldFont;
    regularFont = nullptr;
    boldFont = nullptr;
}

void Ui::setRenderScale(float scale) {
    renderScale = std::max(0.1f, scale);
}

// The text is built at (size x window scale) pixels and then shrunk back to canvas units,
// so letters are drawn at their real on-screen size and never look blurry.
sf::Text Ui::makeText(const std::string& text, float size, sf::Color color, bool bold) {
    sf::Text result;
    result.setFont(bold ? *boldFont : *regularFont);
    result.setString(text);
    unsigned int pixels = static_cast<unsigned int>(std::max(1.0f, std::round(size * renderScale)));
    result.setCharacterSize(pixels);
    result.setScale(1.0f / renderScale, 1.0f / renderScale);
    result.setFillColor(color);
    return result;
}

// (x, y) is the top-left corner of the line, like in most drawing programs
void Ui::text(sf::RenderTarget& target, const std::string& text, float x, float y, float size, sf::Color color,
              bool bold) {
    sf::Text label = makeText(text, size, color, bold);
    label.setPosition(std::round(x), std::round(y - size * 0.1f));
    target.draw(label);
}

float Ui::textWidth(const std::string& text, float size, bool bold) {
    sf::Text label = makeText(text, size, sf::Color::White, bold);
    return label.getGlobalBounds().width;
}

void Ui::textCentered(sf::RenderTarget& target, const std::string& text, sf::FloatRect box, float size,
                      sf::Color color, bool bold) {
    float x = box.left + (box.width - textWidth(text, size, bold)) / 2.0f;
    // SFML puts the baseline about 'size' below the text position; capital letters are ~0.73 x size tall.
    // This places the middle of the capitals in the middle of the box.
    float y = box.top + box.height / 2.0f - size * 0.63f;
    sf::Text label = makeText(text, size, color, bold);
    label.setPosition(std::round(x), std::round(y));
    target.draw(label);
}

void Ui::roundedRect(sf::RenderTarget& target, sf::FloatRect box, float roundness, sf::Color fill,
                     sf::Color outline, float outlineThickness) {
    const int pointsPerCorner = 8;
    const float pi = 3.14159265f;
    float radius = std::max(0.0f, std::min(roundness, 1.0f)) * std::min(box.width, box.height) / 2.0f;

    // The centres of the four corner arcs, clockwise from the top-left
    sf::Vector2f centers[4] = {
        {box.left + radius, box.top + radius},
        {box.left + box.width - radius, box.top + radius},
        {box.left + box.width - radius, box.top + box.height - radius},
        {box.left + radius, box.top + box.height - radius},
    };

    sf::ConvexShape shape(4 * pointsPerCorner);
    for (int corner = 0; corner < 4; corner++) {
        float startAngle = pi + corner * pi / 2.0f;  // top-left arc starts pointing left
        for (int i = 0; i < pointsPerCorner; i++) {
            float angle = startAngle + (pi / 2.0f) * i / (pointsPerCorner - 1);
            sf::Vector2f point(centers[corner].x + radius * std::cos(angle),
                               centers[corner].y + radius * std::sin(angle));
            shape.setPoint(corner * pointsPerCorner + i, point);
        }
    }
    shape.setFillColor(fill);
    if (outlineThickness > 0.0f) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(-outlineThickness);  // negative = drawn inside the box
    }
    target.draw(shape);
}

void Ui::rect(sf::RenderTarget& target, sf::FloatRect box, sf::Color fill) {
    sf::RectangleShape shape(sf::Vector2f(box.width, box.height));
    shape.setPosition(box.left, box.top);
    shape.setFillColor(fill);
    target.draw(shape);
}

void Ui::panel(sf::RenderTarget& target, sf::FloatRect box, sf::Color color) {
    Ui::roundedRect(target, box, 0.06f, color, BORDER, 1.0f);
}

void Ui::showError(const std::string& message) {
    showErrorBox(message);
}

// =============================================================================================
//  PieceArt
// =============================================================================================

// OOP: static member definition
sf::Texture* PieceArt::textures[12] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                       nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};

// The pieces are drawn this big inside their 256 x 256 texture
static const float DRAW_SIZE = 240.0f;

// ---------------------------------------------------------------------------------------------
// How a piece is drawn:
//   Each piece is a few simple shapes on a grid of "units" (about -30..30 wide, -48..40 tall).
//   1. Draw all shapes a little BIGGER in the outline colour   -> a clean dark border
//   2. Draw the same shapes at normal size in the fill colour  -> the piece body
//   3. Draw small details (eye, slit, ...) on top
// ---------------------------------------------------------------------------------------------

// Where the piece is, how big one unit is, and what we draw on
struct PieceFrame {
    sf::RenderTarget& target;
    float centerX;
    float centerY;
    float unit;

    sf::Vector2f at(float x, float y) const {
        return sf::Vector2f(centerX + x * unit, centerY + y * unit);
    }
};

// What colour to draw with, and how many pixels to grow every shape (for the outline pass)
struct PiecePen {
    sf::Color color;
    float grow;
};

static void dot(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color color) {
    sf::CircleShape shape(radius, 40);
    shape.setOrigin(radius, radius);
    shape.setPosition(center);
    shape.setFillColor(color);
    target.draw(shape);
}

// A straight line 'width' pixels thick, as a thin four-cornered shape
static void thickLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float width, sf::Color color) {
    sf::Vector2f direction = b - a;
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length <= 0.0f) {
        return;
    }
    // A vector at right angles to the line, half the width long
    sf::Vector2f side(-direction.y / length * width / 2.0f, direction.x / length * width / 2.0f);
    sf::ConvexShape shape(4);
    shape.setPoint(0, a + side);
    shape.setPoint(1, b + side);
    shape.setPoint(2, b - side);
    shape.setPoint(3, a - side);
    shape.setFillColor(color);
    target.draw(shape);
}

// A convex shape given by its corner points (in units)
static void polygon(const PieceFrame& f, const float xs[], const float ys[], int count, const PiecePen& pen) {
    sf::ConvexShape shape(count);
    for (int i = 0; i < count; i++) {
        shape.setPoint(i, f.at(xs[i], ys[i]));
    }
    shape.setFillColor(pen.color);
    f.target.draw(shape);

    if (pen.grow > 0) {
        // Outline pass: thick lines along every edge plus round corners make the shape bigger
        for (int i = 0; i < count; i++) {
            int next = (i + 1) % count;
            thickLine(f.target, f.at(xs[i], ys[i]), f.at(xs[next], ys[next]), pen.grow * 2.0f, pen.color);
            dot(f.target, f.at(xs[i], ys[i]), pen.grow, pen.color);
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
    sf::Vector2f corner = f.at(x, y);
    sf::FloatRect box(corner.x - pen.grow, corner.y - pen.grow, width * f.unit + 2 * pen.grow,
                      height * f.unit + 2 * pen.grow);
    Ui::roundedRect(f.target, box, roundness, pen.color);
}

static void circle(const PieceFrame& f, float x, float y, float radius, const PiecePen& pen) {
    dot(f.target, f.at(x, y), radius * f.unit + pen.grow, pen.color);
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
static void drawDetails(char type, const PieceFrame& f, sf::Color color) {
    float line = 2.5f * f.unit;
    if (type == 'N') {
        dot(f.target, f.at(-7, -20), 2.8f * f.unit, color);  // eye
        dot(f.target, f.at(-25, -4), 1.6f * f.unit, color);  // nostril
    } else if (type == 'B') {
        thickLine(f.target, f.at(6, -30), f.at(-2, -19), line, color);  // the bishop's slit
    } else if (type == 'R') {
        thickLine(f.target, f.at(-21, -16), f.at(21, -16), line * 0.6f, color);
    } else if (type == 'Q' || type == 'K') {
        float collarY = (type == 'Q') ? -8.5f : -10.5f;
        thickLine(f.target, f.at(-14, collarY), f.at(14, collarY), line * 0.6f, color);
    }
}

// Draws one whole piece (outline, body, details) centred on 'center'
static void drawPiece(sf::RenderTarget& target, char symbol, sf::Vector2f center, float size) {
    bool isWhite = std::isupper(static_cast<unsigned char>(symbol)) != 0;
    char type = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    const sf::Color whiteFill(248, 244, 232);
    const sf::Color blackFill(50, 50, 56);
    const sf::Color outline(20, 20, 22);
    const sf::Color whiteDetail(40, 40, 44);
    const sf::Color blackDetail(205, 205, 210);

    PieceFrame frame{target, center.x, center.y + size * 0.03f, size / 105.0f};
    float outlineWidth = std::fmax(1.2f, 3.0f * frame.unit);

    drawShape(type, frame, PiecePen{outline, outlineWidth});
    drawShape(type, frame, PiecePen{isWhite ? whiteFill : blackFill, 0.0f});
    drawDetails(type, frame, isWhite ? whiteDetail : blackDetail);
}

// ---------------------------------------------------------------------------------------------
// The 12 textures
// ---------------------------------------------------------------------------------------------

// 0-5 = White P N B R Q K, 6-11 = Black p n b r q k, -1 = not a piece letter
int PieceArt::textureIndex(char symbol) {
    const char letters[12] = {'P', 'N', 'B', 'R', 'Q', 'K', 'p', 'n', 'b', 'r', 'q', 'k'};
    for (int i = 0; i < 12; i++) {
        if (letters[i] == symbol) {
            return i;
        }
    }
    return -1;
}

bool PieceArt::load() {
    unload();
    const char letters[12] = {'P', 'N', 'B', 'R', 'Q', 'K', 'p', 'n', 'b', 'r', 'q', 'k'};

    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;  // smooth edges (if the graphics card supports it)
    for (int i = 0; i < 12; i++) {
        sf::RenderTexture canvas;
        if (!canvas.create(TEXTURE_SIZE, TEXTURE_SIZE, settings)) {
            unload();
            return false;
        }
        canvas.clear(sf::Color::Transparent);
        drawPiece(canvas, letters[i], sf::Vector2f(TEXTURE_SIZE / 2.0f, TEXTURE_SIZE / 2.0f), DRAW_SIZE);
        canvas.display();

        // Keep our own copy of the picture; the RenderTexture itself is thrown away
        textures[i] = new sf::Texture(canvas.getTexture());
        textures[i]->setSmooth(true);
        textures[i]->generateMipmap();  // stays smooth when shrunk a lot (captured pieces)
    }
    return true;
}

void PieceArt::unload() {
    for (int i = 0; i < 12; i++) {
        delete textures[i];
        textures[i] = nullptr;
    }
}

void PieceArt::draw(sf::RenderTarget& target, char symbol, sf::Vector2f center, float size) {
    int index = textureIndex(symbol);
    if (index < 0 || textures[index] == nullptr) {
        return;
    }
    sf::Sprite sprite(*textures[index]);
    sprite.setOrigin(TEXTURE_SIZE / 2.0f, TEXTURE_SIZE / 2.0f);
    sprite.setPosition(center);
    float scale = size / DRAW_SIZE;
    sprite.setScale(scale, scale);
    target.draw(sprite);
}
