#include "map_gen.h"
#include "map_layouts.h"

#include <iostream>
#include <vector>

// The generated mazes reuse every convention the game's loaders already
// parse — 228x248 canvas, lanes at 12+8k map pixels, peach dots, black
// background — and draw the walls in the classic arcade outline style,
// measured from the game's own maze image: a 1px line on every wall face
// that borders a corridor, 2px chamfered convex corners, a double-line
// outer border (insets 0 and 3) with gaps at the tunnel mouths, and the
// ghost house stamped pixel-for-pixel from the classic image. Each maze
// gets its own wall color, like the Pac-Man family mazes.
namespace {

constexpr unsigned kCanvasW = 228;
constexpr unsigned kCanvasH = 248;
constexpr int      kLaneOrigin = 12;      // first lane center (MapBox's m_laneOrigin)
constexpr int      kTile       = 8;
constexpr int      kHouseX0    = 84;      // ghost house stamp: the H cells are
constexpr int      kHouseY0    = 96;      // rows 11-15 x cols 9-16 -> this rect
constexpr int      kHouseW     = 56;
constexpr int      kHouseH     = 36;

const sf::Color kPeach(255, 183, 174);    // the dot color the overlays use

sf::Image g_classic;                      // the classic maze (house stamp source)

void fillRect(sf::Image& img, int x0, int y0, int w, int h, sf::Color c) {
    for (int y = y0; y < y0 + h; ++y) {
        if (y < 0 || y >= static_cast<int>(img.getSize().y)) continue;
        for (int x = x0; x < x0 + w; ++x) {
            if (x < 0 || x >= static_cast<int>(img.getSize().x)) continue;
            img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, c);
        }
    }
}

} // namespace

bool MapGen::loadClassic(const std::string& assetDir) {
    std::string base = assetDir;
    if (!base.empty() && base.back() != '/' && base.back() != '\\') base += '/';
    if (!g_classic.loadFromFile(base + "map/map_full_.png")) {
        std::cerr << "[MapGen] Cannot load: " << base << "map/map_full_.png\n";
        return false;
    }
    return true;
}

int MapGen::count() {
    return MapLayouts::COUNT;
}

const char* MapGen::name(int id) {
    if (id < 0 || id >= MapLayouts::COUNT) return "?";
    return MapLayouts::NAME[id];
}

sf::Color MapGen::wallColor(int id) {
    static const sf::Color colors[MapLayouts::COUNT] = {
        sf::Color(255, 120, 130),          // MS. PAC pink
        sf::Color(222, 168, 88),           // CRAZY OTTO amber
        sf::Color(64, 200, 190),           // COOKIE MAN teal
    };
    if (id < 0 || id >= MapLayouts::COUNT) return sf::Color(33, 33, 255);
    return colors[id];
}

bool MapGen::render(int id, sf::Image& maze, sf::Image& food, sf::Image& power) {
    if (id < 0 || id >= MapLayouts::COUNT) return false;
    const sf::Color wall = wallColor(id);

    maze.resize({kCanvasW, kCanvasH}, sf::Color(0, 0, 0));
    food.resize({kCanvasW, kCanvasH}, sf::Color(0, 0, 0, 0));
    power.resize({kCanvasW, kCanvasH}, sf::Color(0, 0, 0, 0));

    // 1. Wall outlines: a 1px line on every wall face that borders a corridor.
    auto isWall = [&](int c, int r) {
        if (r < 0 || r > 28 || c < 0 || c > 26) return false;   // border ring handled below
        const char ch = MapLayouts::GRID[id][r + 1][c + 1];
        return ch == '#' || ch == 'H';
    };
    auto isOpen = [&](int c, int r) {
        if (r < 0 || r > 28 || c < 0 || c > 26) return false;
        const char ch = MapLayouts::GRID[id][r + 1][c + 1];
        return ch == '.' || ch == ' ' || ch == 'o';
    };
    std::vector<char> line(static_cast<size_t>(kCanvasW) * kCanvasH, 0);
    auto mark = [&](int x, int y) {
        if (x >= 0 && y >= 0 && x < static_cast<int>(kCanvasW) && y < static_cast<int>(kCanvasH))
            line[static_cast<size_t>(y) * kCanvasW + x] = 1;
    };
    auto unmark = [&](int x, int y) {
        if (x >= 0 && y >= 0 && x < static_cast<int>(kCanvasW) && y < static_cast<int>(kCanvasH))
            line[static_cast<size_t>(y) * kCanvasW + x] = 0;
    };
    for (int r = 0; r <= 28; ++r) {
        for (int c = 0; c <= 26; ++c) {
            if (!isWall(c, r)) continue;
            const int x0 = kLaneOrigin + kTile * c - 4;
            const int y0 = kLaneOrigin + kTile * r - 4;
            const int x1 = x0 + 7, y1 = y0 + 7;
            if (isOpen(c, r - 1)) for (int x = x0; x <= x1; ++x) mark(x, y0);
            if (isOpen(c, r + 1)) for (int x = x0; x <= x1; ++x) mark(x, y1);
            if (isOpen(c - 1, r)) for (int y = y0; y <= y1; ++y) mark(x0, y);
            if (isOpen(c + 1, r)) for (int y = y0; y <= y1; ++y) mark(x1, y);
            // 2px chamfers at convex corners (measured from the classic image)
            if (isOpen(c, r - 1) && isOpen(c - 1, r)) {
                unmark(x0, y0); unmark(x0 + 1, y0); unmark(x0, y0 + 1);
                mark(x0 + 1, y0 + 1);
            }
            if (isOpen(c, r - 1) && isOpen(c + 1, r)) {
                unmark(x1, y0); unmark(x1 - 1, y0); unmark(x1, y0 + 1);
                mark(x1 - 1, y0 + 1);
            }
            if (isOpen(c, r + 1) && isOpen(c - 1, r)) {
                unmark(x0, y1); unmark(x0 + 1, y1); unmark(x0, y1 - 1);
                mark(x0 + 1, y1 - 1);
            }
            if (isOpen(c, r + 1) && isOpen(c + 1, r)) {
                unmark(x1, y1); unmark(x1 - 1, y1); unmark(x1, y1 - 1);
                mark(x1 - 1, y1 - 1);
            }
        }
    }

    // 2. Outer border: double line (insets 0 and 3), chamfered corners,
    //    gaps at the tunnel mouths (row 13 = y 112..119).
    const int mouth0 = kLaneOrigin + kTile * 13 - 4;      // 112
    const int mouth1 = kLaneOrigin + kTile * 13 + 3;      // 119
    for (int inset = 0; inset <= 3; inset += 3) {
        const int a = inset, b = static_cast<int>(kCanvasW) - 1 - inset;
        const int t = inset, btm = static_cast<int>(kCanvasH) - 1 - inset;
        for (int x = a + 2; x <= b - 2; ++x) { mark(x, t); mark(x, btm); }
        for (int y = t + 2; y <= btm - 2; ++y) {
            if (y < mouth0 || y > mouth1) { mark(a, y); mark(b, y); }
        }
        mark(a + 1, t + 1); mark(b - 1, t + 1);           // corner chamfers
        mark(a + 1, btm - 1); mark(b - 1, btm - 1);
    }
    for (int x = 0; x < 8; ++x) {                         // tunnel mouth boundaries
        mark(x, mouth0 - 1); mark(x, mouth1 + 1);
        mark(static_cast<int>(kCanvasW) - 4 + x, mouth0 - 1);   // right border cell: 4px wide
        mark(static_cast<int>(kCanvasW) - 4 + x, mouth1 + 1);
    }

    // 3. Paint the outlines.
    for (unsigned y = 0; y < kCanvasH; ++y)
        for (unsigned x = 0; x < kCanvasW; ++x)
            if (line[y * kCanvasW + x]) maze.setPixel({x, y}, wall);

    // 4. The ghost house, stamped pixel-for-pixel from the classic image so
    //    the ghost AI's scripted house paths stay valid on every map.
    for (int y = 0; y < kHouseH; ++y)
        for (int x = 0; x < kHouseW; ++x)
            maze.setPixel({static_cast<unsigned>(kHouseX0 + x), static_cast<unsigned>(kHouseY0 + y)},
                          g_classic.getPixel({static_cast<unsigned>(kHouseX0 + x),
                                              static_cast<unsigned>(kHouseY0 + y)}));

    // 5. Dots and pellets, in the classic peach.
    for (int r = 0; r <= 28; ++r) {
        for (int c = 0; c <= 26; ++c) {
            const char ch = MapLayouts::GRID[id][r + 1][c + 1];
            const int x0 = kLaneOrigin + kTile * c - 4;
            const int y0 = kLaneOrigin + kTile * r - 4;
            if (ch == '.')          fillRect(food, x0 + 3, y0 + 3, 2, 2, kPeach);
            else if (ch == 'o')     fillRect(power, x0, y0, kTile, kTile, kPeach);
        }
    }
    return true;
}

int MapGen::layoutForLevel(int level) {
    if (level <= 1) return -1;                          // level 1: the classic file
    return (level - 2) % MapLayouts::COUNT;             // then the rotation repeats
}

const char* MapGen::nameForLevel(int level) {
    const int id = layoutForLevel(level);
    return id < 0 ? "CLASSIC" : name(id);
}
