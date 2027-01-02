// Headless checks for the Wordman menu navigation (Panel::keyDir, ui_panel.cpp).
// Pure geometry - no SFML needed, mirrors scripts/motion_check.cpp. The
// selection rule below is kept line-identical to the one in ui_panel.cpp so
// this check cannot drift from the shipped behaviour (the source guard
// verifies that both files carry the same cone test).
//
// The layouts are the exact button centres/sizes that menus.cpp builds.
//
//   compile:  g++ -std=c++17 -Wall -Wextra -o nav_check nav_check.cpp
//   run:      ./nav_check          (exit 0 = all checks passed)

#include <cmath>
#include <cstdio>
#include <queue>
#include <set>
#include <vector>

static int g_fail = 0;
#define CHECK(cond, msg)                                                     \
    do {                                                                     \
        if (cond) printf("PASS  %s\n", (msg));                               \
        else { printf("FAIL  %s\n", (msg)); ++g_fail; }                      \
    } while (0)

struct Btn { int id; float x, y, w, h; };   // centre + size, as addButton takes them

// The shipped rule (mirror of Panel::keyDir): a candidate must lie inside a
// 45-degree cone around the pressed direction (|sideways| <= |forward|), and
// the nearest one wins. Inside the cone every hop strictly shortens the
// distance to any target, so no button can be orphaned by the layout.
static int pickNew(const std::vector<Btn>& bs, int focusId, int dx, int dy) {
    const Btn* cur = nullptr;
    for (const Btn& b : bs) if (b.id == focusId) cur = &b;
    if (!cur) return -1;
    int best = -1; float bestDist = 0.f;
    for (const Btn& b : bs) {
        if (b.id == focusId) continue;
        const float ddx = b.x - cur->x, ddy = b.y - cur->y;
        const float along = ddx * dx + ddy * dy;
        if (along <= 1.f) continue;                   // must actually lie that way
        const float perp = std::fabs(ddx * dy) + std::fabs(ddy * dx);
        if (perp > along) continue;                   // outside the 45-degree cone
        const float dist = ddx * ddx + ddy * ddy;     // inside the cone: the nearest wins
        if (best < 0 || dist < bestDist) { best = b.id; bestDist = dist; }
    }
    return best;
}

// The rule v0.1.4 originally shipped (alignment score, nearest tie-break) -
// kept only as the diagnosis that motivates the cone rule.
static int pickOld(const std::vector<Btn>& bs, int focusId, int dx, int dy) {
    const Btn* cur = nullptr;
    for (const Btn& b : bs) if (b.id == focusId) cur = &b;
    if (!cur) return -1;
    int best = -1; float bestScore = 0.f, bestDist = 0.f;
    for (const Btn& b : bs) {
        if (b.id == focusId) continue;
        const float ddx = b.x - cur->x, ddy = b.y - cur->y;
        const float along = ddx * dx + ddy * dy;
        if (along <= 1.f) continue;
        const float perp = std::fabs(ddx * dy) + std::fabs(ddy * dx);
        const float score = along - 2.f * perp;
        const float dist = ddx * ddx + ddy * ddy;
        if (best < 0 || score > bestScore + 1e-4f ||
            (score > bestScore - 1e-4f && dist < bestDist)) {
            best = b.id; bestScore = score; bestDist = dist;
        }
    }
    return best;
}

// The no-focus entry: the highlight comes in from the edge you pressed
// toward (Down lands on the topmost button, Right on the leftmost, ...).
static int pickEntry(const std::vector<Btn>& bs, int dx, int dy) {
    const Btn* best = &bs.front();
    float bx = best->x, by = best->y;
    for (const Btn& b : bs) {
        const bool better = (dy > 0 && b.y < by) || (dy < 0 && b.y > by) ||
                            (dy == 0 && dx > 0 && b.x < bx) ||
                            (dy == 0 && dx < 0 && b.x > bx);
        if (better) { best = &b; bx = b.x; by = b.y; }
    }
    return best->id;
}

// Every button reachable from every other using arrows only (no Tab).
static std::set<int> reach(const std::vector<Btn>& bs, int start) {
    std::set<int> seen = { start };
    std::queue<int> q({ start });
    static const int dirs[4][2] = { {0, -1}, {0, 1}, {-1, 0}, {1, 0} };
    while (!q.empty()) {
        const int cur = q.front(); q.pop();
        for (const auto& d : dirs) {
            const int n = pickNew(bs, cur, d[0], d[1]);
            if (n > 0 && seen.insert(n).second) q.push(n);
        }
    }
    return seen;
}

static bool fullyReachable(const std::vector<Btn>& bs, const char* name) {
    bool ok = true;
    for (const Btn& from : bs) {
        const std::set<int> seen = reach(bs, from.id);
        for (const Btn& to : bs) {
            if (seen.count(to.id) == 0) {
                printf("      unreachable: %s  %d -> %d\n", name, from.id, to.id);
                ok = false;
            }
        }
    }
    return ok;
}

// Old-rule diagnosis: which (from, to) pairs the alignment score orphans.
static std::set<int> reachOld(const std::vector<Btn>& bs, int start) {
    std::set<int> seen = { start };
    std::queue<int> q({ start });
    static const int dirs[4][2] = { {0, -1}, {0, 1}, {-1, 0}, {1, 0} };
    while (!q.empty()) {
        const int cur = q.front(); q.pop();
        for (const auto& d : dirs) {
            const int n = pickOld(bs, cur, d[0], d[1]);
            if (n > 0 && seen.insert(n).second) q.push(n);
        }
    }
    return seen;
}

int main() {
    const std::vector<Btn> title = {
        {1, 28, 256, 52, 14}, {2, 112, 256, 52, 14}, {3, 196, 256, 52, 14},
        {4, 204, -16, 24, 12}, {5, 176, -16, 24, 12},
        {6, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner (top-left person icon)
    };
    const std::vector<Btn> pause = {                // v0.1.6: the settings' sound row (speaker
                                                    // glyph left, bar centered, percentage right)
                                                    // heads the column, and KEY BINDS + QUIT
                                                    // joined it for quick access; the sound row
                                                    // wears the column's own 116px width now
        {1, 112, 98, 116, 16}, {2, 112, 122, 116, 16}, {3, 112, 146, 116, 16},
        {4, 112, 170, 116, 16}, {5, 112, 194, 116, 16}, {6, 112, 218, 116, 16},
        {7, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> death = {
        {1, 112, 178, 116, 16}, {2, 112, 200, 116, 16}, {3, 112, 222, 116, 16},
        {4, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> pass = {
        {1, 112, 172, 116, 16}, {2, 112, 196, 116, 16}, {3, 112, 220, 116, 16},
        {4, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> mode = {
        {1, 112, 95, 128, 18}, {2, 112, 137, 128, 18},
        {3, 112, 179, 128, 18}, {4, 112, 214, 64, 14},
        {5, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> slot = {                 // word slot, finished
        {1, 60, 196, 104, 16}, {2, 160, 196, 64, 16}, {3, 112, 222, 64, 14},
    };
    const std::vector<Btn> confirm = {
        {1, 152, 150, 72, 18}, {2, 72, 150, 72, 18},
    };
    const std::vector<Btn> unwarn = {
        {1, 152, 186, 72, 18}, {2, 72, 186, 72, 18},
    };
    const std::vector<Btn> settings = {             // v0.1.6: the sound row is a full-width
                                                    // icon button again (speaker glyph at the
                                                    // LEFT edge, volume bar centered, percentage
                                                    // right) - the page is one centered column
                                                    // (installed build: UNINSTALL sits between
                                                    // RESET SCORES and BACK)
        {1, 112, 92, 152, 16}, {2, 112, 114, 152, 16}, {3, 112, 146, 152, 16},
        {4, 112, 164, 152, 16}, {5, 112, 182, 152, 16}, {6, 112, 200, 152, 16},
        {7, 112, 218, 64, 14},
        {8, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> about = {                // v0.1.6: HELP joined BACK on the
                                                    // bottom line - six full-width
                                                    // rows, then the half-width pair
        {1, 112, 114, 116, 16}, {2, 112, 134, 116, 16}, {3, 112, 154, 116, 16},
        {4, 112, 174, 116, 16}, {5, 112, 194, 116, 16}, {6, 112, 214, 116, 16},
        {7, 82, 234, 56, 16}, {8, 142, 234, 56, 16},
        {9, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> info = {                 // v0.1.6: HELP (F1 icon) + BACK
        {1, 82, 242, 56, 14}, {2, 142, 242, 56, 14},
        {3, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> scores = {               // v0.1.7: PROFILE joined BACK on the
                                                    // bottom line (the INFO pair's shape):
                                                    // three trash icons, RESET ALL, the pair
        {1, 186, 86, 18, 14}, {2, 186, 116, 18, 14}, {3, 186, 146, 18, 14},
        {4, 112, 180, 116, 16}, {5, 82, 206, 56, 14}, {6, 142, 206, 56, 14},
        {7, 12, 8, 24, 14},                             // v0.1.7: the PROFILE corner
    };
    const std::vector<Btn> profile = {              // v0.1.7: the career page - SHARE | BACK on
                                                    // the bottom line + the corner person icon;
                                                    // SHARE hands the whole card (repo link
                                                    // included) to the clipboard
        {1, 82, 208, 56, 14}, {2, 142, 208, 56, 14},
        {3, 12, 8, 24, 14},
    };
    std::vector<Btn> binds;                         // 10 binds + reset icons + 2 wide buttons
    for (int i = 0; i < 10; ++i)
        binds.push_back({ i + 1, (i % 2 == 0) ? 51.f : 163.f, 82.5f + 18.f * (i / 2), 90.f, 13.f });
    for (int i = 0; i < 10; ++i)
        binds.push_back({ i + 11, (i % 2 == 0) ? 104.f : 216.f, 76.f + 18.f * (i / 2), 12.f, 13.f });
    binds.push_back({ 21, 112, 179, 120, 14 });     // RESET DEFAULTS
    binds.push_back({ 22, 112, 209, 64, 14 });      // BACK
    binds.push_back({ 23, 12, 8, 24, 14 });         // v0.1.7: the PROFILE corner

    // 1. the shipped rule: every button reachable from every other, on every screen
    CHECK(fullyReachable(title, "TITLE"), "TITLE: arrows reach every button");
    CHECK(fullyReachable(pause, "PAUSE"), "PAUSE: arrows reach every button");
    CHECK(fullyReachable(death, "DEATH"), "DEATH: arrows reach every button");
    CHECK(fullyReachable(pass, "PASS"), "PASS: arrows reach every button");
    CHECK(fullyReachable(mode, "MODE SELECT"), "MODE SELECT: arrows reach every button");
    CHECK(fullyReachable(slot, "WORD SLOT"), "WORD SLOT: arrows reach every button");
    CHECK(fullyReachable(confirm, "CONFIRM"), "CONFIRM: arrows reach every button");
    CHECK(fullyReachable(unwarn, "UNINSTALL WARNING"), "UNINSTALL WARNING: arrows reach every button");
    CHECK(fullyReachable(settings, "SETTINGS"), "SETTINGS: arrows reach every button");
    CHECK(fullyReachable(about, "ABOUT"), "ABOUT: arrows reach every button");
    CHECK(fullyReachable(info, "INFO"), "INFO: arrows reach every button");
    CHECK(fullyReachable(scores, "SCORES"), "SCORES: arrows reach every button (incl. PROFILE)");
    CHECK(fullyReachable(profile, "PROFILE"), "PROFILE: arrows reach every button");
    CHECK(fullyReachable(binds, "KEY BINDS"), "KEY BINDS: arrows reach every button (incl. RESET DEFAULTS)");

    // 2. directional sanity
    CHECK(pickNew(binds, 1, 0, 1) == 3, "KEY BINDS: Down keeps the left column (row1 -> row2)");
    CHECK(pickNew(binds, 3, 0, -1) == 1, "KEY BINDS: Up keeps the left column (row2 -> row1)");
    CHECK(pickNew(binds, 1, 1, 0) == 11, "KEY BINDS: Right crosses the reset icon first (nearest)");
    CHECK(pickNew(binds, 11, 1, 0) == 2, "KEY BINDS: Right again lands in the right column");
    CHECK(pickNew(binds, 22, 0, -1) == 21, "KEY BINDS: Up from BACK lands on RESET DEFAULTS");
    CHECK(pickNew(binds, 21, 0, 1) == 22, "KEY BINDS: Down from RESET DEFAULTS lands on BACK");
    CHECK(pickNew(binds, 1, 0, -1) == 23, "KEY BINDS: Up from the top row lands on the PROFILE corner");
    CHECK(pickEntry(binds, 0, 1) == 23, "KEY BINDS: fresh Down enters on the PROFILE corner (topmost)");
    CHECK(pickEntry(title, 1, 0) == 6, "TITLE: fresh Right enters on the PROFILE corner (leftmost)");
    CHECK(pickNew(slot, 1, 1, 0) == 3 && pickNew(slot, 3, 1, 0) == 2,
          "WORD SLOT: Right walks SPIN AGAIN -> BACK -> PLAY (no orphan)");
    CHECK(pickNew(confirm, 2, 1, 0) == 1, "CONFIRM: Right goes straight across to CANCEL");
    CHECK(pickNew(unwarn, 2, 1, 0) == 1, "UNINSTALL: Right goes straight across to CANCEL");
    CHECK(pickNew(settings, 2, 0, 1) == 3, "SETTINGS: Down walks the single column");
    CHECK(pickNew(settings, 1, 0, 1) == 2, "SETTINGS: Down from the sound row lands on FULLSCREEN");
    CHECK(pickNew(settings, 2, 0, -1) == 1, "SETTINGS: Up from FULLSCREEN returns to the sound row");
    CHECK(pickEntry(settings, 0, 1) == 8, "SETTINGS: fresh Down enters on the PROFILE corner (topmost)");
    CHECK(pickNew(pause, 1, 0, 1) == 2, "PAUSE: Down from the sound row lands on RESUME");
    CHECK(pickNew(pause, 2, 0, -1) == 1, "PAUSE: Up from RESUME returns to the sound row");
    CHECK(pickEntry(pause, 0, 1) == 7, "PAUSE: fresh Down enters on the PROFILE corner (topmost)");
    CHECK(pickNew(pause, 5, 0, 1) == 6, "PAUSE: Down from MENU lands on QUIT (the last row)");
    CHECK(pickNew(title, 1, 1, 0) == 2, "TITLE: Right goes to INFO");
    CHECK(pickNew(info, 1, 1, 0) == 2, "INFO: Right goes from HELP to BACK");
    CHECK(pickNew(info, 2, -1, 0) == 1, "INFO: Left goes from BACK to HELP");
    CHECK(pickNew(about, 6, -1, 0) == 7, "ABOUT: Left from CHECK UPDATE lands on HELP");
    CHECK(pickNew(about, 6, 1, 0) == 8, "ABOUT: Right from CHECK UPDATE lands on BACK");
    CHECK(pickNew(about, 7, 0, -1) == 5, "ABOUT: Up from HELP lands on DEV PROFILE");
    CHECK(pickNew(about, 8, 0, -1) == 5, "ABOUT: Up from BACK lands on DEV PROFILE");
    CHECK(pickNew(about, 6, 0, 1) == -1, "ABOUT: Down from CHECK UPDATE stays (the pair lies outside the cone)");
    CHECK(pickNew(scores, 4, 1, 0) == 6, "SCORES: Right from RESET ALL lands on BACK (the pair sits below-right)");
    CHECK(pickNew(scores, 4, -1, 0) == 5, "SCORES: Left from RESET ALL lands on PROFILE");
    CHECK(pickNew(scores, 5, 1, 0) == 4, "SCORES: Right from PROFILE returns to RESET ALL (the nearest step)");
    CHECK(pickNew(scores, 3, 0, 1) == 6, "SCORES: Down from PAC-SNAKE's trash lands on BACK");
    CHECK(pickNew(scores, 6, 0, -1) == 3, "SCORES: Up from BACK returns to the trash column");
    CHECK(pickNew(scores, 5, 0, -1) == 1, "SCORES: Up from PROFILE climbs into the trash column's top");

    // v0.1.7: the PROFILE corner - the person icon every page carries in its
    // top-left corner, and the PROFILE page's SHARE | BACK pair
    CHECK(pickNew(title, 6, 0, 1) == 1, "TITLE: Down from the corner lands on PLAY");
    CHECK(pickNew(title, 1, 0, -1) == 6, "TITLE: Up from PLAY returns to the corner");
    CHECK(pickNew(pause, 7, 1, 0) == 1, "PAUSE: Right from the corner lands on the sound row");
    CHECK(pickNew(pause, 1, -1, 0) == 7, "PAUSE: Left from the sound row lands on the corner");
    CHECK(pickNew(settings, 8, 1, 0) == 1, "SETTINGS: Right from the corner lands on the sound row");
    CHECK(pickNew(death, 4, 0, 1) == 1, "DEATH: Down from the corner lands on RETRY");
    CHECK(pickNew(pass, 4, 0, 1) == 1, "PASS: Down from the corner lands on NEXT LEVEL");
    CHECK(pickNew(mode, 5, 1, 0) == 1, "MODE SELECT: Right from the corner lands on CLASSIC");
    CHECK(pickNew(mode, 1, -1, 0) == 5, "MODE SELECT: Left from CLASSIC returns to the corner");
    CHECK(pickNew(about, 9, 0, 1) == 1, "ABOUT: Down from the corner lands on SOURCE CODE");
    CHECK(pickNew(info, 3, 0, 1) == 1, "INFO: Down from the corner lands on HELP");
    CHECK(pickNew(scores, 7, 1, 0) == 1, "SCORES: Right from the corner lands on the trash column's top");
    CHECK(pickNew(scores, 7, 0, 1) == 4, "SCORES: Down from the corner lands on RESET ALL");
    CHECK(pickNew(binds, 23, 0, 1) == 1, "KEY BINDS: Down from the corner lands on the top-left action");
    CHECK(pickNew(profile, 1, 1, 0) == 2, "PROFILE: Right walks SHARE -> BACK");
    CHECK(pickNew(profile, 2, -1, 0) == 1, "PROFILE: Left walks BACK -> SHARE");
    CHECK(pickNew(profile, 3, 0, 1) == 1, "PROFILE: Down from the corner lands on SHARE");
    CHECK(pickNew(profile, 1, 0, -1) == 3, "PROFILE: Up from SHARE returns to the corner");
    CHECK(pickNew(profile, 2, 0, -1) == 3, "PROFILE: Up from BACK reaches the corner too (the pair lies in the cone)");

    // 3. the diagnosis: the old alignment score really orphans RESET DEFAULTS
    {
        int orphanStarts = 0;
        for (const Btn& b : binds) {
            if (b.id == 21) continue;
            if (reachOld(binds, b.id).count(21) == 0) ++orphanStarts;
        }
        CHECK(orphanStarts == static_cast<int>(binds.size()) - 1,
              "KEY BINDS: the old rule could never reach RESET DEFAULTS (from any button)");
    }

    printf("\n%s\n", g_fail == 0 ? "NAV CHECK: ALL PASSED" : "NAV CHECK: FAILURES ABOVE");
    return g_fail == 0 ? 0 : 1;
}
