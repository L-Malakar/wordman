#include <SFML/Graphics.hpp>
#include <SFML/Window/Clipboard.hpp>   // v0.1.7: the SHARE button hands the profile to the OS clipboard
#include <optional>
#include "player.h"
#include "map.h"
#include "map_box.h"
#include "eat_system.h"
#include "enemy/enemy_manager.h"
#include "hud.h"
#include "pickup_system.h"
#include "title_screen.h"
#include "audio_system.h"
#include "level_config.h"
#include "loading_animation.h"
#include "version.h"
#include <algorithm>
#include <fstream>
#include <string>
#include "ui_panel.h"
#include "menus.h"
#include "key_binds.h"
#include "skins.h"
#include "profile.h"                // v0.1.7: the player's history (profile.txt, the PROFILE page)
#include "slot_machine.h"
#include <filesystem>
#include "word_mode.h"
#include "snake_mode.h"
#include "motion.h"
#include "update_checker.h"
#include <iostream>
#include <sstream>
#include <cstdlib>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#endif

// Keeps the 800x600 game world in the right proportions when the window is
// resized or maximized (black bars appear if the window shape is different)
static void applyLetterbox(sf::RenderWindow& window, sf::Vector2u size)
{
    const float worldW = 800.f, worldH = 600.f;
    if (size.x == 0 || size.y == 0) return;    // minimized to nothing: keep the last view,
                                               // a 0/0 ratio would build a NaN viewport
    float windowRatio = static_cast<float>(size.x) / static_cast<float>(size.y);
    float worldRatio  = worldW / worldH;

    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowRatio > worldRatio) {            // window is wider: bars left and right
        viewport.size.x     = worldRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) / 2.f;
    } else {                                   // window is taller: bars top and bottom
        viewport.size.y     = windowRatio / worldRatio;
        viewport.position.y = (1.f - viewport.size.y) / 2.f;
    }

    sf::View view(sf::FloatRect({0.f, 0.f}, {worldW, worldH}));
    view.setViewport(viewport);
    window.setView(view);
}

static void showFatalError(const std::string& text)
{
#ifdef _WIN32
    MessageBoxA(nullptr, text.c_str(), "Word-Man", MB_OK | MB_ICONERROR);
#else
    std::cerr << text << std::endl;
#endif
}

// Opens a link in the user's browser (the buttons on the ABOUT page).
static void openUrl(const std::string& url)
{
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    std::system(("xdg-open \"" + url + "\" >/dev/null 2>&1 &").c_str());
#endif
}

// The repo link the share sheet hands to the apps (the same address the
// ABOUT page opens and the career card closes with).
static const char* const kRepoUrl = "https://github.com/L-Malakar/Wordman";

// v0.1.7: percent-encoding for the share sheet's links - the career card's
// spaces, newlines and '&' must survive inside a URL. The RFC 3986
// unreserved characters pass through, everything else goes out as %XX (the
// card is plain ASCII: letters, digits and punctuation only).
static std::string urlEncode(const std::string& text)
{
    static const char* const hex = "0123456789ABCDEF";
    std::string out;
    out.reserve(text.size() * 3);
    for (const unsigned char c : text) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 0xF];
        }
    }
    return out;
}

// The HELP page: the F1 key opens it from anywhere, and the HELP buttons on
// the INFO and ABOUT pages open the very same address.
static const char* const kHelpUrl = "https://github.com/L-Malakar/Wordman/blob/main/HELP.md";

// v0.1.5: the mode unlocks. Word Finding and PAC-SNAKE are earned in Classic
// (score AND level in one run) and stay unlocked forever; the pair is saved
// in its own tiny file so it travels with the other saves.
bool wordModeUnlocked  = false;
bool snakeModeUnlocked = false;

void loadModeUnlocks()
{
    std::ifstream f("main/Data/User_data/modes.txt");
    if (!f) return;                        // fresh install: both modes locked
    std::string line;
    while (std::getline(f, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const bool on = line.substr(eq + 1) == "1";
        if      (line.substr(0, eq) == "word")  wordModeUnlocked  = on;
        else if (line.substr(0, eq) == "snake") snakeModeUnlocked = on;
    }
}

void saveModeUnlocks()
{
    std::error_code ec;
    std::filesystem::create_directories("main/Data/User_data", ec);
    std::ofstream f("main/Data/User_data/modes.txt");
    if (!f) return;
    f << "word="  << (wordModeUnlocked  ? 1 : 0) << "\n"
      << "snake=" << (snakeModeUnlocked ? 1 : 0) << "\n";
}

#ifdef _WIN32
// Returns the folder THIS exe lives in (no trailing slash); empty on failure.
static std::wstring exeFolder()
{
    wchar_t exePath[MAX_PATH];
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) > 0) {
        std::wstring dir(exePath);
        const size_t cut = dir.find_last_of(L"\\/");
        if (cut != std::wstring::npos && cut > 0)
            return dir.substr(0, cut);
    }
    return {};
}
#endif

#ifdef _WIN32
// One game at a time. The first launch creates a named mutex; any later
// launch sees ERROR_ALREADY_EXISTS, tells the player and exits before a
// single asset is loaded. The OS releases the mutex when this process
// ends - clean quit, crash or kill - so the next launch always works.
// The name is deliberately not versioned: two different Word-Man builds
// must not run side by side either (one game, one save folder).
struct SingleInstance {
    HANDLE mutex = nullptr;
    bool acquire() {
        mutex = CreateMutexW(nullptr, TRUE, L"WordMan_OnlyOneGame_Mutex");
        return mutex != nullptr && GetLastError() != ERROR_ALREADY_EXISTS;
    }
    ~SingleInstance() { if (mutex) CloseHandle(mutex); }
};
#endif

static int gameMain();

int main()
{
#ifdef _WIN32
    SingleInstance instance;                 // released when main exits, by any path
    if (!instance.acquire()) {               // a second launch: one game at a time
        MessageBoxW(nullptr,
                    L"Word-Man is already running.\n\nOnly one game window can play at "
                    L"a time - check the taskbar for the Word-Man that is already open.",
                    L"Word-Man", MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    {   // Work from THIS exe's folder, no matter how the game was started:
        // double click, a shortcut with a different "Start in", a terminal.
        // Without this, an exe launched from elsewhere sees no assets at all.
        const std::wstring dir = exeFolder();
        if (!dir.empty()) SetCurrentDirectoryW(dir.c_str());
    }
#endif
    // Everything the game prints to std::cerr goes into error.log (the console is hidden)
    std::ofstream errorLog("error.log");
    std::streambuf* oldBuf = std::cerr.rdbuf(errorLog.rdbuf());

    int rc = 1;
    try {
        rc = gameMain();
    } catch (const std::exception& e) {
        std::cerr << "[Fatal] " << e.what() << "\n";
    } catch (...) {
        std::cerr << "[Fatal] Unknown error\n";
    }

    std::cerr.flush();
    std::cerr.rdbuf(oldBuf);
    errorLog.close();

    if (rc != 0) {
        std::ifstream in("error.log");
        std::stringstream ss;
        ss << in.rdbuf();
        std::string msg = ss.str();
        if (msg.size() > 1200) msg.resize(1200);
        if (msg.empty()) msg = "The game could not start.";
        showFatalError("The game stopped because of an error:\n\n" + msg);
    }
    {   // nothing went wrong: do not leave an empty error.log behind
        std::error_code ec;
        if (std::filesystem::exists("error.log", ec) && std::filesystem::file_size("error.log", ec) == 0)
            std::filesystem::remove("error.log", ec);
    }
    return rc;
}

static int gameMain()
{
    {   // preflight: report EVERY missing game file by name, so the error popup
        // shows the complete list instead of stopping at the first failed load.
        // (Loaders like the logo load silently, and Map::load returns on its
        //  first failure - without this pass, one line was all you ever got.)
        namespace fs = std::filesystem;
        int missing = 0;
        auto check = [&](const fs::path& p) {
            if (!fs::exists(p)) {
                std::cerr << "[Check] Missing: " << p.string() << "\n";
                ++missing;
            }
        };
        // If the whole data folder is absent, the usual cause is running the
        // exe without the folder that came with it (for example straight out
        // of the zip preview). Say that before listing every single file.
        if (!fs::exists("main/Data/word.txt"))
            std::cerr << "[Check] The game data folder 'main/' is not next to Wordman.exe.\n"
                         "[Check] Fix: extract the release zip, open the 'Wordman' folder inside it\n"
                         "[Check] and run Wordman.exe from there - not from inside the zip.\n";

        const std::string gfx = "main/assets/graphic/game/";
        check("main/Data/word.txt");
        check("main/assets/TxT/PressStart2P-Regular.ttf");
        for (const char* f : {"crackman.ttf", "crackman front.ttf", "crackman back.ttf"})
            check(std::string("main/assets/TxT/name/") + f);
        check(gfx + "logo.png");                           // one maze file: map/map_full_.png below
        for (const char* f : {"map/map_full_.png", "map/food.png", "map/power_up.png"})
            check(gfx + f);
        for (const char* f : {"cherry", "strawberry", "orange", "apple", "melon", "galaxian", "key"})
            check(gfx + "pickups/" + f + ".svg");
        check(gfx + "enemy/enemy_up.gif");                 // one sprite set for all four ghosts
        check(gfx + "enemy/enemy_down.gif");               // (right = mirrored, bodies recolored in code)
        check(gfx + "enemy/enemy_side.gif");
        check(gfx + "Pac-man/Pac-Man-move.gif");           // one movement GIF; the code rotates it
        for (const char* f : {"dot_1", "dot_2", "eat_ghost", "extra_life", "eyes", "fruit",
                              "game_start", "death", "pause", "power_up",
                              "siren_1", "siren_2", "siren_3",
                              "ui_click", "ui_back", "ui_confirm", "ui_error", "ui_move"})
            check(std::string("main/assets/audio/SFX/") + f + ".mp3");
        check("main/assets/audio/SFX/pause_beat.ogg");     // the one SFX where OGG beats MP3
        if (missing > 0)
            std::cerr << "[Check] " << missing << " game file(s) missing - the list above shows every one\n";
    }

    {   // user data folder; copy saves from the old place on the first run
        namespace fs = std::filesystem;
        std::error_code ec;
        fs::create_directories("main/Data/User_data", ec);
        for (const char* name : {"highscore.txt", "settings.txt"}) {
            fs::path oldPath = fs::path("main/assets/TxT") / name;
            fs::path newPath = fs::path("main/Data/User_data") / name;
            if (fs::exists(oldPath, ec) && !fs::exists(newPath, ec)) fs::copy_file(oldPath, newPath, ec);
        }
        Skins::load();                    // which skins are unlocked and which is worn
        Profile::load();                  // v0.1.7: the career behind the PROFILE page
    }

    const std::string windowTitle = std::string("Word-Man v") + WORDMAN_VERSION;

    // v0.1.5: the RESOLUTION setting. AUTO (the default) measures the monitor
    // and picks the biggest exact-4:3 window that fits it comfortably; the
    // player can also pin one of the classic sizes. Saved in settings.txt
    // next to the fullscreen flag (0 0 = AUTO).
    struct ResChoice { unsigned w, h; };
    unsigned autoResW = 800, autoResH = 600;      // AUTO's answer for this device
    {
        const sf::VideoMode desk = sf::VideoMode::getDesktopMode();
        const unsigned maxW = desk.size.x > 100u ? desk.size.x - 100u : desk.size.x;
        const unsigned maxH = desk.size.y > 150u ? desk.size.y - 150u : desk.size.y;
        for (unsigned k = 2; k <= 12; ++k)        // multiples of 400x300: always exactly 4:3
            if (400u * k <= maxW && 300u * k <= maxH) { autoResW = 400u * k; autoResH = 300u * k; }
    }
    std::vector<ResChoice> resChoices;            // [0] = AUTO, then every classic size (like other games list)
    resChoices.push_back({0u, 0u});
    {   // The whole ladder is always offered, the way other games do it - the
        // OS just clips a window that is bigger than the screen.
        const ResChoice fixed[] = { {640, 480}, {800, 600}, {1024, 768}, {1280, 960}, {1600, 1200}, {1920, 1440}, {2560, 1920} };
        for (const ResChoice& c : fixed) resChoices.push_back(c);
    }
    int resIndex = 0;                             // which RESOLUTION choice is active now
    unsigned savedResW = 0, savedResH = 0;        // the pinned size (0 0 = AUTO)

    sf::RenderWindow window(sf::VideoMode({800, 600}), windowTitle);
    window.setFramerateLimit(60);
    UpdateChecker::get().startCheck();    // v0.1.5: is a newer release out? (background, never blocks)

    sf::Image icon;
    if (icon.loadFromFile("main/assets/graphic/game/logo.png"))
        window.setIcon(icon.getSize(), icon.getPixelsPtr());

    bool fullscreen = false;
    bool autoFullscreen = true;       // saved: stays windowed if you chose that last time
    {
        std::ifstream f("main/Data/User_data/settings.txt");
        int v = 1;
        if (f >> v) autoFullscreen = (v != 0);
        int w = 0, h = 0;
        if (f >> w >> h) { savedResW = static_cast<unsigned>(w); savedResH = static_cast<unsigned>(h); }
    }                                    // an older file has no resolution line: the game stays AUTO
    for (std::size_t i = 1; i < resChoices.size(); ++i)     // the pinned size back to its list slot
        if (resChoices[i].w == savedResW && resChoices[i].h == savedResH) { resIndex = static_cast<int>(i); break; }

    auto resolveWindowedSize = [&]() -> sf::Vector2u {
        return resIndex > 0 ? sf::Vector2u(resChoices[static_cast<std::size_t>(resIndex)].w,
                                           resChoices[static_cast<std::size_t>(resIndex)].h)
                            : sf::Vector2u(autoResW, autoResH);
    };
    auto resolutionLabel = [&]() -> std::string {
        if (resIndex == 0) return "AUTO";
        const ResChoice& c = resChoices[static_cast<std::size_t>(resIndex)];
        return std::to_string(c.w) + "X" + std::to_string(c.h);
    };
    auto resOptions = [&]() -> std::vector<std::string> {    // the RESOLUTION page's row labels (AUTO first)
        std::vector<std::string> names;
        names.reserve(resChoices.size());
        for (std::size_t i = 0; i < resChoices.size(); ++i)
            names.push_back(i == 0 ? std::string("AUTO")
                                   : std::to_string(resChoices[i].w) + "X" + std::to_string(resChoices[i].h));
        return names;
    };
    // v0.1.6 fix: the OS window is (re)created in exactly ONE place per frame.
    // Every fullscreen/resolution switch used to tear the window down while
    // SFML was still delivering that window's events (button click, F11, the
    // RESOLUTION page) - the source of the random crashes and of the mouse
    // going dead after a switch. A request set anywhere in the frame is
    // applied at the frame's safe point, before events are polled.
    int   pendingDisplay = -1;         // -1 = nothing pending, 0 = windowed, 1 = fullscreen
    float displayGrace   = 0.f;        // seconds the auto-pause ignores focus blips after a switch
    auto applyDisplay = [&](bool fs, sf::Vector2u windowedSize) {
        fullscreen = fs;
        if (fullscreen)
            window.create(sf::VideoMode::getDesktopMode(), windowTitle, sf::State::Fullscreen);
        else
            window.create(sf::VideoMode(windowedSize), windowTitle, sf::Style::Default, sf::State::Windowed);
        if (!window.isOpen()) {        // v0.1.6 fix: a failed switch (unsupported mode, dead
                                       // monitor) must not end the game silently - fall back
            fullscreen = false;
            window.create(sf::VideoMode({800, 600}), windowTitle, sf::Style::Default, sf::State::Windowed);
        }
        window.setFramerateLimit(60);
        if (icon.getSize().x > 0) window.setIcon(icon.getSize(), icon.getPixelsPtr());
        applyLetterbox(window, window.getSize());      // keep the 4:3 game area centered
    };
    auto setFullscreen = [&](bool value) {
        fullscreen = value;                    // the flag answers at once (labels, saves, checks)
        pendingDisplay = value ? 1 : 0;        // the window itself is rebuilt at the frame's safe point
    };

    if (!autoFullscreen) {                             // windowed launch: honor the saved resolution
        const sf::Vector2u want = resolveWindowedSize();
        if (want != window.getSize()) applyDisplay(false, want);
    }

    // The maze is decoded once and shared by the renderer and the hitbox:
    // one asset on disk (map/map_full_.png), one image in memory.
    sf::Image mazeImg;
    if (!mazeImg.loadFromFile("main/assets/graphic/game/map/map_full_.png")) {
        std::cerr << "[Main] Cannot load: main/assets/graphic/game/map/map_full_.png\n";
        return 1;
    }

    Map gameMap;
    if (!gameMap.load("main/assets/graphic/game", &mazeImg))
        return 1;
    gameMap.setWallColor(Skins::wallColor(Skins::selected()),   // the maze wears the skin too
                         Skins::wallFlash(Skins::selected()));
    gameMap.fitWithMargins({800, 600}, 24.f, 16.f);   // 3 HUD rows on top, 2 at the bottom

    EatSystem eatSystem;
    if (!eatSystem.load("main/assets/graphic/game"))
        return 1;
    eatSystem.setTransform(gameMap.getPosition(), gameMap.getScale());

    MapBox mapBox;
    if (!mapBox.buildFromImage(mazeImg))
        return 1;
    mapBox.setTransform(gameMap.getPosition(), gameMap.getScale());
    Panel::setDimWidth(static_cast<float>(mapBox.mazeWidth()));   // dim reaches the maze's right wall
    mapBox.setHitboxSize(6.f);

    SnakeTrail trail;                                 // Pac-Snake mode: the tail follows the head
    trail.setTransform(gameMap.getPosition(), gameMap.getScale());
    trail.setSolidColor(Skins::tailColor(Skins::selected()));   // the tail wears the skin

    const int totalDots = eatSystem.foodLeft() + eatSystem.powerLeft();

    EnemyManager enemies;
    if (!enemies.load("main/assets/graphic/game"))    // folders: Blinky, Pinky, Inky, Clyde
        return 1;
    enemies.setMap(&mapBox);
    enemies.setTransform(gameMap.getPosition(), gameMap.getScale());
    // The scared look wears the skin: four chocolate-chip cookies under
    // COOKIE-MAN, the skin's scared colour for everyone else (applySkin
    // picks - the one chooser for the whole game).
    enemies.applySkin(Skins::selected());
    // Pac-Snake: the ghosts read the tail through this probe and weave
    // around it while picking directions, so they cannot walk into a solid
    // segment (or a pocket the tail sealed) by themselves anymore. While a
    // power-pellet phase runs the tail is blue - the passable colour - so the
    // probe answers false and the ghosts stop dodging it entirely, exactly
    // like Pac-Man, who may cross it freely during the phase. Outside
    // Pac-Snake the trail never grows, so the probe is always false there.
    enemies.setTrailProbe([&trail](int col, int row) {
        return !trail.phaseActive() && trail.solidCellAt(col, row);
    });
    enemies.reset();        // Pac-Man's hitbox, in map pixels

    PickupSystem pickups;
    if (!pickups.load("main/assets/graphic/game/pickups"))
        return 1;
    pickups.setTransform(gameMap.getPosition(), gameMap.getScale());
    int level = 1;
    int runDeaths = 0;                     // deaths in the current run (the skin missions watch it)

    Hud hud;
    if (!hud.load("main/assets/TxT/PressStart2P-Regular.ttf"))
        return 1;
    hud.setTransform(gameMap.getPosition(), gameMap.getScale());
    hud.loadHighScore("main/Data/User_data/highscore.txt");
    loadModeUnlocks();                     // Word Finding and PAC-SNAKE may already be earned

    TitleScreen title;
    if (!title.load("main/assets"))
        return 1;
    title.setTransform(gameMap.getPosition(), gameMap.getScale());
    title.setTitle("WORD-MAN");

    LoadingAnimation loading;
    if (!loading.load("main/assets/graphic/game"))
        return 1;
    loading.setTransform(gameMap.getPosition(), gameMap.getScale());
    loading.setSkin(Skins::selected());    // the chase pac wears the saved skin
    loading.start();
    bool  skipLoading = false;
    float startLock = 0.f;      // blocks the start button for a moment after the intro is skipped
    title.reset();

    Player player;
    // change this path to where your GIF folder really is
    if (!player.load("main/assets/graphic/game/Pac-man"))
        return 1;
    // Start spot: center of the map, in the row below the ghost house (map pixel 113, 188)
    player.setPosition(gameMap.getPosition() + sf::Vector2f(112.f, 188.f) * gameMap.getScale());
    player.setMapBox(&mapBox);
    if (!hud.loadLifeIcon("main/assets/graphic/game/Pac-man/Pac Man.png"))
        hud.setLifeTexture(player.lifeTexture());   // fallback if the image is missing
    hud.setSkin(Skins::selected());        // the life icons wear the skin too
    mapBox.setWrapMargin(player.getHalfWidth() / gameMap.getScale());   // jump only when fully hidden
    player.setDirection(Direction::Left);   // already moving left at launch
    player.setScale(gameMap.getScale());   // sprite scaled together with the maze
    player.setSpeed(60.f * gameMap.getScale());   // arcade speed: ~60 map pixels per second
    player.setSkin(Skins::selected());     // the saved skin walks into every run

    // The home menu's skin box plays the real movement GIF wearing the skin.
    // The recolored bodies (cookie blue, bad-man silver) need prepared frames
    // (the same pixel swap as in-game); the bow and the eyes of the other
    // skins are drawn live.
    std::vector<sf::Texture> previewCookieFrames, previewBadFrames;
    for (size_t i = 0; i < player.moveFrameCount(); ++i) {
        sf::Image img = player.moveFrame(i).copyToImage();
        Skins::recolorImage(img, Skins::Skin::CookieMan);
        sf::Texture recolored;
        if (recolored.loadFromImage(img)) previewCookieFrames.push_back(std::move(recolored));
        img = player.moveFrame(i).copyToImage();
        Skins::recolorImage(img, Skins::Skin::BadMan);
        if (recolored.loadFromImage(img)) previewBadFrames.push_back(std::move(recolored));
    }

    Audio& audio = Audio::get();
    audio.load("main/assets/audio/SFX");     // missing files only print a warning
    audio.loadMusic("main/assets/audio/Music");   // menu loops (CC0, see Music/CREDITS.txt)
    bool paused = false;
    bool extraLifeGiven = false;
    bool  passVisible = false;            // the LEVEL CLEAR screen is showing
    bool  nextLevelRequested = false;     // NEXT LEVEL was chosen
    float volumeToast = 0.f;          // time left for the little volume box
    float volumeToastAge = 0.f;       // how long the CURRENT toast has been up (the fade-in
                                      // runs once per appearance, never again per tick)
    bool  showInfo = false;           // the INFO screen is showing
    bool  showAbout = false;          // the ABOUT screen (links) is showing
    bool  showScores = false;         // the HIGH SCORES page (opened from the top bar)
    bool  showProfile = false;        // v0.1.7: the PROFILE page (opened from HIGH SCORES' PROFILE
                                      // button, or from the home menu's person icon)
    bool  profileShared = false;      // v0.1.7: the SHARE click answered - the page says COPIED TO
                                      // CLIPBOARD! until it is opened fresh again
    bool  showShare = false;          // v0.1.7: the share sheet (opened by the PROFILE page's SHARE
                                      // button; COPY TEXT and the app rows live there)
    bool  showSkinInfo = false;       // a locked skin's mission page (the (i) in the skin box)
    float skinInfoFade = 0.f;         // its Minecraft-style text box fades in and out smoothly
    bool  showModeSelect = false;     // the SELECT MODE screen is showing
    bool  modeComingSoon = false;     // "COMING SOON!" is showing
    bool  showModeInfo = false;       // the (i) on SELECT MODE: the unlock rules page
    float modeInfoFade = 0.f;         // its Minecraft-style text box fades in and out smoothly
    bool  classicRequested = false;   // CLASSIC was chosen
    bool  snakeRequested = false;     // PAC-SNAKE was chosen

    // Menu screens (buttons are clickable with the mouse)
    if (!Panel::loadFont("main/assets/TxT/PressStart2P-Regular.ttf"))
        return 1;
    Panel titlePanel, hudPanel, pausePanel, deathPanel, passPanel, infoPanel, modePanel, slotPanel, spinPanel, quitPanel, settingsPanel, resolutionPanel, aboutPanel, keyBindsPanel, updatePanel, scoresPanel, profilePanel, sharePanel, skinInfoPanel, modeInfoPanel;
    for (Panel* p : {&titlePanel, &hudPanel, &pausePanel, &deathPanel, &passPanel, &infoPanel, &modePanel, &slotPanel, &spinPanel, &quitPanel, &settingsPanel, &resolutionPanel, &aboutPanel, &keyBindsPanel, &updatePanel, &scoresPanel, &profilePanel, &sharePanel, &skinInfoPanel, &modeInfoPanel})
        p->setTransform(gameMap.getPosition(), gameMap.getScale());
    int  skinPreview = Skins::index(Skins::selected());   // what the home zone shows right now
    float  previewClock = 0.f;            // the zone's GIF clock (it keeps chomping)
    size_t previewFrame = 0;
    float  slideT = 1.f;                  // 1 = settled; below = sliding to the shown skin
    int    slideDir = 1;                  // which way the slide runs
    int    slideFrom = skinPreview;       // the skin that slides out
    auto refreshTitle = [&]() { Menus::buildTitle(titlePanel, Skins::skinAt(skinPreview)); };
    refreshTitle();
    Menus::buildHudButtons(hudPanel);
    Menus::buildInfo(infoPanel);
    Menus::buildAbout(aboutPanel, "", UpdateChecker::Idle);   // v0.1.2 fix: the page was never built — it drew empty
                                                               // (rebuilt with the live updater state whenever it is shown)

    SlotMachine slot;
    if (!slot.load("main/assets", "main/Data/word.txt"))
        return 1;
    slot.setTransform(gameMap.getPosition(), gameMap.getScale());
    bool showWordSlot = false;        // the slot machine screen is showing
    bool showQuitConfirm = false;     // the "Do you want to exit?" screen is showing
    int  confirmWhat = 0;             // what YES means on the confirm screen: 0 exit, 1 restart, 2 menu, 3 reset scores, 4 uninstall, 5 binds, 6-9 score wipes, 10 leave AUTO resolution
    UpdateChecker& updater = UpdateChecker::get();   // v0.1.5: the game keeps itself current
    bool updateVisible = false;       // the one-click update dialog is on screen
    int  updatePanelState = -1;       // the dialog is rebuilt whenever the state moves
    int  aboutPanelState = -1;        // the About page is rebuilt when the state moves (its updater line)
    bool quitForUpdate = false;       // the new installer is running: the game exits

    auto refreshUpdatePanel = [&]() {          // the dialog's look follows the updater state
        Menus::buildUpdate(updatePanel, updater.latestVersion(),
                           updater.state(), updater.progress());
    };
    bool confirmPausedGame = false;   // the confirm froze a RUNNING game: CANCEL resumes it, the YES paths un-freeze too
    bool showSettings = false;        // the settings screen (home page) is showing
    bool showResolution = false;      // the RESOLUTION page (every size, one checked) is showing
    int  resPendingPick = -1;         // v0.1.6: the row clicked while AUTO (the warning holds it until CONTINUE)
    bool scoresCleared = false;       // "SCORES RESET" is showing on the settings screen
#ifdef _WIN32
    const bool canUninstall = std::filesystem::exists(exeFolder() + L"\\unins000.exe");   // installed via the setup exe?
#else
    const bool canUninstall = false;
#endif
    auto refreshSettings = [&]() {    // rebuild it after the volume or mute changed
        if (showSettings) Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel());
    };

    // v0.1.6: applying a size picked on the RESOLUTION page. The old rule
    // ("a pinned size lives in the windowed mode") is gone: a player who
    // picks a size wants to see it, so the game goes fullscreen right away
    // when it is not already, and the choice is saved for the next launch.
    auto applyResPick = [&](int pick) {
        resIndex = pick;
        if (!fullscreen) setFullscreen(true);      // fullscreen is the point of picking a size
        autoFullscreen = fullscreen;               // remembered for the next launch
        Menus::buildResolution(resolutionPanel, resOptions(), resIndex);   // the check mark moves
    };

    bool showKeyBinds = false;        // the KEY BINDS screen is showing
    bool bindsFromPass = false;       // the KEY BINDS screen was opened from the pass menu
    bool bindsFromPause = false;      // v0.1.6: the KEY BINDS screen was opened from the pause menu
                                      // (BACK / Esc then returns to the frozen game's pause menu,
                                      // not to the settings page - there is no settings page here)
    int  rebindSlot = -1;             // action waiting for its new key (-1 = none)
    bool uninstallWarned = false;     // the uninstall warning was read once (the next YES really uninstalls)
    std::string bindNote;             // red note under the binds title ("... IS ALREADY USED FOR ...")

    KeyBinds binds;                   // the player's keyboard bindings
    const std::string keysPath = "main/Data/User_data/keys.txt";
    binds.load(keysPath);             // missing file = the built-in arrows / WASD / P / M
    player.setBinds(&binds);          // the steering keys follow the settings
    auto rebuildBinds = [&]() {       // rebuild the screen after a bind changed
        if (showKeyBinds) Menus::buildKeyBinds(keyBindsPanel, binds, rebindSlot, bindNote);
    };

    WordMode wordMode;
    if (!wordMode.load("main/assets/TxT/PressStart2P-Regular.ttf"))
        return 1;
    wordMode.setTransform(gameMap.getPosition(), gameMap.getScale());
    bool        wordModeActive = false;       // the current game is Word Finding
    bool        snakeModeActive = false;      // the current game is Pac-Snake
    bool        wordModeRequested = false;    // PLAY was pressed on the slot screen
    bool        wordRoundNeeded = false;      // scatter new letters when the round is ready
    std::string roundWord;            // word for the next round ("" = pick a random one)
    int  wordBonus = 0;               // time bonus for the word that was just found
    auto decoyCount = [](int lvl) { return std::min(5, std::max(0, lvl - 1)); };   // wrong letters: 0 on level 1 ... 5
    auto highScorePath = [&]() -> std::string {                                   // each mode has its own high score
        return wordModeActive ? "main/Data/User_data/highscore_word.txt"
             : snakeModeActive ? "main/Data/User_data/highscore_snake.txt"
                               : "main/Data/User_data/highscore.txt";
    };
    auto peekScore = [&](const char* path) {                       // one mode's best, read without
        hud.loadHighScore(path);                                   // disturbing the HUD's own value
        const int v = hud.highScore();
        hud.loadHighScore(highScorePath());
        return v;
    };
    auto curMode = [&]() {                                        // v0.1.7: the mode history is kept per
        return snakeModeActive ? Profile::Mode::Snake              // mode - this is the one the run reports
             : wordModeActive ? Profile::Mode::Word
             : Profile::Mode::Classic;
    };
    auto refreshScoresPage = [&]() {         // the HIGH SCORES page: fresh peeks of all three files
        Menus::buildScores(scoresPanel, peekScore("main/Data/User_data/highscore.txt"),
                           peekScore("main/Data/User_data/highscore_word.txt"),
                           peekScore("main/Data/User_data/highscore_snake.txt"));
    };
    bool        wantSpin = false;             // show the spin before the next word
    bool        skipSpin = false;             // BACK / Enter / Space / Esc skips the spin
    float       spinDoneTimer = 0.f;          // how long the finished word has been showing
    auto wordLength = [](int lvl) { return std::min(10, 4 + lvl); };   // level 1 = 5 letters ... level 6+ = 10

    // Sound settings from the last run (volume and mute)
    audio.setSettingsFile("main/Data/User_data/sound_settings.txt");
    audio.loadSettings();

    float mouseIdle = 0.f;            // seconds since the mouse last moved (hides the pointer in the game)
    float ghostFreeze = 0.f;          // game freezes for a moment when a ghost is eaten
    float eatPause = 0.f;             // tiny pause after every dot
    bool  cutscenePending = false;    // play the intermission cutscene before the next level

    sf::Clock clock;

    // Playing -> Caught (freeze) -> Dying (animation) -> Respawn (pause) -> Playing
    enum class GameState { Loading, Playing, Caught, Dying, Respawn, LevelClear, Ready, GameOver, Title, DeathScreen, Cutscene, WordSpin };
    GameState gameState = GameState::Loading;
    float stateTimer = 0.f;
    int   lives = 3;
    bool  firstStart = true;                       // "PLAYER ONE" only on a new game
    GameState lastState = GameState::Playing;
    bool  levelFlashStarted = false;

    auto spawnPlayer = [&]() {
        player.setPosition(gameMap.getPosition() + sf::Vector2f(112.f, 188.f) * gameMap.getScale());
        player.setDirection(Direction::Left);
    };

    // Scene-change dip: when a whole screen is swapped (game <-> menus, death,
    // level pass, slot machine) the view dips to black and softly releases.
    float dipBlack = 0.f;                       // 1 = fully black, fades out over ~0.22 s
    auto dip = [&]() { dipBlack = 1.f; };
    auto drawDip = [&]() {
        if (dipBlack <= 0.f) return;
        sf::RectangleShape over({800.f, 600.f});          // the world view; the letterbox
                                                          // bars around it are black anyway
        over.setFillColor(sf::Color(0, 0, 0,
                         static_cast<std::uint8_t>(255.f * Motion::easeOutCubic(dipBlack))));
        window.draw(over);
    };

    auto startNewGame = [&]() {
        dip();                                // the menu dissolves into the new run
        audio.stopAll();
        audio.play(Sfx::GameStart);
        loading.setSkin(Skins::selected());   // the level-3 cutscene wears the skin too
        gameMap.setWallColor(Skins::wallColor(Skins::selected()),   // and the maze wears it
                             Skins::wallFlash(Skins::selected()));
        // the scared ghosts too: cookies under COOKIE-MAN, the skin's
        // scared colour for everyone else
        enemies.applySkin(Skins::selected());
        eatSystem.reset();                    // dots back, score 0
        lives = 3;
        level = 1;
        runDeaths = 0;                        // a fresh run: the no-death mission starts over
        pickups.setLevel(1);
        enemies.reset();
        player.revive();
        spawnPlayer();
        trail.reset();                        // a fresh run starts with no tail
        trail.setSolidColor(Skins::tailColor(Skins::selected()));   // the tail wears the skin
        enemies.markNewLevel();
        extraLifeGiven = false;
        paused = false;
        passVisible = false;
        nextLevelRequested = false;
        gameMap.stopFlash();
        firstStart = true;
        stateTimer = 0.f;
        Profile::noteRun(curMode());          // v0.1.7: the history counts every attempt
        gameState = GameState::Ready;
    };

    auto goToMenu = [&]() {
        dip();                                // leaving the maze: a deliberate break
        hud.saveHighScore(highScorePath());
        Profile::save();                      // v0.1.7: the dots and seconds of the quit run land here
        audio.stopAll();
        gameMap.stopFlash();
        paused = false;
        passVisible = false;
        nextLevelRequested = false;
        levelFlashStarted = false;
        title.reset();
        skinPreview = Skins::index(Skins::selected());   // the zone starts at what is worn
        refreshTitle();
        stateTimer = 0.f;
        gameState = GameState::Title;
    };

    auto setPausedState = [&](bool value) {
        if (paused == value) return;
        paused = value;
        audio.setPaused(paused);
        if (paused) Menus::buildPause(pausePanel, audio.volume() / 100.f, audio.muted());
        refreshSettings();
    };

    // The confirm dialogs (exit / restart / back to menu) must never sit over
    // a RUNNING game: freeze the simulation and the sound while they are up,
    // and let CANCEL resume the game exactly where it was. The YES paths only
    // need the sound resumed — setPausedState(false) alone would early-return
    // (paused was never set by the dialog).
    auto pauseBehindConfirm = [&]() {
        if (gameState == GameState::Playing && !paused && !confirmPausedGame) {
            confirmPausedGame = true;
            audio.setPaused(true);
        }
    };
    auto resumeBehindConfirm = [&]() {
        if (confirmPausedGame) {
            confirmPausedGame = false;
            if (!paused) audio.setPaused(false);
        }
    };

    auto changeVolume = [&](float delta) {
        audio.changeVolume(delta);
        audio.play(Sfx::Nav);                    // a little tick per volume step
        if (!showSettings) volumeToast = 1.5f;   // the settings screen shows the volume on its own slider
        if (paused) Menus::buildPause(pausePanel, audio.volume() / 100.f, audio.muted());
        refreshSettings();
    };

    // The KEY BINDS buttons: one per keyboard action, in menu order
    const Menus::Id bindIds[] = {Menus::BtnBindUp, Menus::BtnBindDown, Menus::BtnBindLeft, Menus::BtnBindRight,
                                 Menus::BtnBindAltUp, Menus::BtnBindAltDown, Menus::BtnBindAltLeft, Menus::BtnBindAltRight,
                                 Menus::BtnBindPause, Menus::BtnBindMute};
    const Menus::Id bindRstIds[] = {Menus::BtnBindRUp, Menus::BtnBindRDown, Menus::BtnBindRLeft, Menus::BtnBindRRight,
                                    Menus::BtnBindRAUp, Menus::BtnBindRADown, Menus::BtnBindRALeft, Menus::BtnBindRARight,
                                    Menus::BtnBindRPause, Menus::BtnBindRMute};

    // ---- the SKIN box on the right of the home page ----
    auto drawSkinZoneBack = [&](sf::RenderWindow& target) {
        sf::RectangleShape fill(sf::Vector2f(64.f, 92.f) * gameMap.getScale());
        fill.setPosition(gameMap.getPosition() + sf::Vector2f(158.f, 80.f) * gameMap.getScale());
        fill.setFillColor(sf::Color(4, 8, 36, 214));
        target.draw(fill);
        sf::RectangleShape border(sf::Vector2f(64.f, 92.f) * gameMap.getScale());
        border.setPosition(fill.getPosition());
        border.setFillColor(sf::Color::Transparent);
        border.setOutlineColor(sf::Color(0, 160, 230));
        border.setOutlineThickness(gameMap.getScale());
        target.draw(border);
    };

    // the frame the box shows for a skin: the real movement GIF, mid-chomp;
    // the recolored bodies (cookie blue, bad-man silver) use their copies
    auto zoneTexture = [&](int skinIdx) -> const sf::Texture* {
        const size_t fc = player.moveFrameCount();
        if (fc == 0) return nullptr;
        const size_t f = previewFrame % fc;
        const Skins::Skin sk = Skins::skinAt(skinIdx);
        if (sk == Skins::Skin::CookieMan)
            return previewCookieFrames.empty() ? nullptr
                 : &previewCookieFrames[f % previewCookieFrames.size()];
        if (sk == Skins::Skin::BadMan)
            return previewBadFrames.empty() ? nullptr
                 : &previewBadFrames[f % previewBadFrames.size()];
        return &player.moveFrame(f);
    };

    auto drawPacPreview = [&](sf::RenderWindow& target, int skinIdx, sf::Vector2f center) {
        const sf::Texture* tex = zoneTexture(skinIdx);
        if (!tex) return;
        const Skins::Skin sk = Skins::skinAt(skinIdx);
        const bool locked = !Skins::isUnlocked(sk);
        sf::Sprite s(*tex);
        s.setOrigin({tex->getSize().x / 2.f, tex->getSize().y / 2.f});
        s.setScale({2.6f * gameMap.getScale(), 2.6f * gameMap.getScale()});
        s.setPosition(center);
        if (locked)
            s.setColor(sf::Color(105, 105, 105));            // greyed until it is earned
        target.draw(s);
        if (!locked)
            Skins::drawOverlays(target, sk, center, sf::Angle::Zero,
                                2.6f * gameMap.getScale(), true);
    };

    // The animated preview, clipped to the box while the skins slide over
    auto drawSkinZonePreview = [&](sf::RenderWindow& target) {
        sf::View old = target.getView();
        const sf::Vector2f ts(target.getSize());
        const sf::FloatRect area(gameMap.getPosition() + sf::Vector2f(157.f, 84.f) * gameMap.getScale(),
                                 sf::Vector2f(66.f, 56.f) * gameMap.getScale());
        sf::Vector2f p0(target.mapCoordsToPixel(area.position, old));
        sf::Vector2f p1(target.mapCoordsToPixel(area.position + area.size, old));
        sf::View clip(area);
        clip.setViewport(sf::FloatRect({p0.x / ts.x, p0.y / ts.y},
                                       {(p1.x - p0.x) / ts.x, (p1.y - p0.y) / ts.y}));
        target.setView(clip);

        const sf::Vector2f base =
            gameMap.getPosition() + sf::Vector2f(190.f, 112.f) * gameMap.getScale();
        const float slideDist = 60.f * gameMap.getScale();
        if (slideT < 1.f) {                    // the change: one skin out, the next in
            drawPacPreview(target, slideFrom,
                           base + sf::Vector2f(-slideDir * slideDist * slideT, 0.f));
            drawPacPreview(target, skinPreview,
                           base + sf::Vector2f(slideDir * slideDist * (1.f - slideT), 0.f));
        } else {
            drawPacPreview(target, skinPreview, base);
        }
        target.setView(old);
    };

    auto wearShownSkin = [&]() -> Sfx {      // the skin the zone shows: wear it when unlocked
        const Skins::Skin s = Skins::skinAt(skinPreview);
        Sfx heard = Sfx::Click;
        if (Skins::isUnlocked(s)) {
            Skins::select(s);              // equipped + saved for every future run
            player.setSkin(s);
            hud.setSkin(s);
            loading.setSkin(s);            // the chase scenes wear it immediately
            enemies.applySkin(s);          // the frightened ghosts dress at once too:
                                           // the look follows the selection everywhere,
                                           // not only from the next run on
            gameMap.setWallColor(Skins::wallColor(s),   // and the maze walls repaint at once
                                 Skins::wallFlash(s));
            trail.setSolidColor(Skins::tailColor(s));   // the tail wears it before the run starts
        } else {
            heard = Sfx::Error;            // locked: the low buzz says "not yet"
        }
        refreshTitle();
        return heard;
    };
    auto cycleSkin = [&](int dir) -> Sfx {   // < > in the skin box: look, then wear
        slideFrom = skinPreview;
        slideDir  = dir;
        slideT    = 0.f;                     // the preview slides to the next skin
        skinPreview = (skinPreview + dir + Skins::COUNT) % Skins::COUNT;
        return wearShownSkin();
    };
    // v0.1.6: Ctrl+1..4 on the home menu jumps the box straight to that
    // slot - the same look-then-wear behavior, with the slide running from
    // the skin that showed before. A locked slot still answers the buzz.
    auto showSkinSlot = [&](int slot1to4) -> Sfx {
        const int idx = slot1to4 - 1;                    // the slot's index 0..COUNT-1
        slideFrom = skinPreview;
        slideDir  = (idx > skinPreview) ? 1 : -1;
        slideT    = 0.f;
        skinPreview = idx;
        return wearShownSkin();
    };

    auto announceSkin = [&](Skins::Skin won) { // a mission just completed: celebrate once
        audio.play(Sfx::ExtraLife);
        hud.addPopup(std::string(Skins::displayName(won)) + " UNLOCKED!",
                     {112.f, 120.f}, 3.0f);
        refreshTitle();                // the skin box stops showing the mission
    };

    auto onButton = [&](int id) {
        Sfx uiSfx = Sfx::Click;                  // every press answers; most with a click,
                                                 // some (back, confirm, refused) differently
        for (int i = 0; i < 10; ++i)
            if (id == bindRstIds[i]) {           // the little arrow: put just this action back to default
                const KeyBinds::Action a = static_cast<KeyBinds::Action>(i);
                binds.set(a, KeyBinds::defaultKey(a));
                binds.save(keysPath);
                if (rebindSlot == i) rebindSlot = -1;
                bindNote.clear();
                rebuildBinds();
                audio.play(Sfx::Click);
                return;
            }
        for (int i = 0; i < 10; ++i)
            if (id == bindIds[i]) {              // a bind slot was clicked: listen for the new key
                rebindSlot = i;
                bindNote.clear();
                rebuildBinds();
                audio.play(Sfx::Click);
                return;
            }
        switch (id) {
            case Menus::BtnPlay:
                showModeSelect = true;                 // choose Classic or Word Finding first
                modeComingSoon = false;
                Menus::buildModeSelect(modePanel, false, wordModeUnlocked, snakeModeUnlocked);
                startLock = 0.4f;                      // the same key press must not also pick a mode
                break;
            case Menus::BtnSkip:
                skipSpin = true;
                break;
            case Menus::BtnPlayWord:
                if (slot.finished()) {
                    roundWord = slot.word();
                    wordRoundNeeded = true;
                    wordModeRequested = true;
                    showWordSlot = false;
                    startLock = 0.4f;
                } else {
                    uiSfx = Sfx::Error;            // the reels are still spinning: not yet
                }
                break;
            case Menus::BtnSpin:
                slot.start(wordLength(1));
                Menus::buildWordSlot(slotPanel, false, 0);
                break;
            case Menus::BtnClassic:
                classicRequested = true;
                break;
            case Menus::BtnWordMode:
                modeComingSoon = true;                 // not made yet
                showModeSelect = false;
                showWordSlot = true;
                slot.start(wordLength(1));          // level 1: 5 letters
                Menus::buildWordSlot(slotPanel, false, 0);
                break;
            case Menus::BtnSnakeMode:
                snakeRequested = true;
                break;
            case Menus::BtnUpdateNow: {            // one click: download, run the installer, quit
                const UpdateChecker::State us = updater.state();
                if (us == UpdateChecker::Available || us == UpdateChecker::Failed ||
                    us == UpdateChecker::Revoked) {
                    updater.startDownload();
                    updatePanelState = -1;         // the dialog follows into DOWNLOADING
                }
                break;
            }
            case Menus::BtnUpdateExit:             // a removed version can only be left behind
                Profile::save();                   // v0.1.7: the history lands before the exit
                window.close();
                break;
            case Menus::BtnUpdateLater:
                updater.dismiss();                 // not now - this launch stops asking
                updateVisible = false;
                break;
            case Menus::BtnCheckUpdate:            // the About page: check right now
                updater.recheck();                 // the page's own line shows the verdict
                break;
            case Menus::BtnSkinPrev: uiSfx = cycleSkin(-1); break;
            case Menus::BtnSkinNext: uiSfx = cycleSkin(+1); break;
            case Menus::BtnRetry:
                if (paused) {                          // restart loses the running progress: ask first
                    pauseBehindConfirm();
                    showQuitConfirm = true;
                    confirmWhat = 1;
                    Menus::buildConfirm(quitPanel, "RESTART THE", "GAME?");
                } else {                               // game-over screen: the run is over, restart at once
                    wantSpin = wordModeActive; wordRoundNeeded = true; startNewGame();
                }
                break;
            case Menus::BtnNext:   nextLevelRequested = true; break;
            case Menus::BtnMenu:
                if (paused) {                          // leaving a running game: ask first
                    pauseBehindConfirm();
                    showQuitConfirm = true;
                    confirmWhat = 2;
                    Menus::buildConfirm(quitPanel, "BACK TO THE", "MENU?");
                } else {                               // game over / word found screens: nothing to lose
                    showModeSelect = false; modeComingSoon = false; goToMenu();
                }
                break;
            case Menus::BtnSettings:
                showSettings = true;
                scoresCleared = false;
                Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel());
                break;
            case Menus::BtnQuit:
                pauseBehindConfirm();                  // never decide over a running game
                showQuitConfirm = true;                // ask first
                confirmWhat = 0;
                Menus::buildConfirm(quitPanel, "DO YOU WANT", "TO EXIT?");
                break;
            case Menus::BtnFullscreen:
                setFullscreen(!fullscreen);
                autoFullscreen = fullscreen;               // remembered for the next launch
                refreshSettings();
                break;
            case Menus::BtnResolution:
                showSettings = false;                      // the page replaces the settings screen
                showResolution = true;
                Menus::buildResolution(resolutionPanel, resOptions(), resIndex);
                break;
            case Menus::BtnResetScores:
                showQuitConfirm = true;                // ask first: high scores cannot come back
                confirmWhat = 3;
                Menus::buildConfirm(quitPanel, "RESET ALL", "SCORES?");
                break;
            case Menus::BtnUninstall:
                showQuitConfirm = true;                // first the warning, then the Yes/No question
                confirmWhat = 4;
                uninstallWarned = false;
                Menus::buildUninstallWarning(quitPanel);
                break;
            case Menus::BtnQuitYes:
                uiSfx = Sfx::Confirm;              // YES always sounds like "done"
                showQuitConfirm = false;
                if (confirmWhat == 4 && !uninstallWarned) {    // the warning was read: now ask for real
                    uninstallWarned = true;
                    showQuitConfirm = true;
                    Menus::buildConfirm(quitPanel, "UNINSTALL", "WORD-MAN?");
                } else if (confirmWhat == 1) {                // confirmed: restart the run from level 1
                    resumeBehindConfirm();                    // the frozen game ends here: un-freeze the sound
                    setPausedState(false);
                    wantSpin = wordModeActive;
                    wordRoundNeeded = true;
                    startNewGame();
                } else if (confirmWhat == 2) {         // confirmed: back to the title menu
                    resumeBehindConfirm();             // un-freeze the sound; the menu has its own music
                    setPausedState(false);
                    showModeSelect = false;
                    modeComingSoon = false;
                    goToMenu();
                } else if (confirmWhat == 3) {         // confirmed: wipe every high score
                    std::error_code ec;
                    std::filesystem::remove("main/Data/User_data/highscore.txt", ec);
                    std::filesystem::remove("main/Data/User_data/highscore_word.txt", ec);
                    std::filesystem::remove("main/Data/User_data/highscore_snake.txt", ec);
                    eatSystem.clearScore();            // v0.1.4 fix: the HUD score follows the run
                                                       // score every frame; without zeroing it, the
                                                       // last run's points raised the high score right
                                                       // back (the wipe undid itself)
                    hud.setScore(0);                   // the 1UP score shows 00 again, instantly
                    hud.setHighScore(0);               // and the HUD cannot resurrect an old value:
                                                       // loadHighScore() zeroes itself when the file
                                                       // is missing, so a wipe is always a wipe
                    scoresCleared = true;
                    refreshSettings();
                } else if (confirmWhat == 4) {         // confirmed: run the installer's uninstaller and exit
#ifdef _WIN32
                    ShellExecuteW(nullptr, L"open", (exeFolder() + L"\\unins000.exe").c_str(),
                                  L"/SILENT", nullptr, SW_SHOWNORMAL);
#endif
                    Profile::save();                   // v0.1.7: even the uninstaller's exit flushes
                    window.close();
                } else if (confirmWhat == 5) {         // confirmed: arrows, WASD, P, M again
                    binds.resetDefaults();
                    binds.save(keysPath);
                    rebindSlot = -1;
                    bindNote.clear();
                    rebuildBinds();                    // showKeyBinds is still on — the binds screen returns
                } else if (confirmWhat >= 6 && confirmWhat <= 9) {   // confirmed: wipe the chosen map's best (9 = every map)
                    {
                        const char* file =
                            confirmWhat == 6 ? "main/Data/User_data/highscore.txt"
                          : confirmWhat == 7 ? "main/Data/User_data/highscore_word.txt"
                          : confirmWhat == 8 ? "main/Data/User_data/highscore_snake.txt" : nullptr;
                        std::error_code ec;
                        if (file) std::filesystem::remove(file, ec);
                        else {
                            std::filesystem::remove("main/Data/User_data/highscore.txt", ec);
                            std::filesystem::remove("main/Data/User_data/highscore_word.txt", ec);
                            std::filesystem::remove("main/Data/User_data/highscore_snake.txt", ec);
                        }
                    }
                    eatSystem.clearScore();            // the last run's points cannot raise it right back
                    hud.setScore(0);
                    hud.loadHighScore(highScorePath()); // wiped current map: 00; another map: its own value
                    refreshScoresPage();               // the open page shows 00 right away
                } else if (confirmWhat == 10) {        // v0.1.6: the AUTO warning was read: apply the picked size
                    applyResPick(resPendingPick);      // (goes fullscreen when the game is windowed; the
                                                       // RESOLUTION page is still the screen behind the dialog)
                    resPendingPick = -1;
                } else {
                    Profile::save();                   // v0.1.7: the exit flushes the history first
                    window.close();
                }
                break;
            case Menus::BtnQuitCancel:
                uiSfx = Sfx::Back;
                showQuitConfirm = false;
                resumeBehindConfirm();                 // CANCEL = back into the running game
                break;
            case Menus::BtnInfo:   showInfo = true;  break;
            case Menus::BtnAbout:  showAbout = true; break;
            case Menus::BtnAboutBack: uiSfx = Sfx::Back; showAbout = false; break;
            case Menus::BtnScores:                 // the top-bar HIGH SCORE: every map's best run
                showScores = true;
                refreshScoresPage();
                break;
            case Menus::BtnScoresBack: uiSfx = Sfx::Back; showScores = false; break;
            case Menus::BtnProfile:                // v0.1.7: the career page the history system keeps
                profileShared = false;
                Menus::buildProfile(profilePanel);
                showProfile = true;
                break;
            case Menus::BtnProfileCorner:          // v0.1.7: the person icon in the top-left of every
                                                   // page - straight to the career page, pause included:
                                                   // its BACK returns wherever the icon was clicked
                profileShared = false;
                Menus::buildProfile(profilePanel);
                showProfile = true;
                break;
            case Menus::BtnProfileShare:           // v0.1.7: the share sheet - the clipboard route
                                                   // and the app rows live there now
                Menus::buildShare(sharePanel);
                showShare = true;
                break;
            case Menus::BtnShareCopy:              // the offline route: the whole career card onto
                                                   // the clipboard, then back to the answering page
                sf::Clipboard::setString(Profile::shareText());
                showShare = false;
                profileShared = true;
                Menus::buildProfile(profilePanel, true);
                break;
            case Menus::BtnShareWhatsapp:          // the card into a chat: wa.me opens WhatsApp
                                                   // with the text pre-filled
                openUrl("https://wa.me/?text=" + urlEncode(Profile::shareText()));
                break;
            case Menus::BtnShareTelegram:          // the card and the repo link into a Telegram chat
                openUrl("https://t.me/share/url?url=" + urlEncode(kRepoUrl) +
                        "&text=" + urlEncode(Profile::shareText()));
                break;
            case Menus::BtnShareTwitter:           // the short line as a post (the whole card is
                                                   // beyond a tweet; the summary keeps the
                                                   // headline, the best levels and the link)
                openUrl("https://twitter.com/intent/tweet?text=" + urlEncode(Profile::shareSummary()));
                break;
            case Menus::BtnShareFacebook:          // the repo link itself (the sharer takes a URL)
                openUrl("https://www.facebook.com/sharer/sharer.php?u=" + urlEncode(kRepoUrl));
                break;
            case Menus::BtnShareReddit:            // the repo link with the short line as the title
                openUrl("https://www.reddit.com/submit?url=" + urlEncode(kRepoUrl) +
                        "&title=" + urlEncode(Profile::shareSummary()));
                break;
            case Menus::BtnShareEmail:             // the card as the message body
                openUrl("mailto:?subject=" + urlEncode("MY WORD-MAN PROFILE") +
                        "&body=" + urlEncode(Profile::shareText()));
                break;
            case Menus::BtnShareBack: uiSfx = Sfx::Back; showShare = false; break;
            case Menus::BtnProfileBack: uiSfx = Sfx::Back; showProfile = false; profileShared = false; break;
            case Menus::BtnResetClassic:           // one map's best: ask first, scores never come back
                showQuitConfirm = true;
                confirmWhat = 6;
                Menus::buildConfirm(quitPanel, "RESET CLASSIC", "SCORE?");
                break;
            case Menus::BtnResetWord:
                showQuitConfirm = true;
                confirmWhat = 7;
                Menus::buildConfirm(quitPanel, "RESET WORD FINDING", "SCORE?");
                break;
            case Menus::BtnResetSnake:
                showQuitConfirm = true;
                confirmWhat = 8;
                Menus::buildConfirm(quitPanel, "RESET PAC-SNAKE", "SCORE?");
                break;
            case Menus::BtnResetAllScores:         // the same wipe the Settings screen offers
                showQuitConfirm = true;
                confirmWhat = 9;
                Menus::buildConfirm(quitPanel, "RESET ALL", "SCORES?");
                break;
            case Menus::BtnSkinInfo:               // the (i) on a locked skin: its mission page
                Menus::buildSkinInfo(skinInfoPanel, Skins::skinAt(skinPreview));
                showSkinInfo = true;
                break;
            case Menus::BtnSkinInfoBack: uiSfx = Sfx::Back; showSkinInfo = false; break;
            case Menus::BtnModeInfoWord:           // a locked mode row's (i): its unlock rule
                Menus::buildModeInfo(modeInfoPanel, Menus::MiWord);
                showModeInfo = true;
                break;
            case Menus::BtnModeInfoSnake:
                Menus::buildModeInfo(modeInfoPanel, Menus::MiSnake);
                showModeInfo = true;
                break;
            case Menus::BtnModeInfoSoon:           // the COMING SOON slot's (i): the page only says COMING SOON!!
                Menus::buildModeInfo(modeInfoPanel, Menus::MiSoon);
                showModeInfo = true;
                break;
            case Menus::BtnModesInfoBack: uiSfx = Sfx::Back; showModeInfo = false; break;
            case Menus::BtnKeyBinds:
                showKeyBinds = true;                   // the rebind screen — from settings, pause or mid-game
                showSettings = false;
                bindsFromPass = (gameState == GameState::LevelClear && passVisible);
                bindsFromPause = paused && !bindsFromPass;   // v0.1.6: opened over the pause menu
                rebindSlot = -1;
                bindNote.clear();
                rebuildBinds();
                break;
            case Menus::BtnBindsReset:
                showQuitConfirm = true;                // ask first: every custom key goes back to default
                confirmWhat = 5;
                Menus::buildConfirm(quitPanel, "RESET ALL", "BINDS?");
                break;
            case Menus::BtnAboutSrc:  openUrl("https://github.com/L-Malakar/Wordman"); break;
            case Menus::BtnAboutZip:  openUrl("https://github.com/L-Malakar/Wordman/archive/refs/heads/main.zip"); break;
            case Menus::BtnAboutBug:  openUrl("https://github.com/L-Malakar/Wordman/issues/new?template=bug_report.yml"); break;
            case Menus::BtnAboutFeat: openUrl("https://github.com/L-Malakar/Wordman/issues/new?template=feature_request.yml"); break;
            case Menus::BtnAboutDev:  openUrl("https://github.com/L-Malakar"); break;
            case Menus::BtnHelp:      openUrl(kHelpUrl);   // the F1 page, clickable
                                      break;
            case Menus::BtnBack:   uiSfx = Sfx::Back;
                if (showWordSlot) {
                    showWordSlot = false;
                    showModeSelect = true;
                    modeComingSoon = false;
                    Menus::buildModeSelect(modePanel, false, wordModeUnlocked, snakeModeUnlocked);
                } else {
                    const bool fromBinds = showKeyBinds;
                    const bool backToPass = bindsFromPass;
                    const bool backToPause = bindsFromPause;   // v0.1.6: return to the pause menu
                    const bool fromRes = showResolution;
                    showInfo = false; showModeSelect = false; modeComingSoon = false; showSettings = false; showKeyBinds = false;
                    showResolution = false;
                    bindsFromPass = false;
                    bindsFromPause = false;
                    if ((fromBinds && !backToPass && !backToPause) || fromRes) {   // the binds and RESOLUTION screens return
                        showSettings = true;                       // to the settings; opened from the pass
                        scoresCleared = false;                     // menu or the pause menu, the binds
                        Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel());   // screen just closes there
                    }
                }
                break;
            case Menus::BtnPause:  if (gameState == GameState::Playing) setPausedState(true); break;
            case Menus::BtnResume: setPausedState(false); break;
            case Menus::BtnMute:
                audio.toggleMute();
                refreshSettings();
                Menus::buildPause(pausePanel, audio.volume() / 100.f, audio.muted());
                break;
            default:                             // the RESOLUTION page's rows: one id per choice (device-built)
                if (id >= Menus::BtnResPick && id < Menus::BtnResPick + static_cast<int>(resChoices.size())) {
                    const int pick = id - Menus::BtnResPick;
                    if (pick != resIndex) {
                        if (resIndex == 0) {                 // v0.1.6: leaving AUTO gets the uninstall-style
                            showQuitConfirm = true;          // warning first - the change is optional, the
                            confirmWhat = 10;                // player reconsiders; CONTINUE applies the pick
                            resPendingPick = pick;
                            Menus::buildResAutoWarning(quitPanel);
                            break;
                        }
                        applyResPick(pick);                // pinned -> pinned: apply at once (fullscreen when windowed)
                    }
                    Menus::buildResolution(resolutionPanel, resOptions(), resIndex);   // the check mark moves
                }
                break;
        }
        audio.play(uiSfx);                       // the press is answered (Click, Back, Confirm or Error)
    };

    // The screen that receives mouse clicks right now
    auto activePanel = [&]() -> Panel* {
        if (updateVisible) return &updatePanel;    // the update dialog is modal
        if (showQuitConfirm) return &quitPanel;
        if (showKeyBinds) return &keyBindsPanel;
        if (showResolution) return &resolutionPanel;   // the RESOLUTION page is the click target while it is up
        if (showSettings) return &settingsPanel;
        if (showAbout) return &aboutPanel;
        if (showShare) return &sharePanel;         // v0.1.7: the share sheet sits over the PROFILE page
        if (showProfile) return &profilePanel;     // v0.1.7: the PROFILE page sits over HIGH SCORES
        if (showScores) return &scoresPanel;       // the HIGH SCORES page (title only)
        if (showSkinInfo) return &skinInfoPanel;   // a locked skin's mission page (title only)
        if (showModeInfo) return &modeInfoPanel;   // the SELECT MODE (i) page (mode select stays behind it)
        if (paused) return &pausePanel;
        switch (gameState) {
            case GameState::Title:       return showWordSlot ? &slotPanel : (showModeSelect ? &modePanel : (showInfo ? &infoPanel : &titlePanel));
            case GameState::WordSpin:    return &spinPanel;
            case GameState::Playing:     return &hudPanel;
            case GameState::DeathScreen: return &deathPanel;
            case GameState::LevelClear:  return passVisible ? &passPanel : nullptr;
            default:                     return nullptr;
        }
    };

    // ---- Gamepad in the menus ----
    int joyX = 0, joyY = 0;                  // last stick / D-pad direction (-1, 0, 1): react once per push

    auto menuDir = [&](int dx, int dy) {     // arrows / stick: one spatial step
        Panel* nav = activePanel();
        if (nav && nav != &hudPanel && nav->keyDir(dx, dy))
            audio.play(Sfx::Nav);                // the highlight moves with a tiny tick
    };

    auto menuConfirm = [&]() {               // A: use the highlighted button, or the screen's main action
        Panel* nav = activePanel();
        if (nav && nav != &hudPanel && nav->focusedId() > 0) {
            int id = nav->focusedId();
            startLock = std::max(startLock, 0.4f);
            onButton(id);
            return;
        }
        if (showQuitConfirm) return;
        if (showKeyBinds) return;              // the binds screen: A only works its own buttons,
                                               // never "next level" behind it
        if (showShare || showProfile) return;  // v0.1.7: the career page and its share sheet - A only
                                               // works their own buttons, never RESUME/RETRY behind them
        if (gameState == GameState::Loading || gameState == GameState::Cutscene) skipLoading = true;
        else if (gameState == GameState::WordSpin) skipSpin = true;
        else if (paused) setPausedState(false);
        else if (gameState == GameState::DeathScreen) {   // v0.1.5 fix: ENTER retry rolls the word slot, like RETRY
            wantSpin = wordModeActive; wordRoundNeeded = true; startNewGame();
        }
        else if (gameState == GameState::LevelClear && passVisible) nextLevelRequested = true;
        else if (gameState == GameState::Title && startLock <= 0.f) {
            if (showWordSlot) { if (slot.finished()) onButton(Menus::BtnPlayWord); }
            else if (showModeSelect) classicRequested = true;
            else if (!showInfo && !showSettings && !showResolution && !showAbout && !showScores && !showProfile) onButton(Menus::BtnPlay);
        }
    };

    auto menuBack = [&]() {                  // B: one step back
        const bool menuScreen = showQuitConfirm || showKeyBinds || showSettings || showResolution ||
                                showModeSelect || showInfo || showAbout || showScores || showProfile || showShare;
        if (menuScreen) audio.play(Sfx::Back);   // a screen closes: falling tone
        if (showQuitConfirm)      { showQuitConfirm = false; resumeBehindConfirm(); }
        else if (showKeyBinds)    { const bool backToPass = bindsFromPass;
                                    const bool backToPause = bindsFromPause;   // v0.1.6: back into the pause menu
                                    showKeyBinds = false; bindsFromPass = false; bindsFromPause = false;
                                    if (!backToPass && !backToPause) { showSettings = true; scoresCleared = false;
                                        Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel()); } }
        else if (showResolution)  { showResolution = false; showSettings = true; scoresCleared = false;
                                    Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel()); }
        else if (showSettings)    showSettings = false;
        else if (showWordSlot)    onButton(Menus::BtnBack);
        else if (showModeSelect)  { showModeSelect = false; modeComingSoon = false; }
        else if (showInfo)        showInfo = false;
        else if (showAbout)       showAbout = false;
        else if (showShare)       showShare = false;    // v0.1.7: the sheet closes back into the PROFILE page
        else if (showProfile)     { showProfile = false; profileShared = false; }   // v0.1.7: back into HIGH SCORES (or wherever the corner opened it)
        else if (showScores)      showScores = false;
        else if (showModeInfo)    showModeInfo = false;
        else if (showSkinInfo)    showSkinInfo = false;
        else if (paused)          setPausedState(false);
        else if (gameState == GameState::WordSpin) skipSpin = true;
        else if (gameState == GameState::Loading || gameState == GameState::Cutscene) skipLoading = true;
    };

    while (window.isOpen())
    {
        float dt = std::min(clock.restart().asSeconds(), 0.05f);
        float realDt = dt;

        // v0.1.6 fix: the deferred display change - the frame's one safe point
        // for (re)creating the OS window. Nothing here runs inside SFML's own
        // event delivery any more, so a fullscreen/resolution switch cannot
        // crash the event loop or strand the mouse mid-click.
        if (pendingDisplay >= 0) {
            const bool wantFs = pendingDisplay == 1;
            pendingDisplay = -1;
            applyDisplay(wantFs, resolveWindowedSize());
            displayGrace = 1.5f;               // the switch blurs focus for a moment: no auto-pause on it
            for (Panel* p : {&titlePanel, &hudPanel, &pausePanel, &deathPanel, &passPanel,
                             &quitPanel, &settingsPanel, &resolutionPanel, &updatePanel})
                p->mouseReleased();            // a slider drag never survives the switch
        }
        if (displayGrace > 0.f) displayGrace -= realDt;

        {   // v0.1.5: the background update check reports in (never blocks a frame)
            updater.expireStaleCheck();            // an offline check cannot hang on CHECKING forever
            const UpdateChecker::State us = updater.state();
            if (us == UpdateChecker::Ready && !quitForUpdate) {
                quitForUpdate = true;          // the new installer is on screen: leave the game
                Profile::save();               // v0.1.7: the update's exit keeps the history too
                window.close();
            }
            // A revoked version ignores LATER: the dialog cannot be dismissed,
            // the game is not playable until it moves to the release that remains.
            updateVisible = us == UpdateChecker::Revoked ||
                            (!updater.dismissed() &&
                            (us == UpdateChecker::Available || us == UpdateChecker::Downloading ||
                             (us == UpdateChecker::Failed && !updater.latestVersion().empty())));
            const int key = int(us) * 1000 + updater.progress();
            if (updateVisible && key != updatePanelState) {
                updatePanelState = key;
                refreshUpdatePanel();          // the texts follow the download progress
            }
            {   // the About page's updater line follows the state live (v0.1.5:
                // its CHECK FOR UPDATES button re-runs the check on demand)
                const int auKey = showAbout ? int(us) : -1;
                if (auKey != aboutPanelState) {
                    aboutPanelState = auKey;
                    if (showAbout) Menus::buildAbout(aboutPanel, updater.latestVersion(), us,
                                                 us == UpdateChecker::Failed &&
                                                 updater.latestVersion().empty());
                }
            }
        }

        // When the screen on display changes, start with no button highlighted
        {
            static Panel* lastPanel = nullptr;
            Panel* cur = activePanel();
            const bool overlayIn  = cur == &skinInfoPanel || cur == &modeInfoPanel;
            const bool overlayOut = lastPanel && !overlayIn
                && (lastPanel == &skinInfoPanel || lastPanel == &modeInfoPanel);
            if (cur != lastPanel) {
                if (cur) {
                    cur->resetFocus();
                    // The (i) overlay pages are a quick fade on top of the screen
                    // behind them: the page itself never slides in, and closing one
                    // does not replay the hidden screen's slide-in either - the
                    // fade is the whole transition, so it stays short.
                    if (!overlayIn && !overlayOut) cur->show();
                }
                lastPanel = cur;
            }
            if (cur) cur->update(realDt);         // hover/focus easing on REAL time (menus animate while paused)
        }                      // keeps running while the game is paused
        if (dipBlack > 0.f) dipBlack = std::max(0.f, dipBlack - realDt / 0.22f);   // the scene dip releases
        if (paused || confirmPausedGame) dt = 0.f;   // the confirm dialog freezes the game too
        if (volumeToast > 0.f) {
            volumeToast -= realDt;
            volumeToastAge += realDt;                 // the fade-in plays once per appearance;
            if (volumeToast <= 0.f) volumeToastAge = 0.f;   // volume changes never replay it
        }
        mouseIdle += realDt;
        skinInfoFade = Motion::approach(skinInfoFade, showSkinInfo ? 1.f : 0.f, 18.f, realDt);  // the (i) box: quick fade in AND out (18 = twice the old speed)
        modeInfoFade = Motion::approach(modeInfoFade, showModeInfo ? 1.f : 0.f, 18.f, realDt);  // the SELECT MODE (i) box: the same quick fade
        if (showSettings) { volumeToast = 0.f; volumeToastAge = 0.f; }   // the settings screen shows the volume itself
        if (startLock > 0.f) startLock -= dt;
        gameMap.update(dt);   // runs the maze flash

        while (const std::optional event = window.pollEvent())
        {
            if (gameState == GameState::Loading) {
                const auto* skipKey = event->getIf<sf::Event::KeyPressed>();
                if ((skipKey && (skipKey->code == sf::Keyboard::Key::Enter ||
                                 skipKey->code == sf::Keyboard::Key::Space ||
                                 skipKey->code == sf::Keyboard::Key::Escape)) ||
                    event->is<sf::Event::MouseButtonPressed>())
                    skipLoading = true;
            }

            if (gameState == GameState::Cutscene) {
                const auto* cutKey = event->getIf<sf::Event::KeyPressed>();
                if ((cutKey && (cutKey->code == sf::Keyboard::Key::Enter ||
                                cutKey->code == sf::Keyboard::Key::Space ||
                                cutKey->code == sf::Keyboard::Key::Escape)) ||
                    event->is<sf::Event::MouseButtonPressed>())
                    skipLoading = true;
            }

            if (event->is<sf::Event::MouseMoved>() || event->is<sf::Event::MouseButtonPressed>())
                mouseIdle = 0.f;

            if (event->is<sf::Event::Closed>())               // the window X = the QUIT button (asks first)
                onButton(Menus::BtnQuit);

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                // KEY BINDS: while a slot waits for its new key, that key is captured
                // here and nothing else on this screen reacts to it
                bool rebindConsumed = false;
                if (showKeyBinds && rebindSlot >= 0) {
                    rebindConsumed = true;
                    if (key->code == sf::Keyboard::Key::Escape) {    // Esc is reserved: cancel the rebind
                        rebindSlot = -1;
                        audio.play(Sfx::Back);
                    } else if (key->code != sf::Keyboard::Key::Unknown) {
                        int clash = -1;                  // one key, one job: refuse duplicates
                        for (int j = 0; j < KeyBinds::ACTION_COUNT; ++j)
                            if (j != rebindSlot && binds.is(static_cast<KeyBinds::Action>(j), key->code)) clash = j;
                        if (clash >= 0) {
                            bindNote = std::string(KeyBinds::keyName(key->code)) + " IS ALREADY USED FOR "
                                     + KeyBinds::actionName(static_cast<KeyBinds::Action>(clash));
                            audio.play(Sfx::Error);      // refused: the low buzz
                        } else {
                            binds.set(static_cast<KeyBinds::Action>(rebindSlot), key->code);
                            binds.save(keysPath);        // the choice survives a restart
                            bindNote.clear();
                            audio.play(Sfx::Click);      // captured
                        }
                        rebindSlot = -1;
                    }
                    rebuildBinds();
                }
                if (gameState == GameState::WordSpin &&
                    (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space ||
                     key->code == sf::Keyboard::Key::Escape))
                    skipSpin = true;

                // Menu keys: arrows move the highlight SPATIALLY (Up/Down stay in
                // their column, Left/Right stay in their row), Tab steps through
                // the buttons, Enter uses the highlighted one
                bool enterConsumed = false;
                {
                    Panel* nav = activePanel();
                    if (nav == &hudPanel || rebindConsumed) nav = nullptr;   // playing steers Pac-Man; rebinding captures the key
                    if (nav) {
                        using NavKey = sf::Keyboard::Key;
                        const bool left  = key->code == NavKey::Left;
                        const bool right = key->code == NavKey::Right;
                        const bool up    = key->code == NavKey::Up;
                        const bool down  = key->code == NavKey::Down;

                        // Left/Right are volume keys ONLY on the pause and settings
                        // screens themselves. The screens opened FROM them (the Yes/No
                        // dialogs, KEY BINDS) keep those flags set behind the overlay:
                        // testing the flags used to hijack the arrows for volume there
                        // instead of moving the highlight
                        const bool volumeArrows = nav == &pausePanel || nav == &settingsPanel;
                        if (volumeArrows && (left || right) && !audio.muted())   // muted: the arrows navigate instead
                            changeVolume(right ? 5.f : -5.f);          // pause/settings themselves: left/right = volume
                        else if (up)    menuDir(0, -1);
                        else if (down)  menuDir(0, +1);
                        else if (left)  menuDir(-1, 0);
                        else if (right) menuDir(+1, 0);
                        else if (key->code == NavKey::Tab) {
                            nav->keyNavigate(key->shift ? -1 : +1);    // Tab cycles, Shift+Tab backwards
                            audio.play(Sfx::Nav);
                        }
                        else if (key->code == NavKey::Enter && !key->alt && nav->focusedId() > 0) {
                            int id = nav->focusedId();
                            enterConsumed = true;
                            startLock = std::max(startLock, 0.4f);  // Enter must not also start the game
                            onButton(id);
                        }
                    }
                }
                if (!rebindConsumed &&
                    (key->code == sf::Keyboard::Key::F11 ||
                     (key->code == sf::Keyboard::Key::Enter && key->alt)))
                    { setFullscreen(!fullscreen); autoFullscreen = fullscreen; refreshSettings();
                      audio.play(Sfx::Click); }        // same answer as the FULLSCREEN button
                // v0.1.6: F1 opens the HELP page on the game's GitHub - from
                // the menus and mid-run alike. The browser steals the focus,
                // and the auto-pause freezes a running game until the window
                // is focused again (the same thing Alt-Tab does).
                if (!rebindConsumed && key->code == sf::Keyboard::Key::F1) {
                    openUrl(kHelpUrl);
                    audio.play(Sfx::Click);
                }
                // v0.1.6: Ctrl+1..4 selects the matching skin slot on the
                // home menu - the same look-then-wear slide the < > arrows
                // play; a locked slot still answers with its buzz. Only on
                // the bare home screen (no page covers the skin box) and
                // never while a rebind waits for its key.
                if (!rebindConsumed && key->control && gameState == GameState::Title &&
                    !showWordSlot && !showModeSelect && !showInfo && !showAbout &&
                    !showScores && !showProfile && !showShare && !showSkinInfo && !showModeInfo && !showQuitConfirm &&
                    !showSettings && !showResolution && !showKeyBinds && !updateVisible) {
                    int slot = 0;
                    using K = sf::Keyboard::Key;
                    switch (key->code) {
                        case K::Num1: case K::Numpad1: slot = 1; break;
                        case K::Num2: case K::Numpad2: slot = 2; break;
                        case K::Num3: case K::Numpad3: slot = 3; break;
                        case K::Num4: case K::Numpad4: slot = 4; break;
                        default: break;
                    }
                    if (slot > 0 && slot != skinPreview + 1)   // the slot already shows: nothing to slide
                        audio.play(showSkinSlot(slot));
                }
                if (!rebindConsumed &&
                    binds.is(KeyBinds::Action::Pause, key->code) &&
                    gameState == GameState::Playing && !showQuitConfirm &&
                    !showProfile && !showShare) {             // v0.1.7: P never unpauses under the career
                                                              // page or its share sheet
                    paused = !paused;
                    audio.setPaused(paused);
                    if (paused) Menus::buildPause(pausePanel, audio.volume() / 100.f, audio.muted());
                }
                if (!rebindConsumed && binds.is(KeyBinds::Action::Mute, key->code)) {
                    audio.toggleMute();
                    refreshSettings();
                    if (!showSettings) volumeToast = 1.5f;   // the settings screen shows the volume itself
                    if (paused) Menus::buildPause(pausePanel, audio.volume() / 100.f, audio.muted());
                }
                if (!rebindConsumed && !audio.muted() && (key->code == sf::Keyboard::Key::Hyphen || key->code == sf::Keyboard::Key::Subtract)) changeVolume(-5.f);   // muted: the volume stays frozen
                if (!rebindConsumed && !audio.muted() && (key->code == sf::Keyboard::Key::Equal  || key->code == sf::Keyboard::Key::Add))      changeVolume(5.f);
                if (gameState == GameState::Title && showModeSelect && startLock <= 0.f && !enterConsumed) {
                    if (key->code == sf::Keyboard::Key::Enter && !key->alt) classicRequested = true;
                    if (key->code == sf::Keyboard::Key::Escape) {
                        showModeSelect = false;
                        modeComingSoon = false;
                        audio.play(Sfx::Back);
                    }
                }
                if (key->code == sf::Keyboard::Key::Enter && !key->alt && !enterConsumed &&
                    showWordSlot && slot.finished() && startLock <= 0.f)
                    onButton(Menus::BtnPlayWord);
                if (key->code == sf::Keyboard::Key::Escape && showWordSlot) {
                    showWordSlot = false;
                    showModeSelect = true;
                    Menus::buildModeSelect(modePanel, false, wordModeUnlocked, snakeModeUnlocked);
                    audio.play(Sfx::Back);
                }
                {
                    bool escConsumed = false;
                    if (key->code == sf::Keyboard::Key::Escape && showQuitConfirm) {
                        showQuitConfirm = false;       // Esc = cancel the confirm
                        resumeBehindConfirm();         // ...and the frozen game runs again
                        escConsumed = true;
                        audio.play(Sfx::Back);
                    }
                    // v0.1.6 fix: every branch below tests escConsumed - one Esc
                    // press closes ONE layer. Before, Esc on a dialog opened from
                    // the RESOLUTION/SETTINGS/BINDS screen also closed that screen
                    // in the same press (the warning jumped two screens back).
                    if (key->code == sf::Keyboard::Key::Escape && showResolution && !escConsumed) {
                        showResolution = false;          // the RESOLUTION page hands back to the settings
                        showSettings = true;
                        scoresCleared = false;
                        Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel());
                        escConsumed = true;
                        audio.play(Sfx::Back);
                    }
                    if (key->code == sf::Keyboard::Key::Escape && showSettings && !escConsumed) {
                        showSettings = false;
                        audio.play(Sfx::Back);
                    }
                    if (key->code == sf::Keyboard::Key::Escape && showKeyBinds && !rebindConsumed && !escConsumed) {
                        const bool backToPass = bindsFromPass;
                        const bool backToPause = bindsFromPause;   // v0.1.6: Esc returns to the pause menu too
                        showKeyBinds = false;          // Esc leaves the binds screen where it came from
                        bindsFromPass = false;
                        bindsFromPause = false;
                        if (!backToPass && !backToPause) {
                            showSettings = true;
                            scoresCleared = false;
                            Menus::buildSettings(settingsPanel, audio.volume() / 100.f, audio.muted(), fullscreen, scoresCleared, canUninstall, resolutionLabel());
                        }
                        escConsumed = true;
                        audio.play(Sfx::Back);
                    }
                    if (key->code == sf::Keyboard::Key::Escape && showInfo && !escConsumed) {
                        showInfo = false;
                        audio.play(Sfx::Back);
                    }
                    if (key->code == sf::Keyboard::Key::Escape && showAbout && !escConsumed) {
                        showAbout = false;
                        audio.play(Sfx::Back);
                    }
                    if (key->code == sf::Keyboard::Key::Escape && showScores && !escConsumed) {
                        showScores = false;            // Esc leaves the scores page too
                        audio.play(Sfx::Back);
                    }
                    // v0.1.7: Esc leaves the share sheet first - one Esc, one
                    // layer, back into the PROFILE page the sheet came from.
                    if (key->code == sf::Keyboard::Key::Escape && showShare && !escConsumed) {
                        showShare = false;
                        escConsumed = true;
                        audio.play(Sfx::Back);
                    }
                    // v0.1.7: Esc leaves the PROFILE page - wherever the corner
                    // opened it from (pause included: one Esc, one layer, and the
                    // frozen game stays frozen underneath).
                    if (key->code == sf::Keyboard::Key::Escape && showProfile && !escConsumed) {
                        showProfile = false;
                        profileShared = false;
                        escConsumed = true;
                        audio.play(Sfx::Back);
                    }
                    if (key->code == sf::Keyboard::Key::Escape && !escConsumed) {
                        if (paused) setPausedState(false);
                        else if (gameState == GameState::Playing) setPausedState(true);
                    }
                }
                if (key->code == sf::Keyboard::Key::Enter && !key->alt && !enterConsumed &&
                    !showQuitConfirm && !showKeyBinds && !showShare && !showProfile) {   // Enter = the main button (never behind
                                                                                         // the binds screen, the career page or its sheet)
                    if (paused) setPausedState(false);
                    else if (gameState == GameState::DeathScreen) {   // ENTER / gamepad A retry: roll the word slot too
                        wantSpin = wordModeActive; wordRoundNeeded = true; startNewGame();
                    }
                    else if (gameState == GameState::LevelClear && passVisible) nextLevelRequested = true;
                }
            }

            if (const auto* jb = event->getIf<sf::Event::JoystickButtonPressed>()) {
                if (jb->button == 0)      menuConfirm();                          // A
                else if (jb->button == 1) menuBack();                             // B
                else if (jb->button == 7 && !showQuitConfirm && !showProfile && !showShare) {   // Start: pause / resume
                    if (paused) setPausedState(false);
                    else if (gameState == GameState::Playing) setPausedState(true);
                }
            }

            if (const auto* jm = event->getIf<sf::Event::JoystickMoved>()) {
                using Axis = sf::Joystick::Axis;
                int dx = joyX, dy = joyY;
                if (jm->axis == Axis::X || jm->axis == Axis::PovX)
                    dx = jm->position < -50.f ? -1 : (jm->position > 50.f ? 1 : 0);
                if (jm->axis == Axis::Y)
                    dy = jm->position < -50.f ? -1 : (jm->position > 50.f ? 1 : 0);
                if (jm->axis == Axis::PovY)                       // D-pad: up is positive
                    dy = jm->position > 50.f ? -1 : (jm->position < -50.f ? 1 : 0);

                if (dx != joyX) {
                    joyX = dx;
                    if (dx != 0) {
                        const Panel* dxNav = activePanel();          // same rule as the keyboard arrows:
                        if (dxNav == &pausePanel || dxNav == &settingsPanel)
                            changeVolume(dx > 0 ? 5.f : -5.f);       // pause/settings themselves: left/right = volume
                        else                        menuDir(dx, 0);  // overlays (dialogs, binds) navigate
                    }
                }
                if (dy != joyY) {
                    joyY = dy;
                    if (dy != 0) menuDir(0, dy);
                }
            }

            if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>();
                wheel && !audio.muted())                 // wheel events only; muted freezes the volume too
                changeVolume(wheel->delta > 0.f ? 5.f : -5.f);

            Panel* panel = activePanel();
            if (panel) panel->setSliderLocked(audio.muted());   // muted: the volume bar freezes (no drag, no change)
            if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                if (panel) {
                    panel->mouseMoved(window.mapPixelToCoords(moved->position));
                    if ((paused || showSettings) && panel->sliderDragging())
                        audio.setVolume(panel->sliderValue() * 100.f, false);   // saved when the mouse is released
                }
            }
            if (const auto* press = event->getIf<sf::Event::MouseButtonPressed>()) {
                // v0.1.5: the volume toast is clickable - one click mutes or
                // un-mutes, the same swap the SOUND button makes. The toast
                // swallows the click so nothing underneath reacts to it.
                const bool toastClick = press->button == sf::Mouse::Button::Left
                    && volumeToast > 0.f && !showSettings
                    && hudPanel.volumeToastHit(window.mapPixelToCoords(press->position));
                if (toastClick) {
                    audio.toggleMute();
                    volumeToast = 1.5f;    // stay up so the MUTED/VOLUME swap is visible
                    if (paused) Menus::buildPause(pausePanel, audio.volume() / 100.f, audio.muted());
                }
                if (panel && press->button == sf::Mouse::Button::Left && !toastClick) {
                    int id = panel->mousePressed(window.mapPixelToCoords(press->position));
                    if ((paused || showSettings) && panel->sliderDragging())
                        audio.setVolume(panel->sliderValue() * 100.f, false);   // saved when the mouse is released
                    if (id > 0) onButton(id);
                }
            }
            if (event->is<sf::Event::MouseButtonReleased>()) {
                if (settingsPanel.sliderDragging() || pausePanel.sliderDragging())
                    audio.saveSettings();                 // save once, when the slider is let go
                settingsPanel.mouseReleased();
                titlePanel.mouseReleased(); hudPanel.mouseReleased(); pausePanel.mouseReleased();
                deathPanel.mouseReleased(); passPanel.mouseReleased(); updatePanel.mouseReleased();
            }

            if (const auto* resized = event->getIf<sf::Event::Resized>())
                applyLetterbox(window, resized->size);
        }

        // Auto-pause: the window lost focus (Alt-Tab, another window opened,
        // the About page opened a link in the browser). The game freezes
        // exactly like a manual pause until the player resumes it.
        // v0.1.6 fix: a display switch itself blurs the window for a moment
        // (the old fullscreen window dies, the new one takes over) - the game
        // used to auto-pause right after every fullscreen/resolution change.
        if (!window.hasFocus() && displayGrace <= 0.f &&
            gameState == GameState::Playing && !paused &&
            !showQuitConfirm)                    // the confirm already froze everything
            setPausedState(true);

        player.handleInput();

        // Level difficulty (speeds, scared time, Blinky's speed-up)
        const LevelConfig cfg = levelConfig(level);
        const float topSpeed = 75.f;                          // map pixels per second at 100%
        enemies.setDifficulty(level, cfg, topSpeed, eatSystem.foodLeft() + eatSystem.powerLeft());
        player.setSpeed((enemies.anyFrightened() ? cfg.pacFrightSpeed : cfg.pacSpeed)
                        * topSpeed * gameMap.getScale());

        // Ghost-eaten freeze and the tiny pause after every dot
        if (ghostFreeze > 0.f) {
            ghostFreeze -= dt;
            if (ghostFreeze <= 0.f) enemies.hideEaten(false);
        }
        const float gdt = ghostFreeze > 0.f ? 0.f : dt;       // game time (0 while frozen)
        const float pdt = eatPause > 0.f ? 0.f : gdt;         // Pac-Man's own time
        if (eatPause > 0.f) eatPause -= gdt;
        if (gameState == GameState::Playing) player.update(pdt);
        else if (gameState == GameState::Dying) player.update(dt);
        else if (gameState == GameState::Ready) player.update(0.f);   // stands still, but is drawn
        EatResult eaten;
        if (gameState == GameState::Playing)
            eaten = eatSystem.update(gdt, player.getPosition());
        if (eaten.power > 0) enemies.frighten(cfg.frightTime, cfg.flashes);
        // Pac-Snake: dots feed the tail, pellets start the phase, and the trail
        // follows the head every frame (game time: it freezes when the game does)
        if (snakeModeActive && gameState == GameState::Playing) {
            if (eaten.food > 0)  trail.grow(eaten.food);
            if (eaten.power > 0) trail.startPhase(cfg.frightTime);
            trail.update(gdt, player.getPosition());
        }
        eatPause += static_cast<float>(eaten.food + 3 * eaten.power) / 60.f;   // arcade: 1 frame per dot, 3 per pellet
        Profile::noteDots(eaten.food, eaten.power);     // v0.1.7: the history counts every dot
        if (eaten.food > 0)  audio.play(Sfx::Dot);            // power pellet: ghosts turn blue

        // Word Finding: collect the letters
        if (wordModeActive) {
            WordPickup got = wordMode.update(dt, player.getPosition(),
                                             gameState == GameState::Playing && ghostFreeze <= 0.f);
            if (got.letter) {
                if (got.decoy) {                                   // wrong letter: lose points
                    int penalty = std::min(50, eatSystem.getScore());
                    eatSystem.addScore(-penalty);
                    audio.play(Sfx::Error);                        // the low buzz says "wrong one"
                    if (penalty > 0) hud.addPopup("-" + std::to_string(penalty), got.pos, 1.0f);
                } else {
                    eatSystem.addScore(got.award);     // v0.1.6: the streak - 100, 200, 400 ... while
                                                       // the word is collected letter after letter
                    audio.play(wordMode.complete() ? Sfx::ExtraLife : Sfx::Fruit);
                    hud.addPopup("+" + std::to_string(got.award), got.pos, 1.0f);
                }
            }
        }

        // the dots that became letters must not count as eaten (ghost release, fruit)
        int dotsEaten = totalDots - (eatSystem.foodLeft() + eatSystem.powerLeft()) - eatSystem.reservedCount();

        if (gameState == GameState::Playing) {
            PickupResult got = pickups.update(gdt, player.getPosition(), dotsEaten);
            if (got.points > 0) {
                eatSystem.addScore(got.points);
                audio.play(Sfx::Fruit);
                hud.addPopup(std::to_string(got.points), got.where, 2.0f);
                // BAD-MAN's mission: every fruit counts toward the lifetime
                // total (the unlock, if any, announces itself once)
                const Skins::Skin pickupWon = Skins::notePickupsEaten(1);
                Profile::noteFruit(1);                 // v0.1.7: the history counts the fruit too
                if (pickupWon != Skins::Skin::None) announceSkin(pickupWon);
            }
        }
        EnemyResult hit;
        if (gameState == GameState::Playing) hit = enemies.update(gdt, player.getPosition(),
                                         static_cast<int>(player.getDirection()), dotsEaten);
        eatSystem.addScore(hit.score);
        if (hit.ghostsEaten > 0) {
            audio.play(Sfx::EatGhost);
            ghostFreeze = 1.0f;                      // freeze for a second, score shows
            enemies.hideEaten(true);
        }
        if (hit.ghostsEaten > 0) hud.addPopup(std::to_string(hit.score), hit.eatenAt, 1.0f);

        // Pac-Snake: ghosts that run into the solid tail die like frightened
        // ones, for a flat 200 each (the frightened chain stays pellet-exclusive).
        // While a phase runs the tail is blue - the passable colour - so it
        // hurts nobody: Pac-Man crosses it freely and the ghosts, who stop
        // dodging it for exactly that reason, are not punished for walking it.
        sf::Vector2f tailKillAt{0.f, 0.f};
        int tailKills = 0;
        if (snakeModeActive && gameState == GameState::Playing && !trail.phaseActive())
            tailKills = enemies.killByTrail(
                [&trail](sf::Vector2f mapPos) { return trail.solidAtMap(mapPos); }, &tailKillAt);
        if (tailKills > 0) {
            eatSystem.addScore(200 * tailKills);
            audio.play(Sfx::EatGhost);
            ghostFreeze = 1.0f;                      // freeze for a second, score shows
            enemies.hideEaten(true);
            hud.addPopup(std::to_string(200 * tailKills), tailKillAt, 1.0f);
        }

        if (hit.playerHit && gameState == GameState::Playing) {
            gameState = GameState::Caught;
            audio.stopAll();            // freeze everything for a moment
            stateTimer = 0.f;
        }

        // COOKIE-MAN's mission: every ghost eaten (frightened or tail-killed)
        // counts toward the lifetime total; unlocking announces itself once.
        const Skins::Skin ghostWon = Skins::noteGhostsEaten(hit.ghostsEaten + tailKills);
        Profile::noteGhosts(curMode(), hit.ghostsEaten, tailKills);   // v0.1.7: the career's kill count
        if (ghostWon != Skins::Skin::None) announceSkin(ghostWon);

        // Pac-Snake: entering one of your own solid tail tiles costs a life.
        // Fresh tiles under the head are never solid, and the pellet phase
        // forgives crossing completely (checked inside the trail).
        if (snakeModeActive && gameState == GameState::Playing &&
            trail.hitsHead(player.getPosition())) {
            gameState = GameState::Caught;
            audio.stopAll();            // freeze everything for a moment
            stateTimer = 0.f;
        }

        // All dots and power-ups eaten: freeze, flash the maze, then start over
        if (gameState == GameState::Playing && (wordModeActive ? wordMode.complete() : eatSystem.allEaten())) {
            gameState = GameState::LevelClear;
            // MS. PACK's mission: a level finished with no death this run keeps
            // the clean streak alive (any death resets it; best attempt is kept).
            const Skins::Skin levelWon = Skins::noteLevelCleared(level, runDeaths);
            if (levelWon != Skins::Skin::None) announceSkin(levelWon);
            Profile::noteLevelCleared(curMode(), level);   // v0.1.7: levels, best level, word wins
            // The mode unlocks watch the same moment: the level being entered
            // with the score already banked earns Word Finding (1000 + level 2)
            // and PAC-SNAKE (2000 + level 4) for good. Unlocks never reset.
            const int levelReached = level + 1;
            if (!wordModeUnlocked && levelReached >= 2 && eatSystem.getScore() >= 1000) {
                wordModeUnlocked = true;
                saveModeUnlocks();
            }
            if (!snakeModeUnlocked && levelReached >= 4 && eatSystem.getScore() >= 2000) {
                snakeModeUnlocked = true;
                saveModeUnlocks();
            }
            if (wordModeActive) {                              // faster word = bigger bonus
                wordBonus = wordMode.timeBonus();
                eatSystem.addScore(wordBonus);
            }
            stateTimer = 0.f;
            levelFlashStarted = false;
        }

        // Intermission cutscene after clearing level 2
        if (gameState == GameState::Ready && cutscenePending) {
            cutscenePending = false;
            audio.stopAll();
            loading.start();
            loading.setShowLoadingUi(false);
            gameState = GameState::Cutscene;
        }

        // Word Finding: show the spin animation before every new word (next level or retry)
        if (wordModeActive && wantSpin && gameState == GameState::Ready) {
            wantSpin = false;
            skipSpin = false;
            spinDoneTimer = 0.f;
            audio.stopAll();
            slot.start(wordLength(level));            // level 1 = 5 letters, +1 per level, max 10
            roundWord = slot.word();
            wordRoundNeeded = true;                   // the letters are scattered when READY! begins
            Menus::buildWordSpin(spinPanel, false, 0, level);
            dip();                                   // the maze yields to the slot machine
            gameState = GameState::WordSpin;
            stateTimer = 0.f;
        }

        // Word Finding: a fresh round has just been set up, so scatter the letters
        if (wordModeActive && wordRoundNeeded && gameState == GameState::Ready) {
            wordRoundNeeded = false;
            wordModeRequested = false;
            std::string w = roundWord.empty() ? slot.randomWord() : roundWord;
            roundWord.clear();
            wordMode.start(w, eatSystem, {112.f, 188.f}, decoyCount(level));
        }

        // Entering a new state
        if (gameState != lastState) {
            lastState = gameState;
            if (gameState == GameState::Ready) stateTimer = 0.f;
        }

        stateTimer += dt;

        // READY! (plus PLAYER ONE on a new game), then play starts
        if (gameState == GameState::Ready && stateTimer >= (firstStart ? std::max(3.3f, audio.length(Sfx::GameStart)) : 1.5f)) {
            gameState = GameState::Playing;
            firstStart = false;
        }

        // After "GAME OVER" has shown on the maze for 3 seconds: the death screen
        if (gameState == GameState::GameOver && stateTimer >= 3.0f) {
            Profile::noteGameOver(curMode(), level);    // v0.1.7: the run's last word, and the flush
            hud.setScore(eatSystem.getScore());          // makes sure a new high score counts
            hud.saveHighScore(highScorePath());
            Menus::buildDeath(deathPanel, eatSystem.getScore(), hud.highScore(), level);
            dip();                                   // the GAME OVER text becomes the panel
            gameState = GameState::DeathScreen;
            stateTimer = 0.f;
        }

        if (gameState == GameState::LevelClear) {
            if (!levelFlashStarted && stateTimer >= 1.0f) {          // short freeze first
                gameMap.startFlash(2.0f, 0.25f);                      // 4 white flashes
                levelFlashStarted = true;
            }
            if (stateTimer >= 3.5f && !passVisible && !nextLevelRequested) {   // flash done: show the pass screen
                gameMap.stopFlash();
                passVisible = true;
                dip();                               // the celebration settles into LEVEL CLEAR
                if (wordModeActive) Menus::buildWordWin(passPanel, wordMode.word(), level, eatSystem.getScore(),
                                    wordMode.playTime(), wordBonus);
                else                Menus::buildPass(passPanel, level, eatSystem.getScore());
            }
            if (nextLevelRequested) {                                 // flash finished: restart
                gameMap.stopFlash();

                passVisible = false;
                nextLevelRequested = false;
                ++level;
                enemies.markNewLevel();
                wordRoundNeeded = true;               // Word Finding: a new word for the next level
                wantSpin = wordModeActive;
                cutscenePending = (level == 3);       // intermission cutscene after clearing level 2
                pickups.setLevel(level);              // next level, next fruit

                int keepScore = eatSystem.getScore();
                eatSystem.reset();                                    // every dot comes back
                eatSystem.addScore(keepScore);                        // reset() would zero the score

                enemies.reset();
                player.setPosition(gameMap.getPosition() + sf::Vector2f(112.f, 188.f) * gameMap.getScale());
                player.setDirection(Direction::Left);
                trail.reset();                    // every level starts with an empty maze again

                gameState = GameState::Ready;
                stateTimer = 0.f;
            }
        }
        if (gameState == GameState::Caught && stateTimer >= 1.0f) {
            gameState = GameState::Dying;             // ghosts vanish, Pac-Man dies
            stateTimer = 0.f;
            player.startDeath();
            audio.play(Sfx::Death);
            pickups.clearFruit();
            // (no maze flash on death)
        } else if (gameState == GameState::Dying && player.deathFinished()) {
            ++runDeaths;                           // one death on the board (missions watch it)
            Profile::noteDeath(curMode());         // v0.1.7: the career counts this death too
            if (--lives <= 0) gameState = GameState::GameOver;     // out of lives
            else              { gameState = GameState::Respawn; enemies.markDeath(dotsEaten); }           // short pause on the empty maze
            stateTimer = 0.f;
        } else if (gameState == GameState::Respawn && stateTimer >= 1.0f) {
            gameState = GameState::Ready;
            player.revive();
            enemies.reset();
            player.setPosition(gameMap.getPosition() + sf::Vector2f(112.f, 188.f) * gameMap.getScale());
            player.setDirection(Direction::Left);
            trail.reset();                        // a new life, an empty maze
        }

        // Extra life at 10,000 points
        int scoreNow = eatSystem.getScore();
        if (scoreNow < 10000)        extraLifeGiven = false;       // resets on a new game
        else if (!extraLifeGiven) {
            extraLifeGiven = true;
            ++lives;
            Profile::noteExtraLife();              // v0.1.7: the 10,000-point life goes on record
            audio.play(Sfx::ExtraLife);
        }

        // Skin missions: progress is noted at its events (ghosts eaten, level
        // clears, deaths). A locked skin's MISSION stays secret until one run
        // reaches its reveal level AND score — then the info page shows it.
        if (gameState != GameState::Title) {
            if (Skins::noteRunGate(level, scoreNow)) refreshTitle();
        }

        // Siren / power-up / eyes loops (only while the game is running)
        audio.update();
        if (!paused && !confirmPausedGame)
            audio.updateBackground(gameState == GameState::Playing,
                                   enemies.anyEaten(), enemies.anyFrightened(),
                                   eatSystem.foodLeft() + eatSystem.powerLeft(), totalDots);

        // Melodic music on the menu screens: the title (+ its overlays), the
        // slot machine and the LEVEL CLEAR screen. Gameplay keeps the arcade
        // sirens instead, and the death / pause jingles stay on their own.
        const bool musicOn = !paused && (gameState == GameState::Title ||
                                         gameState == GameState::WordSpin ||
                                         (gameState == GameState::LevelClear && passVisible));
        audio.updateMusic(musicOn,
                          gameState == GameState::WordSpin ? "music_spin"
                          : (gameState == GameState::LevelClear ? "music_pass" : "music_menu"));

        hud.setScore(eatSystem.getScore());
        hud.setLives(lives > 0 ? lives - 1 : 0);   // icons show the extra lives
        Profile::tickTime(dt, gameState == GameState::Playing && !paused && !confirmPausedGame);   // v0.1.7: only real play runs the clock
        hud.showPlayerOne(gameState == GameState::Ready && firstStart && stateTimer < 1.8f);
        hud.showReady(gameState == GameState::Ready);
        hud.showGameOver(gameState == GameState::GameOver);
        hud.update(dt);

        // Hide the pointer while the game is running (no menu on screen);
        // it shows again for a moment whenever the mouse moves
        {
            const bool menuUp = showQuitConfirm || showKeyBinds || showSettings || showResolution || paused || showInfo ||
                                showAbout || showModeSelect || showWordSlot ||
                                gameState == GameState::Title || gameState == GameState::DeathScreen ||
                                gameState == GameState::WordSpin ||
                                (gameState == GameState::LevelClear && passVisible);
            window.setMouseCursorVisible(menuUp || mouseIdle < 1.0f);
        }

        window.clear(sf::Color::Black);

        if (gameState == GameState::WordSpin) {
            int stoppedBefore = slot.stoppedReels();
            bool wasFinished = slot.finished();
            slot.update(dt);
            if (slot.stoppedReels() > stoppedBefore) audio.play(Sfx::Dot);     // tick when a reel stops
            if (!wasFinished && slot.finished()) {
                audio.play(Sfx::Fruit);                                         // word found
                Menus::buildWordSpin(spinPanel, true, static_cast<int>(slot.word().size()), level);
            }
            if (slot.finished()) spinDoneTimer += dt;

            if (skipSpin || spinDoneTimer >= 1.6f) {              // finished or skipped: start the round
                skipSpin = false;
                stateTimer = 0.f;
                dip();                                // back from the reels to the maze
                gameState = GameState::Ready;                     // continues below: READY!, then play
                if (firstStart) audio.play(Sfx::GameStart);       // after a Retry the intro jingle plays now
            } else {
                slot.draw(window);
                spinPanel.draw(window);
                hud.draw(window);
                drawDip();
                window.display();
                continue;
            }
        }

        if (gameState == GameState::Cutscene) {
            loading.update(dt);
            if (loading.finished() || skipLoading) {
                skipLoading = false;
                loading.setShowLoadingUi(true);
                stateTimer = 0.f;
                dip();                                // the intermission hands over to the maze
                gameState = GameState::Ready;         // the new level starts with READY!
            } else {
                loading.draw(window);
                drawDip();
                window.display();
                continue;
            }
        }

        if (gameState == GameState::Loading) {
            loading.update(dt);
            if (loading.finished() || skipLoading) {
                skipLoading = false;
                startLock = 0.5f;
                if (!fullscreen && autoFullscreen) setFullscreen(true);   // go fullscreen when the intro ends
                title.reset();
                skinPreview = Skins::index(Skins::selected());   // fresh boot: the zone at the worn skin
                refreshTitle();
                stateTimer = 0.f;
                gameState = GameState::Title;     // continues to the home page below
            } else {
                loading.draw(window);
                drawDip();
                window.display();
                continue;
            }
        }
        if (gameState == GameState::Title) {
            title.update(dt);
            // the skin box's GIF keeps chomping and a running slide advances
            const size_t fc = player.moveFrameCount();
            if (fc > 0) {
                previewClock += dt;
                while (previewClock >= player.moveFrameDelay(previewFrame)) {
                    previewClock -= player.moveFrameDelay(previewFrame);
                    previewFrame = (previewFrame + 1) % fc;
                }
            }
            if (slideT < 1.f) slideT = std::min(1.f, slideT + dt / 0.22f);
            if (showWordSlot) {
                int stoppedBefore = slot.stoppedReels();
                bool wasFinished = slot.finished();
                slot.update(dt);
                if (slot.stoppedReels() > stoppedBefore) audio.play(Sfx::Dot);   // tick when a reel stops
                if (!wasFinished && slot.finished()) {
                    audio.play(Sfx::Fruit);                                       // word found
                    Menus::buildWordSlot(slotPanel, true, static_cast<int>(slot.word().size()));
                }
            }
            if (title.startRequested() && startLock <= 0.f && !showModeSelect && !showInfo && !showAbout && !showScores && !showProfile && !showShare && !showWordSlot && !showQuitConfirm && !showSettings && !showResolution && !showKeyBinds && !updateVisible &&
                !sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LAlt) &&
                !sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RAlt)) {
                showModeSelect = true;                         // choose a mode first
                modeComingSoon = false;
                Menus::buildModeSelect(modePanel, false, wordModeUnlocked, snakeModeUnlocked);
                startLock = 0.4f;
            }
            if (classicRequested || wordModeRequested || snakeRequested) {
                wordModeActive = wordModeRequested;     // pick the mode
                snakeModeActive = snakeRequested;
                hud.setHighScore(0); hud.loadHighScore(highScorePath());
            }
            if ((classicRequested || wordModeRequested || snakeRequested) &&
                !sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LAlt) &&
                !sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RAlt)) {
                // Fresh game
                classicRequested = false;
                wordModeRequested = false;        // the pick must not leak into the NEXT game
                snakeRequested = false;
                showModeSelect = false;
                runDeaths = 0;                    // v0.1.7 fix: a fresh run starts with no deaths on
                                                  // the board - the mode-select start never reset the
                                                  // counter, so MS. PACK's no-death mission inherited
                                                  // the previous run's deaths and could never complete
                Profile::noteRun(curMode());      // v0.1.7: the history counts this attempt
                dip();                            // mode select dissolves into the run
                audio.stopAll();
                audio.play(Sfx::GameStart);
                // the scared ghosts wear the skin: cookies under COOKIE-MAN,
                // the skin's scared colour for everyone else
                enemies.applySkin(Skins::selected());
                eatSystem.reset();                    // dots back, score 0
                lives = 3;
                level = 1;
                pickups.setLevel(1);
                enemies.markNewLevel();
                enemies.reset();
                player.revive();
                player.setPosition(gameMap.getPosition() + sf::Vector2f(112.f, 188.f) * gameMap.getScale());
                player.setDirection(Direction::Left);
                trail.reset();                        // a fresh run starts with no tail
                trail.setSolidColor(Skins::tailColor(Skins::selected()));   // the tail wears the skin
                firstStart = true;
                stateTimer = 0.f;
                gameState = GameState::Ready;
            } else {
                if (!showModeSelect && !showWordSlot) title.draw(window);
                if (showWordSlot) { slot.draw(window); slotPanel.draw(window); }
                else if (showModeSelect || modeInfoFade > 0.01f) {
                    modePanel.draw(window);
                    if (showModeInfo || modeInfoFade > 0.01f) modeInfoPanel.draw(window, modeInfoFade);
                }
                else if (showResolution) resolutionPanel.draw(window);
                else if (showSettings) settingsPanel.draw(window);
                else if (showKeyBinds) keyBindsPanel.draw(window);
                else if (showInfo) infoPanel.draw(window);
                else if (showAbout) aboutPanel.draw(window);
                else if (showProfile) {            // v0.1.7: over HIGH SCORES - the share sheet
                    if (showShare) sharePanel.draw(window);   // sits over the career page
                    else profilePanel.draw(window);
                }
                else if (showScores) scoresPanel.draw(window);
                else if (showSkinInfo || skinInfoFade > 0.01f) skinInfoPanel.draw(window, skinInfoFade);
                else          { drawSkinZoneBack(window); titlePanel.draw(window); drawSkinZonePreview(window); }
                if (volumeToast > 0.f && !showSettings)   // the settings screen shows the volume on its own slider
                    hudPanel.drawVolumeToast(window, audio.volume() / 100.f, audio.muted(), volumeToast, 1.5f, volumeToastAge);
                hud.setLives(0);                      // no life icons on the home page
                if (showQuitConfirm) quitPanel.draw(window);
                // v0.1.6 fix: the update dialog is MODAL (every click and key
                // goes to it) but was never drawn on the title screen - when
                // the updater reported a new release, an invisible dialog
                // swallowed every click and the whole menu looked dead.
                if (updateVisible) updatePanel.draw(window);
                hud.draw(window);
                drawDip();
                window.display();
                continue;
            }
        }

        gameMap.draw(window);
        eatSystem.draw(window);
        pickups.draw(window);
        if (wordModeActive) wordMode.drawLetters(window);
        if (snakeModeActive) trail.draw(window);      // the tail lies under ghosts and Pac-Man
        bool showEnemies = gameState == GameState::Playing || gameState == GameState::Caught ||
                           (gameState == GameState::Ready && !(firstStart && stateTimer < 1.8f));
        if (showEnemies)
            enemies.draw(window);
        if (ghostFreeze <= 0.f && !(gameState == GameState::Ready && firstStart && stateTimer < 1.8f))
            player.draw(window);                   // hidden during the first part of the intro

        if (paused)                                                pausePanel.draw(window);
        else if (gameState == GameState::Playing)                  hudPanel.draw(window);
        else if (gameState == GameState::DeathScreen)              deathPanel.draw(window);
        else if (gameState == GameState::LevelClear && passVisible) passPanel.draw(window);
        if (showKeyBinds) keyBindsPanel.draw(window);          // opened from the pass menu, over the level screen
        // v0.1.7: the PROFILE page over the frozen game (the title state draws
        // it in its own chain above - this line is the pause/death/pass copy),
        // and the share sheet over the career page.
        if (showProfile && gameState != GameState::Title) {
            if (showShare) sharePanel.draw(window);
            else           profilePanel.draw(window);
        }
        if (showQuitConfirm) quitPanel.draw(window);
        if (updateVisible) updatePanel.draw(window);           // the update dialog sits on top of everything
        if (wordModeActive) wordMode.drawWordBar(window);
        if (volumeToast > 0.f && !paused && !showSettings && !showKeyBinds)
            hudPanel.drawVolumeToast(window, audio.volume() / 100.f, audio.muted(), volumeToast, 1.5f, volumeToastAge);
        hud.draw(window);
        drawDip();                                 // the scene-change dip covers everything drawn
        window.display();
    }
    hud.saveHighScore(highScorePath());
    {
        std::ofstream s("main/Data/User_data/settings.txt");
        if (s) {
            s << (autoFullscreen ? 1 : 0) << "\n";
            if (resIndex > 0)                              // the pinned windowed size (0 0 = AUTO)
                s << resChoices[static_cast<std::size_t>(resIndex)].w << "\n"
                  << resChoices[static_cast<std::size_t>(resIndex)].h << "\n";
            else
                s << 0 << "\n" << 0 << "\n";
        }
    }
    return 0;
}
