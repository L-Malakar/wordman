#include "skins.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
const char* kSavePath = "main/Data/User_data/skins.txt";

// Unlock goals: the level AND the score, reached in the same run.
// Classic needs no goal; the numbers here feed the zone's "REACH ..." line.
constexpr int kMsPackLevel = 3,   kMsPackScore = 1500;
constexpr int kCookieLevel = 5,   kCookieScore = 3000;

// The shipped Pac-Man body is exactly this yellow (the GIF and the life icon);
// anything close to it becomes the cookie body color. A sprite tint cannot do
// this job: yellow multiplied by blue would come out green.
bool isBodyYellow(const sf::Color& c) { return c.r > 200 && c.g > 200 && c.b < 100; }
const sf::Color kCookieBlue(66, 110, 230);

const sf::Color kBowRed(230, 30, 30);
const sf::Color kEyeWhite(240, 240, 240);
const sf::Color kEyePupil(20, 25, 60);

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

std::array<bool, Skins::COUNT> s_unlocked = {true, false, false};
Skins::Skin s_selected = Skins::Skin::Classic;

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
      << "cookie="   << (s_unlocked[Skins::index(Skins::Skin::CookieMan)] ? 1 : 0) << "\n";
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
        // The equipped skin is a full index (0..2), not a 0/1 flag: parse the
        // whole number. Reading only the first digit made every "selected=2"
        // (Cookie-Man) load as Classic again after a restart.
        int value = 0;
        try {
            value = std::stoi(line.substr(eq + 1));
        } catch (const std::exception&) {
            continue;                      // malformed line: ignore it
        }
        if      (key == "mspack")   s_unlocked[index(Skin::MsPack)]    = value != 0;
        else if (key == "cookie")   s_unlocked[index(Skin::CookieMan)] = value != 0;
        else if (key == "selected") s_selected = skinAt(value);
    }
    if (!s_unlocked[index(s_selected)]) s_selected = Skin::Classic;   // never wear a locked skin
}

bool isUnlocked(Skin s) {
    const int i = index(s);
    return i >= 0 && s_unlocked[i];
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

int needLevel(Skin s) {
    switch (s) {
        case Skin::MsPack:    return kMsPackLevel;
        case Skin::CookieMan: return kCookieLevel;
        default:              return 0;
    }
}

int needScore(Skin s) {
    switch (s) {
        case Skin::MsPack:    return kMsPackScore;
        case Skin::CookieMan: return kCookieScore;
        default:              return 0;
    }
}

const char* displayName(Skin s) {
    switch (s) {
        case Skin::MsPack:    return "MS. PACK";
        case Skin::CookieMan: return "COOKIE-MAN";
        default:              return "PAC-MAN";
    }
}

Skin checkProgress(int level, int score) {
    const Skin order[2] = {Skin::MsPack, Skin::CookieMan};   // cheaper goal first
    for (const Skin s : order) {
        if (!s_unlocked[index(s)] && level >= needLevel(s) && score >= needScore(s)) {
            s_unlocked[index(s)] = true;
            save();
            return s;
        }
    }
    return Skin::None;
}

void recolorImage(sf::Image& img, Skin s) {
    if (s != Skin::CookieMan) return;
    const sf::Vector2u size = img.getSize();
    for (unsigned y = 0; y < size.y; ++y)
        for (unsigned x = 0; x < size.x; ++x) {
            sf::Color c = img.getPixel({x, y});
            if (isBodyYellow(c)) {
                c.r = kCookieBlue.r; c.g = kCookieBlue.g; c.b = kCookieBlue.b;
                img.setPixel({x, y}, c);
            }
        }
}

// The maze wears the skin: Classic keeps the blue that ships in the map file.
sf::Color wallColor(Skin s) {
    switch (s) {
    case Skin::MsPack:    return sf::Color(252, 116, 190);   // pink
    case Skin::CookieMan: return sf::Color(152, 148, 140);   // cookie gray
    default:              return sf::Color(33, 33, 255);     // the shipped maze blue
    }
}

sf::Color wallFlash(Skin s) {                                // the pale flash variant
    switch (s) {
    case Skin::MsPack:    return sf::Color(255, 224, 236);   // pale pink
    case Skin::CookieMan: return sf::Color(228, 226, 222);   // pale cookie gray
    default:              return sf::Color(222, 222, 255);   // the shipped pale blue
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
    }
}

}   // namespace Skins
