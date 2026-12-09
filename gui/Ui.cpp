#include "Ui.h"
#include "Platform.h"

#include <algorithm>
#include <cmath>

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
