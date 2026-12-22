// map_check — headless proof (like nav_check / motion_check) that the three
// generated mazes are valid before anything is painted. Pure logic, no SFML:
// it includes map_layouts.h and simulates exactly what map_gen.cpp paints.
//
// Checks, per layout:
//   1. shape: 31 rows x 29 chars, known charset
//   2. forced skeleton: border, tunnel row, house zone, exit lane, spawn row
//   3. lane graph: every corridor reachable from Pac-Man's spawn (BFS with
//      the tunnel wrap), no dead ends
//   4. pellets: exactly 4, mirrored, sitting on open corridor cells
//   5. painting geometry: no wall tile rect overlaps a dot/pellet rect, every
//      dot/pellet stays inside the canvas, the house stamp rect covers the H
//      cells and nothing else painted
//   6. dot count in the classic arcade range
#include "../core/lib/header/map_layouts.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr int kW = 29;                    // chars per row (c = -1..27)
constexpr int kRows = 31;                 // rows (r = -1..29)
constexpr int kOrigin = 12;               // lane centers at 12 + 8k map pixels
constexpr int kTile = 8;
constexpr int kCanvasW = 228;
constexpr int kCanvasH = 248;
constexpr int kHouseX0 = 84;              // H cells (rows 11-15, cols 9-16) map to
constexpr int kHouseY0 = 96;              // this pixel rect in map_gen.cpp
constexpr int kHouseW = 56;
constexpr int kHouseH = 36;

int failures = 0;

void expect(bool ok, const char* what) {
    if (!ok) {
        std::printf("   FAIL: %s\n", what);
        ++failures;
    }
}

struct Rect { int x0, y0, x1, y1; };      // inclusive-exclusive pixel rect

Rect cellRect(int c, int r) {
    return {kOrigin + kTile * c - 4, kOrigin + kTile * r - 4,
            kOrigin + kTile * c + 4, kOrigin + kTile * r + 4};
}

bool overlap(const Rect& a, const Rect& b) {
    return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1;
}

bool insideCanvas(const Rect& r) {
    return r.x0 >= 0 && r.y0 >= 0 && r.x1 <= kCanvasW && r.y1 <= kCanvasH;
}

char at(int id, int c, int r) {
    return MapLayouts::GRID[id][r + 1][c + 1];
}

bool isOpen(char ch) { return ch == ' ' || ch == '.' || ch == 'o'; }

} // namespace

int main() {
    expect(MapLayouts::COUNT == 3, "three layouts shipped");
    expect(std::string(MapLayouts::NAME[0]) == "HEART" &&
           std::string(MapLayouts::NAME[1]) == "TWIN TOWERS" &&
           std::string(MapLayouts::NAME[2]) == "SPIRAL", "layout names");

    for (int id = 0; id < MapLayouts::COUNT; ++id) {
        std::printf("--- %s\n", MapLayouts::NAME[id]);

        // 1. shape + charset
        bool shape = true;
        for (int r = 0; r < kRows; ++r) {
            const std::string row = MapLayouts::GRID[id][r];
            shape = shape && row.size() == static_cast<size_t>(kW);
            for (char ch : row)
                shape = shape && (ch == '#' || ch == ' ' || ch == '.' || ch == 'o' || ch == 'H');
        }
        expect(shape, "31 rows x 29 chars, known charset");

        // 2. forced skeleton (the ghost logic is hardcoded around these)
        bool border = true;
        for (int c = -1; c <= 27; ++c)
            border = border && at(id, c, -1) == '#' && at(id, c, 29) == '#';
        for (int r = -1; r <= 29; ++r)
            if (r != 13)                                // row 13 is the tunnel: mouths open
                border = border && at(id, -1, r) == '#' && at(id, 27, r) == '#';
        expect(border, "border ring solid, tunnel mouths open");
        bool house = true;
        for (int r = 11; r <= 15; ++r)
            for (int c = 9; c <= 16; ++c)
                house = house && at(id, c, r) == 'H';
        expect(house, "house zone rows 11-15 x cols 9-16 all H");
        bool lane = true;
        for (int c = 11; c <= 16; ++c) lane = lane && isOpen(at(id, c, 10));   // ghost exit lane
        for (int c = 9; c <= 18; ++c) lane = lane && isOpen(at(id, c, 22));    // spawn row
        lane = lane && isOpen(at(id, 12, 22)) && isOpen(at(id, 13, 22));       // spawn cells
        for (int c = 0; c <= 8; ++c)  lane = lane && isOpen(at(id, c, 13));    // tunnel lanes
        for (int c = 17; c <= 26; ++c) lane = lane && isOpen(at(id, c, 13));
        expect(lane, "exit lane, spawn row, tunnel lanes open");

        // 3. lane graph: reachability + no dead ends
        std::set<std::pair<int, int>> cells;
        for (int r = 0; r <= 28; ++r)
            for (int c = 0; c <= 26; ++c)
                if (isOpen(at(id, c, r))) cells.insert({c, r});
        auto adjacent = [&](std::pair<int, int> p) {
            std::vector<std::pair<int, int>> out;
            const int dc[4] = {1, -1, 0, 0}, dr[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) {
                std::pair<int, int> n{p.first + dc[k], p.second + dr[k]};
                if (cells.count(n)) out.push_back(n);
            }
            if (p.second == 13) {                       // the tunnel wrap
                if (p.first == 0 && cells.count({26, 13})) out.push_back({26, 13});
                if (p.first == 26 && cells.count({0, 13})) out.push_back({0, 13});
            }
            return out;
        };
        std::set<std::pair<int, int>> seen;
        std::vector<std::pair<int, int>> stack{{13, 22}};
        expect(cells.count({13, 22}) == 1, "spawn cell open");
        while (!stack.empty()) {
            auto cur = stack.back();
            stack.pop_back();
            if (!seen.insert(cur).second) continue;
            for (auto n : adjacent(cur)) stack.push_back(n);
        }
        expect(seen.size() == cells.size(), "every corridor reachable from the spawn");
        int deadEnds = 0;
        for (auto& p : cells)
            if (adjacent(p).size() == 1) ++deadEnds;
        expect(deadEnds == 0, "no dead ends");

        // 4. pellets
        std::vector<std::pair<int, int>> pellets;
        for (int r = 0; r <= 28; ++r)
            for (int c = 0; c <= 26; ++c)
                if (at(id, c, r) == 'o') pellets.push_back({c, r});
        expect(pellets.size() == 4, "exactly 4 power pellets");
        for (auto& p : pellets)
            expect(cells.count({26 - p.first, p.second}) == 1, "pellet mirrored on an open cell");

        // 5. painting geometry (what map_gen.cpp will draw)
        std::vector<Rect> walls;
        bool geo = true;
        int dots = 0;
        for (int r = -1; r <= 29; ++r) {
            for (int c = -1; c <= 27; ++c) {
                const char ch = at(id, c, r);
                const Rect rect = cellRect(c, r);
                if (ch == '#') {
                    // border tiles reach 4 px past the canvas; map_gen clips them,
                    // so a wall tile only needs to touch the canvas
                    geo = geo && rect.x1 > 0 && rect.y1 > 0 && rect.x0 < kCanvasW && rect.y0 < kCanvasH;
                    walls.push_back(rect);
                } else if (ch == '.') {
                    Rect d{rect.x0 + 3, rect.y0 + 3, rect.x0 + 5, rect.y0 + 5};
                    geo = geo && insideCanvas(d);
                    ++dots;
                } else if (ch == 'o') {
                    geo = geo && insideCanvas(rect);
                }
            }
        }
        for (const Rect& w : walls) {
            for (int r = -1; r <= 29 && geo; ++r)
                for (int c = -1; c <= 27 && geo; ++c) {
                    const char ch = at(id, c, r);
                    if (ch != '.' && ch != 'o') continue;
                    Rect d = (ch == '.') ? Rect{cellRect(c, r).x0 + 3, cellRect(c, r).y0 + 3,
                                                cellRect(c, r).x0 + 5, cellRect(c, r).y0 + 5}
                                         : cellRect(c, r);
                    geo = geo && !overlap(w, d);    // a wall tile never covers a dot or pellet
                }
        }
        Rect houseStamp{kHouseX0, kHouseY0, kHouseX0 + kHouseW, kHouseY0 + kHouseH};
        for (int r = -1; r <= 29 && geo; ++r)
            for (int c = -1; c <= 27 && geo; ++c) {
                const Rect rect = cellRect(c, r);
                const bool inHouse = overlap(rect, houseStamp);
                const bool isH = (r >= 11 && r <= 15 && c >= 9 && c <= 16);
                geo = geo && (inHouse == isH);      // the stamp covers exactly the H cells
            }
        expect(geo, "painting geometry: walls/dots/pellets/house stamp consistent");

        // 6. dot count
        expect(dots >= 170 && dots <= 260, "dot count in the classic arcade range");
    }

    if (failures == 0) {
        std::printf("MAP CHECK PASSED\n");
        return 0;
    }
    std::printf("MAP CHECK FAILED (%d)\n", failures);
    return 1;
}
