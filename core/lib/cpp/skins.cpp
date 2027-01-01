#include "skins.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
const char* kSavePath = "main/Data/User_data/skins.txt";

// The reveal gates: how good a run must be before a locked skin's real
// mission is shown (the box says LEVEL + SCORE, the info page says LOCKED
// until then). Any player meets these after a few normal runs.
constexpr int kMsGateLevel = 3,     kMsGateScore = 1500;
constexpr int kCookieGateLevel = 5, kCookieGateScore = 3000;
constexpr int kBadGateLevel = 7,    kBadGateScore = 5000;

// The shipped Pac-Man body is exactly this yellow (the GIF and the life icon);
// anything close to it becomes the cookie body color. A sprite tint cannot do
// this job: yellow multiplied by blue would come out green.
bool isBodyYellow(const sf::Color& c) { return c.r > 200 && c.g > 200 && c.b < 100; }
const sf::Color kCookieBlue(66, 110, 230);
// BAD-MAN: the same pixel swap recolors the body silver - a metal coat, not
// the black silhouette the tease slot used to wear
const sf::Color kBadSilver(200, 202, 210);

const sf::Color kBowRed(230, 30, 30);
const sf::Color kEyeWhite(240, 240, 240);
const sf::Color kEyePupil(20, 25, 60);
// BAD-MAN's eyes: cookie-man's googly eyes gone wrong - red where the cookie
// man is white, a dark pupil, and heavy angry brows slanting down toward
// the beak of the mouth
const sf::Color kBadEye(235, 45, 45);
const sf::Color kBadPupil(45, 10, 10);
const sf::Color kBadBrow(45, 18, 18);

// Bow and eye geometry in sprite pixels: the pac sprite is 13x13 and its
// center is (0,0) here. The movement GIF faces right, so "up" is -y.
// (Positions were tuned against the real frames; the mouth stays clear.)
struct Bow {   // Ms Pack's ribbon: two wings and the knot that ties them
    sf::Vector2f leftWing[3]  = {{-6.4f, -4.2f}, {-4.8f, -7.2f}, {-2.8f, -4.6f}};
    sf::Vector2f rightWing[3] = {{-1.2f, -4.6f}, { 0.8f, -7.2f}, { 2.4f, -4.2f}};
    sf::Vector2f knot{-2.0f, -5.0f};
    float knotRadius = 1.35f;
};
struct Eyes {  // Cookie-Man's googly eyes, looking the way he faces
    sf::Vector2f centers[2] = {{-0.8f, -4.4f}, {2.8f, -4.4f}};
    float radius = 1.7f;
    sf::Vector2f pupilOffset{0.9f, 0.2f};
    float pupilRadius = 0.75f;
};
struct Brows { // BAD-MAN's angry brows: two heavy slabs above the eyes,
               // inner ends lower - the classic scowl (defined in the same
               // sprite-pixel space as Eyes; the mirror flip carries them)
    sf::Vector2f left[4]  = {{-2.4f, -7.1f}, {0.3f, -6.0f}, {0.3f, -5.3f}, {-2.4f, -6.4f}};
    sf::Vector2f right[4] = {{ 1.0f, -6.0f}, {3.7f, -7.1f}, {3.7f, -6.4f}, { 1.0f, -5.3f}};
};

std::array<bool, Skins::COUNT> s_unlocked = {true, false, false, false};
Skins::Skin s_selected = Skins::Skin::Classic;
int s_msClean = 0;                     // best levels cleared in one run, no death (0..3)
int s_ghosts  = 0;                     // ghosts eaten in total, over every run
int s_pickups = 0;                     // pickups eaten in total, over every run
bool s_msGate = false;                 // the reveal gates: the run goal (level + score)
bool s_cookieGate = false;             // was reached at least once -> the mission shows
bool s_badGate = false;

void save() {
    // The folder is made at startup, but make it here too: a save must never
    // be lost just because the folder was wiped while the game was running
    std::error_code ec;
    std::filesystem::create_directories("main/Data/User_data", ec);
    std::ofstream f(kSavePath);
    if (!f) {
        std::cerr << "[Skins] Cannot save: " << kSavePath << "\n";
        return;
    }
    f << "selected=" << Skins::index(s_selected) << "\n"
      << "mspack="   << (s_unlocked[Skins::index(Skins::Skin::MsPack)]    ? 1 : 0) << "\n"
      << "cookie="   << (s_unlocked[Skins::index(Skins::Skin::CookieMan)] ? 1 : 0) << "\n"
      << "badman="   << (s_unlocked[Skins::index(Skins::Skin::BadMan)]    ? 1 : 0) << "\n"
      << "msclean="  << s_msClean << "\n"
      << "ghosts="   << s_ghosts  << "\n"
      << "pickups="  << s_pickups << "\n"
      << "msgate="   << (s_msGate      ? 1 : 0) << "\n"
      << "cookiegate=" << (s_cookieGate ? 1 : 0) << "\n"
      << "badgate="  << (s_badGate    ? 1 : 0) << "\n";
}

// Grants a skin the moment its mission is met (and saves). Returns the skin
// that was unlocked, or Skin::None.
Skins::Skin checkUnlocks() {
    if (!s_unlocked[Skins::index(Skins::Skin::MsPack)] &&
        s_msClean >= Skins::MS_CLEAN_TARGET) {
        s_unlocked[Skins::index(Skins::Skin::MsPack)] = true;
        save();
        return Skins::Skin::MsPack;
    }
    if (!s_unlocked[Skins::index(Skins::Skin::CookieMan)] &&
        s_ghosts >= Skins::GHOSTS_TARGET) {
        s_unlocked[Skins::index(Skins::Skin::CookieMan)] = true;
        save();
        return Skins::Skin::CookieMan;
    }
    if (!s_unlocked[Skins::index(Skins::Skin::BadMan)] &&
        s_pickups >= Skins::PICKUPS_TARGET) {
        s_unlocked[Skins::index(Skins::Skin::BadMan)] = true;
        save();
        return Skins::Skin::BadMan;
    }
    return Skins::Skin::None;
}
}

namespace Skins {

void load() {
    std::ifstream f(kSavePath);
    if (!f) return;                        // fresh install: the defaults stand
    std::string line;
    while (std::getline(f, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        // The equipped skin is a full index (0..COUNT-1), not a 0/1 flag:
        // parse the whole number. Reading only the first digit made every
        // "selected=2" (Cookie-Man) load as Classic again after a restart.
        int value = 0;
        try {
            value = std::stoi(line.substr(eq + 1));
        } catch (const std::exception&) {
            continue;                      // malformed line: ignore it
        }
        if      (key == "mspack")   s_unlocked[index(Skin::MsPack)]    = value != 0;
        else if (key == "cookie")   s_unlocked[index(Skin::CookieMan)] = value != 0;
        else if (key == "badman")   s_unlocked[index(Skin::BadMan)]    = value != 0;
        else if (key == "selected") s_selected = skinAt(value);
        else if (key == "msclean")  s_msClean = std::clamp(value, 0, MS_CLEAN_TARGET);
        else if (key == "ghosts")   s_ghosts  = std::max(value, 0);
        else if (key == "pickups")  s_pickups = std::max(value, 0);
        else if (key == "msgate")   s_msGate      = value != 0;
        else if (key == "cookiegate") s_cookieGate = value != 0;
        else if (key == "badgate")  s_badGate     = value != 0;
    }
    if (!s_unlocked[index(s_selected)]) s_selected = Skin::Classic;   // never wear a locked skin
    checkUnlocks();                        // progress is the truth: a save that met a
}                                          // mission always re-earns its skin here

bool isUnlocked(Skin s) {
    const int i = index(s);
    return i >= 0 && i < COUNT && s_unlocked[i];
}

Skin selected() { return s_selected; }

bool select(Skin s) {
    if (!isUnlocked(s)) return false;
    if (s == s_selected) return true;
    s_selected = s;
    save();
    return true;
}

Skin skinAt(int i) {
    if (i < 0 || i >= COUNT) return Skin::Classic;
    return static_cast<Skin>(i);
}

int index(Skin s) { return static_cast<int>(s); }

const char* displayName(Skin s) {
    switch (s) {
        case Skin::MsPack:    return "MS. PACK";
        case Skin::CookieMan: return "COOKIE-MAN";
        case Skin::BadMan:    return "BAD-MAN";
        default:              return "PAC-MAN";
    }
}

int msCleanBest() { return s_msClean; }
int ghostsTotal() { return s_ghosts; }
int pickupsTotal() { return s_pickups; }

Skin noteLevelCleared(int levelJustCleared, int deathsThisRun) {
    // The MS. PACK mission: levels 1-3 of one run, not a single death. Any
    // death resets the attempt; the best attempt is what the info page shows.
    const int streak = (deathsThisRun <= 0)
        ? std::min(std::max(levelJustCleared, 0), MS_CLEAN_TARGET) : 0;
    if (streak > s_msClean) {
        s_msClean = streak;
        save();
    }
    return checkUnlocks();
}

Skin noteGhostsEaten(int n) {
    if (n <= 0) return Skin::None;
    s_ghosts += n;                         // the COOKIE-MAN mission: a lifetime total
    save();
    return checkUnlocks();
}

Skin notePickupsEaten(int n) {
    if (n <= 0) return Skin::None;
    s_pickups += n;                        // the BAD-MAN mission: a lifetime total
    save();
    return checkUnlocks();
}

int gateLevel(Skin s) {
    switch (s) {
        case Skin::MsPack:    return kMsGateLevel;
        case Skin::CookieMan: return kCookieGateLevel;
        case Skin::BadMan:    return kBadGateLevel;
        default:              return 0;
    }
}

int gateScore(Skin s) {
    switch (s) {
        case Skin::MsPack:    return kMsGateScore;
        case Skin::CookieMan: return kCookieGateScore;
        case Skin::BadMan:    return kBadGateScore;
        default:              return 0;
    }
}

bool gateCrossed(Skin s) {
    if (s == Skin::MsPack)    return s_msGate;
    if (s == Skin::CookieMan) return s_cookieGate;
    if (s == Skin::BadMan)    return s_badGate;
    return false;
}

bool noteRunGate(int level, int score) {
    // Checked every frame of a run (the caller skips the title). Crossing a
    // gate is permanent: from then on the skin's info page shows its mission.
    bool changed = false;
    const auto cross = [&](const Skin s, bool& flag) {
        if (!flag && !s_unlocked[index(s)] &&
            level >= gateLevel(s) && score >= gateScore(s)) {
            flag = true;
            changed = true;
        }
    };
    cross(Skin::MsPack, s_msGate);
    cross(Skin::CookieMan, s_cookieGate);
    cross(Skin::BadMan, s_badGate);
    if (changed) save();
    return changed;
}

void recolorImage(sf::Image& img, Skin s) {
    // The recolored bodies: Cookie-Man's cookie blue and BAD-MAN's silver.
    // Both swap the same shipped yellow; a plain sprite tint would turn the
    // yellow body green instead.
    if (s != Skin::CookieMan && s != Skin::BadMan) return;
    const sf::Color body = (s == Skin::CookieMan) ? kCookieBlue : kBadSilver;
    const sf::Vector2u size = img.getSize();
    for (unsigned y = 0; y < size.y; ++y)
        for (unsigned x = 0; x < size.x; ++x) {
            sf::Color c = img.getPixel({x, y});
            if (isBodyYellow(c)) {
                c.r = body.r; c.g = body.g; c.b = body.b;
                img.setPixel({x, y}, c);
            }
        }
}

// The maze wears the skin: Classic keeps the blue that ships in the map file.
// BAD-MAN paints the whole maze red - his map, his mood.
sf::Color wallColor(Skin s) {
    switch (s) {
    case Skin::MsPack:    return sf::Color(252, 116, 190);   // pink
    case Skin::CookieMan: return sf::Color(152, 148, 140);   // cookie gray
    case Skin::BadMan:    return sf::Color(220, 36, 36);     // bad-man red
    default:              return sf::Color(33, 33, 255);     // the shipped maze blue
    }
}

sf::Color wallFlash(Skin s) {                                // the pale flash variant
    switch (s) {
    case Skin::MsPack:    return sf::Color(255, 224, 236);   // pale pink
    case Skin::CookieMan: return sf::Color(228, 226, 222);   // pale cookie gray
    case Skin::BadMan:    return sf::Color(255, 210, 210);   // pale red
    default:              return sf::Color(222, 222, 255);   // the shipped pale blue
    }
}

// The pac-snake tail wears the skin too: the tail drags behind the pac's
// body, so it takes that body's colour - the shipped yellow for Pac-Man and
// Ms Pack (both wear the classic yellow), cookie blue and bad-man silver
// for the recolored bodies. The power-pellet phase ignores this: cyan stays
// the passable signal, and the phase-end warning blinks this solid colour.
sf::Color tailColor(Skin s) {
    switch (s) {
    case Skin::CookieMan: return kCookieBlue;                // the cookie body
    case Skin::BadMan:    return kBadSilver;                 // the silver body
    default:              return sf::Color(255, 255, 0);     // the shipped yellow
    }
}

// The frightened ghost body wears the skin as well: a power pellet turns the
// ghosts into the skin's own scared colour instead of the shipped blue -
// Ms Pack's bright pink and BAD-MAN's bright white - the pale glare that
// stands out on his red maze. The end-of-phase flash does not follow the
// skin: every ghost blinks back to its own colour (Blinky red, Pinky pink,
// Inky cyan, Clyde orange), so the warning previews exactly the body that
// is coming back. COOKIE-MAN is the exception that is not a colour: his
// frightened ghosts become plain cookies (EnemyManager::applySkin picks the
// cookie look), so his entry here is the fallback no caller picks.
sf::Color scaredColor(Skin s) {
    switch (s) {
    case Skin::MsPack:    return sf::Color(252, 116, 190);   // Ms Pack's bright pink
    case Skin::CookieMan: return kCookieBlue;                // cookie blue - see the cookies above
    case Skin::BadMan:    return sf::Color(255, 255, 255);   // bad-man's bright white
    default:              return sf::Color(33, 33, 255);     // the shipped scared blue
    }
}

void drawOverlays(sf::RenderTarget& target, Skin s, sf::Vector2f center,
                  sf::Angle facing, float scale, bool alive, bool mirrored) {
    if (!alive || s == Skin::Classic) return;

    // One transform for everything: sprite pixels -> window pixels. A mirrored
    // pac (running left) flips the decorations with him, so they never drift
    // off the head.
    const sf::Transform toWorld = mirrored
        ? sf::Transform().translate(center).scale({-scale, scale})
        : sf::Transform().translate(center).rotate(facing).scale({scale, scale});

    if (s == Skin::MsPack) {
        const Bow bow;
        sf::RenderStates states;
        states.transform = toWorld;
        for (const auto* wing : {&bow.leftWing[0], &bow.rightWing[0]}) {
            sf::ConvexShape shape(3);
            for (int i = 0; i < 3; ++i) shape.setPoint(i, wing[i]);
            shape.setFillColor(kBowRed);
            target.draw(shape, states);
        }
        sf::CircleShape knotShape(bow.knotRadius);
        knotShape.setOrigin({bow.knotRadius, bow.knotRadius});
        knotShape.setPosition(bow.knot);
        knotShape.setFillColor(kBowRed);
        target.draw(knotShape, states);
    } else if (s == Skin::CookieMan) {
        const Eyes eyes;
        sf::RenderStates states;
        states.transform = toWorld;
        for (const sf::Vector2f c : eyes.centers) {
            sf::CircleShape white(eyes.radius);
            white.setOrigin({eyes.radius, eyes.radius});
            white.setPosition(c);
            white.setFillColor(kEyeWhite);
            target.draw(white, states);

            sf::CircleShape pupil(eyes.pupilRadius);
            pupil.setOrigin({eyes.pupilRadius, eyes.pupilRadius});
            pupil.setPosition(c + eyes.pupilOffset);
            pupil.setFillColor(kEyePupil);
            target.draw(pupil, states);
        }
    } else if (s == Skin::BadMan) {
        // Cookie-Man's googly eyes gone wrong: red where he is white, a dark
        // pupil, and two heavy brows slanting down toward the mouth - the
        // scowl that gives BAD-MAN his name.
        const Eyes eyes;
        const Brows brows;
        sf::RenderStates states;
        states.transform = toWorld;
        for (const sf::Vector2f c : eyes.centers) {
            sf::CircleShape red(eyes.radius);
            red.setOrigin({eyes.radius, eyes.radius});
            red.setPosition(c);
            red.setFillColor(kBadEye);
            target.draw(red, states);

            sf::CircleShape pupil(eyes.pupilRadius);
            pupil.setOrigin({eyes.pupilRadius, eyes.pupilRadius});
            pupil.setPosition(c + eyes.pupilOffset);
            pupil.setFillColor(kBadPupil);
            target.draw(pupil, states);
        }
        for (const auto* brow : {brows.left, brows.right}) {
            sf::ConvexShape slab(4);
            for (int i = 0; i < 4; ++i) slab.setPoint(i, brow[i]);
            slab.setFillColor(kBadBrow);
            target.draw(slab, states);
        }
    }
}

}   // namespace Skins
