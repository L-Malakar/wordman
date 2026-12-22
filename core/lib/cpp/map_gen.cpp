#include "map_gen.h"
#include "map_layouts.h"

#include <iostream>

// The generated mazes reuse every convention the classic image established:
// 228x248 canvas, lanes at 12 + 8k map pixels (the same origin/tile MapBox
// snaps to), walls (33,33,255), dots and pellets (255,183,174), black
// background. Nothing here invents new formats — it paints the formats the
// existing loaders already parse.
namespace {

constexpr unsigned kCanvasW = 228;
constexpr unsigned kCanvasH = 248;
constexpr int      kLaneOrigin = 12;      // first lane center (MapBox's m_laneOrigin)
constexpr int      kTile       = 8;       // distance between lane centers
constexpr int      kHouseX0    = 84;      // ghost house stamp: the H cells are
constexpr int      kHouseY0    = 96;      // rows 11-15 x cols 9-16 -> this rect
constexpr int      kHouseW     = 56;
constexpr int      kHouseH     = 36;

sf::Image g_classic;                     // the classic maze (house stamp source)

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

bool MapGen::render(int id, sf::Image& maze, sf::Image& food, sf::Image& power) {
    if (id < 0 || id >= MapLayouts::COUNT) return false;

    const sf::Color black(0, 0, 0, 255);
    const sf::Color wall(33, 33, 255);        // the maze blue (Map + MapBox parse it)
    const sf::Color dot(255, 183, 174);       // the peach the overlays use
    maze.resize({kCanvasW, kCanvasH}, black);
    food.resize({kCanvasW, kCanvasH}, sf::Color(0, 0, 0, 0));
    power.resize({kCanvasW, kCanvasH}, sf::Color(0, 0, 0, 0));

    for (int r = -1; r <= 29; ++r) {
        for (int c = -1; c <= 27; ++c) {
            const char ch = MapLayouts::GRID[id][r + 1][c + 1];
            if (ch == 'H') continue;                    // stamped from the classic image below
            const int x0 = kLaneOrigin + kTile * c - 4; // cell rect, centered on the lane
            const int y0 = kLaneOrigin + kTile * r - 4;
            if (ch == '#') {
                fillRect(maze, x0, y0, kTile, kTile, wall);
            } else if (ch == '.') {
                fillRect(food, x0 + 3, y0 + 3, 2, 2, dot);   // 2x2 centered on the lane
            } else if (ch == 'o') {
                fillRect(power, x0, y0, kTile, kTile, dot);  // 8x8 like the classic pellets
            }
        }
    }

    // The ghost house is not part of the layout art: stamp it pixel-for-pixel
    // from the classic maze so its walls, pink door and interior (and thus the
    // ghost AI's scripted house paths) are identical on every map.
    for (int y = 0; y < kHouseH; ++y)
        for (int x = 0; x < kHouseW; ++x)
            maze.setPixel({static_cast<unsigned>(kHouseX0 + x), static_cast<unsigned>(kHouseY0 + y)},
                          g_classic.getPixel({static_cast<unsigned>(kHouseX0 + x),
                                              static_cast<unsigned>(kHouseY0 + y)}));
    return true;
}

int MapGen::count() {
    return MapLayouts::COUNT;
}

const char* MapGen::name(int id) {
    if (id < 0 || id >= MapLayouts::COUNT) return "?";
    return MapLayouts::NAME[id];
}

int MapGen::layoutForLevel(int level) {
    if (level <= 1) return -1;                          // level 1: the classic file
    return (level - 2) % MapLayouts::COUNT;             // then the rotation repeats
}

const char* MapGen::nameForLevel(int level) {
    const int id = layoutForLevel(level);
    return id < 0 ? "CLASSIC" : name(id);
}
