// map_check — headless proof (like nav_check / motion_check) that the three
// generated mazes are valid before anything is painted. Pure logic, no SFML:
// it includes map_layouts.h and mirrors exactly what map_gen.cpp paints.
//
// Checks, per layout:
//   1. shape: 31 rows x 29 chars, known charset
//   2. forced skeleton: border, tunnel row, house zone, exit lane, spawn row
//   3. lane graph: every corridor reachable from Pac-Man's spawn (BFS with
//      the tunnel wrap), no dead ends
//   4. pellets: exactly 4, mirrored, sitting on open corridor cells
//   5. painting geometry (the outline renderer): recomputes the wall-line
//      pixels (face lines, chamfers, border, tunnel-mouth boundaries) and
//      proves that Pac-Man's 6px hitbox at every lane center — and every
//      dot/pellet rect — stays clear of the painted lines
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

char at(int id, int c, int r) {
    return MapLayouts::GRID[id][r + 1][c + 1];
}

bool isOpen(char ch) { return ch == ' ' || ch == '.' || ch == 'o'; }
bool isWallCh(char ch) { return ch == '#' || ch == 'H'; }

} // namespace

int main() {
    expect(MapLayouts::COUNT == 3, "three layouts shipped");
    expect(std::string(MapLayouts::NAME[0]) == "MS. PAC" &&
           std::string(MapLayouts::NAME[1]) == "CRAZY OTTO" &&
           std::string(MapLayouts::NAME[2]) == "COOKIE MAN", "layout names");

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

        // 5. painting geometry: recompute the wall-line pixels exactly like
        //    map_gen.cpp, then prove the hitbox and the dots stay clear.
        auto inCanvas = [](int x, int y) { return x >= 0 && y >= 0 && x < kCanvasW && y < kCanvasH; };
        std::set<std::pair<int, int>> lines;
        auto mark = [&](int x, int y) { if (inCanvas(x, y)) lines.insert({x, y}); };
        auto unmark = [&](int x, int y) { lines.erase({x, y}); };
        auto openAt = [&](int c, int r) {
            if (r < 0 || r > 28 || c < 0 || c > 26) return false;
            return isOpen(at(id, c, r));
        };
        auto wallAt = [&](int c, int r) {
            if (r < 0 || r > 28 || c < 0 || c > 26) return false;
            return isWallCh(at(id, c, r));
        };
        for (int r = 0; r <= 28; ++r) {
            for (int c = 0; c <= 26; ++c) {
                if (!wallAt(c, r)) continue;
                const int x0 = kOrigin + kTile * c - 4, y0 = kOrigin + kTile * r - 4;
                const int x1 = x0 + 7, y1 = y0 + 7;
                if (openAt(c, r - 1)) for (int x = x0; x <= x1; ++x) mark(x, y0);
                if (openAt(c, r + 1)) for (int x = x0; x <= x1; ++x) mark(x, y1);
                if (openAt(c - 1, r)) for (int y = y0; y <= y1; ++y) mark(x0, y);
                if (openAt(c + 1, r)) for (int y = y0; y <= y1; ++y) mark(x1, y);
                if (openAt(c, r - 1) && openAt(c - 1, r)) {           // 2px chamfers
                    unmark(x0, y0); unmark(x0 + 1, y0); unmark(x0, y0 + 1);
                    mark(x0 + 1, y0 + 1);
                }
                if (openAt(c, r - 1) && openAt(c + 1, r)) {
                    unmark(x1, y0); unmark(x1 - 1, y0); unmark(x1, y0 + 1);
                    mark(x1 - 1, y0 + 1);
                }
                if (openAt(c, r + 1) && openAt(c - 1, r)) {
                    unmark(x0, y1); unmark(x0 + 1, y1); unmark(x0, y1 - 1);
                    mark(x0 + 1, y1 - 1);
                }
                if (openAt(c, r + 1) && openAt(c + 1, r)) {
                    unmark(x1, y1); unmark(x1 - 1, y1); unmark(x1, y1 - 1);
                    mark(x1 - 1, y1 - 1);
                }
            }
        }
        const int mouth0 = kOrigin + kTile * 13 - 4, mouth1 = kOrigin + kTile * 13 + 3;
        for (int inset = 0; inset <= 3; inset += 3) {         // the outer border
            const int a = inset, b = kCanvasW - 1 - inset;
            const int t = inset, btm = kCanvasH - 1 - inset;
            for (int x = a + 2; x <= b - 2; ++x) { mark(x, t); mark(x, btm); }
            for (int y = t + 2; y <= btm - 2; ++y)
                if (y < mouth0 || y > mouth1) { mark(a, y); mark(b, y); }
            mark(a + 1, t + 1); mark(b - 1, t + 1);
            mark(a + 1, btm - 1); mark(b - 1, btm - 1);
        }
        for (int x = 0; x < 8; ++x) {                         // tunnel mouth boundaries
            mark(x, mouth0 - 1); mark(x, mouth1 + 1);
            mark(kCanvasW - 4 + x, mouth0 - 1);   // right border cell: 4px wide
            mark(kCanvasW - 4 + x, mouth1 + 1);
        }
        // the house stamp overwrites anything painted under it
        for (int y = kHouseY0; y < kHouseY0 + kHouseH; ++y)
            for (int x = kHouseX0; x < kHouseX0 + kHouseW; ++x)
                lines.erase({x, y});
        // hitbox safety: the 6px hitbox at every lane center must be clear,
        // and dots/pellets must not sit under a line
        bool geo = true;
        for (int r = 0; r <= 28 && geo; ++r) {
            for (int c = 0; c <= 26 && geo; ++c) {
                if (!isOpen(at(id, c, r))) continue;
                const int lx = kOrigin + kTile * c, ly = kOrigin + kTile * r;
                for (int y = ly - 3; y <= ly + 3 && geo; ++y)
                    for (int x = lx - 3; x <= lx + 3 && geo; ++x)
                        if (lines.count({x, y})) { geo = false;
                            std::printf("      hitbox clash c=%d r=%d lane=(%d,%d) px=(%d,%d)\n", c, r, lx, ly, x, y); }
                const char ch = at(id, c, r);
                if (ch == '.' || ch == 'o') {           // dots and pellets only
                    const int d0 = (ch == '.') ? 3 : 0, d1 = (ch == '.') ? 5 : 8;
                    for (int y = ly - 4 + d0; y < ly - 4 + d1 && geo; ++y)
                        for (int x = lx - 4 + d0; x < lx - 4 + d1 && geo; ++x)
                            if (lines.count({x, y})) { geo = false;
                                std::printf("      dot clash c=%d r=%d px=(%d,%d)\n", c, r, x, y); }
                }
            }
        }
        expect(geo, "painting geometry: hitbox and dots clear of every painted line");

        // 6. dot count
        int dots = 0;
        for (int r = 0; r <= 28; ++r)
            for (int c = 0; c <= 26; ++c)
                if (at(id, c, r) == '.') ++dots;
        expect(dots >= 170 && dots <= 260, "dot count in the classic arcade range");
    }

    if (failures == 0) {
        std::printf("MAP CHECK PASSED\n");
        return 0;
    }
    std::printf("MAP CHECK FAILED (%d)\n", failures);
    return 1;
}
