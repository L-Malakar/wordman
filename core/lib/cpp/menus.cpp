#include "menus.h"

#include "profile.h"                           // v0.1.7: the PROFILE page reads the history

#include <string>
#include "version.h"

namespace {
const sf::Color kYellow(255, 255, 0);
const sf::Color kCyan(0, 255, 255);
const sf::Color kRed(255, 0, 0);
const sf::Color kOrange(255, 184, 81);
const sf::Color kWhite(222, 222, 255);
const sf::Color kLocked(120, 120, 120);        // greyed skin names / previews
const sf::Vector2f kBtn(116.f, 16.f);

// The reveal-goal line for a locked skin whose mission is still secret; the
// mission itself and its N/M progress live on the info page (the (i) in the
// box's top-right corner) once the goal has been reached once.
std::string gateLine(Skins::Skin s) {
    return "REACH LEVEL " + std::to_string(Skins::gateLevel(s)) + " WITH " +
           std::to_string(Skins::gateScore(s)) + " PTS";
}
std::string progressLine(Skins::Skin s) {
    if (s == Skins::Skin::CookieMan)
        return "(" + std::to_string(Skins::ghostsTotal()) + "/" +
               std::to_string(Skins::GHOSTS_TARGET) + ")";
    if (s == Skins::Skin::BadMan)
        return "(" + std::to_string(Skins::pickupsTotal()) + "/" +
               std::to_string(Skins::PICKUPS_TARGET) + ")";
    return "(" + std::to_string(Skins::msCleanBest()) + "/" +
           std::to_string(Skins::MS_CLEAN_TARGET) + ")";
}

}

void Menus::buildTitle(Panel& p, Skins::Skin skin) {
    p.clear();
    // v0.1.7: the PROFILE corner - the person icon in the top-left, level
    // with the gear and the (i) icons on the right: the same -16 row, the
    // same 24x12 button (the icon sits at x 0..24 because the HUD's blinking
    // 1UP owns x 24..48 of that row). One click opens the career page
    // straight from the home menu; the other pages stay without it.
    p.addIconButton(BtnProfileCorner, Panel::Icon::Person, {12.f, -16.f}, {24.f, 12.f});
    p.addButton(BtnPlay,  "PLAY",  {28.f, 256.f},  {52.f, 14.f}, 8.f, Panel::Icon::Play);
    p.addButton(BtnInfo,  "INFO",  {112.f, 256.f}, {52.f, 14.f}, 8.f, Panel::Icon::Info);
    p.addButton(BtnQuit,  "QUIT",  {196.f, 256.f}, {52.f, 14.f}, 8.f, Panel::Icon::Power);
    p.addIconButton(BtnSettings, Panel::Icon::Gear, {204.f, -16.f}, {24.f, 12.f});   // where the pause button is in the game
    p.addIconButton(BtnAbout,    Panel::Icon::Info, {176.f, -16.f}, {24.f, 12.f});   // the ABOUT page, beside the gear
    // The top bar's HIGH SCORE is clickable: it opens every map's best run.
    // The HUD draws after the panels, so its text sits on the button's frame.
    // The text block spans x 72..152 ("HIGH SCORE" is 10 chars) and y -20..-4
    // (label row + number row): the frame centers on that block with an even
    // 4px side and 3px top/bottom padding, so no border ever crosses a letter.
    p.addIconButton(BtnScores, Panel::Icon::None, {112.f, -12.f}, {88.f, 22.f});

    // The SKIN box on the right: the engine plays the movement GIF between the
    // arrows wearing the skin shown. An unlocked skin is equipped the moment
    // it shows; a locked one stays greyed and points at its goal instead.
    const bool unlocked = Skins::isUnlocked(skin);
    p.addText("SKIN", {190.f, 88.f}, kCyan, 6.f);
    p.addText(Skins::displayName(skin), {190.f, 136.f}, unlocked ? kYellow : kLocked, 6.f);
    p.addButton(BtnSkinPrev, "<", {172.f, 148.f}, {14.f, 12.f}, 8.f);
    p.addButton(BtnSkinNext, ">", {208.f, 148.f}, {14.f, 12.f}, 8.f);
    if (unlocked) {
        p.addText("EQUIPPED", {190.f, 163.f}, kCyan, 6.f);
    } else {
        // A locked skin's box shows the goal a run must reach before its
        // mission is revealed (the info page then stops saying LOCKED);
        // once the goal has been met the box swaps it for TASK OPEN.
        if (skin == Skins::Skin::MsPack || skin == Skins::Skin::CookieMan ||
            skin == Skins::Skin::BadMan) {
            if (Skins::gateCrossed(skin))
                p.addText("TASK OPEN", {190.f, 159.f}, kCyan, 6.f);
            else {
                p.addText("LEVEL " + std::to_string(Skins::gateLevel(skin)), {190.f, 159.f}, kRed, 6.f);
                p.addText("+ " + std::to_string(Skins::gateScore(skin)) + " PTS", {190.f, 167.f}, kRed, 6.f);
            }
        }
        // The (i) sits in the skin box's top-right corner while the skin shown
        // is locked: it opens the info page (LOCKED, then the mission).
        p.addIconButton(BtnSkinInfo, Panel::Icon::Info, {214.f, 88.f}, {14.f, 12.f});
    }
}

void Menus::buildHudButtons(Panel& p) {
    p.clear();
    p.addButton(BtnPause, "II", {204.f, -16.f}, {24.f, 12.f});
}

void Menus::buildPause(Panel& p, float volume01, bool muted) {
    p.clear();
    p.setDim(190);
    p.addText("PAUSED", {112.f, 56.f}, kYellow, 16.f);
    p.addText("VOLUME", {112.f, 84.f}, kCyan);
    // v0.1.6: the paused menu wears the settings' sound row - the speaker
    // glyph at the LEFT edge, the volume bar centered in the row, and the
    // percentage on the right. The icon IS the state: the speaking wave
    // while the sound is on, the crossed speaker while it is muted. One
    // click on the row swaps it (the bar claims its own hits first, so
    // dragging the volume never toggles), and the drag feeds the same
    // volume the settings row does (the bar freezes while muted).
    // v0.1.6 fix: the row is the pause column's OWN button size now - the
    // settings page's rows are wider, and the volume row stuck out of the
    // column. The bar shrinks and shifts right a little, so the percentage
    // still reads inside the row's frame.
    p.addIconButton(BtnMute, muted ? Panel::Icon::Mute : Panel::Icon::Sound, {112.f, 98.f}, kBtn);
    p.setSlider({103.f, 98.f}, 60.f, volume01);
    // v0.1.6: KEY BINDS and QUIT joined the column for quick access - the
    // binds screen opens right over the frozen game and QUIT asks before
    // it exits, exactly like the MENU row below it.
    p.addButton(BtnResume,   "RESUME",   {112.f, 122.f}, kBtn, 8.f, Panel::Icon::Play);
    p.addButton(BtnRetry,    "RESTART",  {112.f, 146.f}, kBtn, 8.f, Panel::Icon::Restart);
    p.addButton(BtnKeyBinds, "KEY BINDS", {112.f, 170.f}, kBtn, 8.f, Panel::Icon::Key);
    p.addButton(BtnMenu,     "MENU",     {112.f, 194.f}, kBtn, 8.f, Panel::Icon::Home);
    p.addButton(BtnQuit,     "QUIT",     {112.f, 218.f}, kBtn, 8.f, Panel::Icon::Power);
}

void Menus::buildDeath(Panel& p, int score, int highScore, int level) {
    p.clear();
    p.setDim(215);
    p.addText("GAME OVER", {112.f, 56.f}, kRed, 16.f);
    if (score > 0 && score >= highScore)
        p.addText("NEW HIGH SCORE!", {112.f, 78.f}, kYellow);
    p.addText("SCORE",      {112.f, 96.f},  kCyan);
    p.addText(std::to_string(score),     {112.f, 108.f}, kWhite);
    p.addText("HIGH SCORE", {112.f, 124.f}, kCyan);
    p.addText(std::to_string(highScore), {112.f, 136.f}, kWhite);
    p.addText("LEVEL " + std::to_string(level), {112.f, 152.f}, kOrange);
    p.addButton(BtnRetry, "RETRY", {112.f, 178.f}, kBtn, 8.f, Panel::Icon::Restart);
    p.addButton(BtnMenu,  "MENU",  {112.f, 200.f}, kBtn, 8.f, Panel::Icon::Home);
    p.addButton(BtnQuit,  "QUIT",  {112.f, 222.f}, kBtn, 8.f, Panel::Icon::Power);
}

void Menus::buildPass(Panel& p, int level, int score) {
    p.clear();
    p.setDim(215);
    p.addText("LEVEL CLEAR!", {112.f, 60.f}, kYellow, 16.f);
    p.addText("LEVEL " + std::to_string(level), {112.f, 92.f}, kOrange);
    p.addText("SCORE", {112.f, 116.f}, kCyan);
    p.addText(std::to_string(score), {112.f, 128.f}, kWhite);
    p.addButton(BtnNext, "NEXT LEVEL", {112.f, 172.f}, kBtn, 8.f, Panel::Icon::Play);
    p.addButton(BtnMenu, "MENU",       {112.f, 196.f}, kBtn, 8.f, Panel::Icon::Home);
    p.addButton(BtnKeyBinds, "KEY BINDS", {112.f, 220.f}, kBtn, 8.f, Panel::Icon::Key);
}

void Menus::buildInfo(Panel& p) {
    p.clear();
    p.setDim(235);
    p.addText("HOW TO PLAY",                  {112.f, 18.f},  kYellow);

    p.addText("MOVE: ARROWS / WASD",          {112.f, 36.f},  kWhite);
    p.addText("GAMEPAD: STICK / D-PAD",       {112.f, 48.f},  kWhite);
    p.addText("PAUSE: P OR ESC",              {112.f, 60.f},  kWhite);
    p.addText("MUTE: M",                      {112.f, 72.f},  kWhite);
    p.addText("VOLUME: - / = / WHEEL",        {112.f, 84.f},  kWhite);
    p.addText("FULLSCREEN: F11/ALT+ENTER",    {112.f, 96.f},  kWhite);
    p.addText("MENUS: ARROWS/TAB + ENTER",    {112.f, 108.f}, kWhite);
    p.addText("MOUSE: CLICK BUTTONS",         {112.f, 120.f}, kWhite);
    p.addText("REBIND KEYS IN SETTINGS",      {112.f, 127.f}, kWhite, 6.f);
    p.addText("SKIN: CTRL+1-4 / HELP: F1",    {112.f, 134.f}, kWhite, 6.f);

    p.addText("CLASSIC: EAT ALL DOTS",        {112.f, 140.f}, kCyan, 6.f);
    p.addText("WORD MODE: COLLECT LETTERS",   {112.f, 150.f}, kCyan, 6.f);
    p.addText("IN ORDER: +100 +200 +400...",  {112.f, 160.f}, kCyan, 6.f);
    p.addText("FAST = BONUS, WRONG -50 PTS",  {112.f, 170.f}, kCyan, 6.f);
    p.addText("PAC-SNAKE: YOUR TAIL KILLS",   {112.f, 180.f}, kCyan, 6.f);
    p.addText("GHOSTS - DONT CROSS IT",       {112.f, 190.f}, kCyan, 6.f);

    p.addText(std::string("WORD-MAN  V") + WORDMAN_VERSION, {112.f, 204.f}, kYellow);
    p.addText("FONT: PRESS START 2P",         {112.f, 214.f}, kWhite, 6.f);
    p.addText("FAN-MADE PROJECT",             {112.f, 222.f}, kWhite, 6.f);
    p.addText("NOT AFFILIATED WITH BANDAI NAMCO", {112.f, 230.f}, kWhite, 6.f);

    // v0.1.6: HELP joins BACK on the bottom line - the page the F1 key
    // opens, now clickable from the page that documents the shortcut.
    p.addButton(BtnHelp, "HELP", {82.f, 242.f}, {56.f, 14.f}, 8.f, Panel::Icon::F1);
    p.addButton(BtnBack, "BACK", {142.f, 242.f}, {56.f, 14.f}, 8.f, Panel::Icon::Back);
}

void Menus::buildKeyBinds(Panel& p, const KeyBinds& binds, int rebindSlot, const std::string& note) {
    p.clear();
    p.setDim(235);

    p.addText("KEY BINDS", {112.f, 26.f}, kYellow, 16.f);
    p.addText("CLICK AN ACTION, PRESS A KEY", {112.f, 46.f}, kCyan, 6.f);
    p.addText(note.empty() ? "ESC CANCELS A REBIND" : note, {112.f, 56.f},
              note.empty() ? kWhite : kRed, 6.f);

    static const Menus::Id ids[] = {BtnBindUp, BtnBindDown, BtnBindLeft, BtnBindRight,
                                    BtnBindAltUp, BtnBindAltDown, BtnBindAltLeft, BtnBindAltRight,
                                    BtnBindPause, BtnBindMute};
    static const Menus::Id rst[] = {BtnBindRUp, BtnBindRDown, BtnBindRLeft, BtnBindRRight,
                                    BtnBindRAUp, BtnBindRADown, BtnBindRALeft, BtnBindRARight,
                                    BtnBindRPause, BtnBindRMute};
    static const KeyBinds::Action acts[] = {KeyBinds::Action::Up, KeyBinds::Action::Down,
                                            KeyBinds::Action::Left, KeyBinds::Action::Right,
                                            KeyBinds::Action::AltUp, KeyBinds::Action::AltDown,
                                            KeyBinds::Action::AltLeft, KeyBinds::Action::AltRight,
                                            KeyBinds::Action::Pause, KeyBinds::Action::Mute};
    const sf::Vector2f sz(90.f, 13.f);
    for (int i = 0; i < 10; ++i) {          // five rows, two columns — reset arrow beside each action
        const float x = (i % 2 == 0) ? 51.f : 163.f;
        const float y = 76.f + 18.f * (i / 2);
        std::string label = (rebindSlot == i) ? "PRESS A KEY"
            : std::string(KeyBinds::actionName(acts[i])) + ": " + KeyBinds::keyName(binds.key(acts[i]));
        p.addButton(ids[i], label, {x, y}, sz, 6.f);
        if (!binds.isDefault(acts[i]))      // only customized actions get a reset arrow
            p.addIconButton(rst[i], Panel::Icon::Restart, {(i % 2 == 0) ? 104.f : 216.f, y}, {12.f, 13.f});
    }
    p.addButton(BtnBindsReset, "RESET DEFAULTS", {112.f, 172.f}, {120.f, 14.f}, 6.f, Panel::Icon::Restart);
    p.addButton(BtnBack, "BACK", {112.f, 202.f}, {64.f, 14.f}, 8.f, Panel::Icon::Back);
}

void Menus::buildUninstallWarning(Panel& p) {
    p.clear();
    p.setDim(245);

    p.addText("WARNING!", {112.f, 52.f}, kRed, 16.f);
    p.addText("UNINSTALLING DELETES",      {112.f, 92.f},  kWhite);
    p.addText("THE GAME FROM YOUR PC",     {112.f, 104.f}, kWhite);
    p.addText("THERE IS NO WAY BACK!",     {112.f, 126.f}, kRed);
    p.addText("YOUR SAVES WILL BE KEPT",   {112.f, 146.f}, kCyan);

    // CANCEL is added first, so the arrow keys land on it first (the safe choice)
    p.addButton(BtnQuitCancel, "CANCEL",   {152.f, 186.f}, {72.f, 18.f});
    p.addButton(BtnQuitYes,    "CONTINUE", {72.f, 186.f},  {72.f, 18.f});
}

void Menus::buildModeSelect(Panel& p, bool comingSoon, bool wordUnlocked, bool snakeUnlocked) {
    p.clear();
    p.addText("SELECT MODE", {112.f, 40.f}, kYellow, 16.f);

    p.addButton(BtnClassic, "CLASSIC", {112.f, 86.f}, {128.f, 18.f}, 8.f, Panel::Icon::Play);
    p.addText("THE ARCADE GAME", {112.f, 104.f}, kCyan, 6.f);

    // Word Finding and PAC-SNAKE are earned in Classic (score AND level in
    // one run) and stay dull until then; the (i) on the right explains it.
    p.addButton(BtnWordMode, "WORD FINDING", {112.f, 128.f}, {128.f, 18.f}, 8.f, Panel::Icon::Letter, wordUnlocked);
    if (!wordUnlocked)   p.addText("LOCKED - SEE (I)", {112.f, 146.f}, kRed, 6.f);
    else if (comingSoon) p.addText("COMING SOON!", {112.f, 148.f}, kRed, 8.f);
    else                 p.addText("COLLECT THE SECRET WORD", {112.f, 146.f}, kCyan, 6.f);

    p.addButton(BtnSnakeMode, "PAC-SNAKE", {112.f, 170.f}, {128.f, 18.f}, 8.f, Panel::Icon::Restart, snakeUnlocked);
    if (!snakeUnlocked) p.addText("LOCKED - SEE (I)", {112.f, 188.f}, kRed, 6.f);
    else                p.addText("YOUR TAIL KILLS GHOSTS", {112.f, 188.f}, kCyan, 6.f);

    // A locked row carries its own (i) on the right, close to the button:
    // it opens that mode's rule page. An unlocked row needs no explaining,
    // so its (i) disappears; Classic never has one. The COMING SOON slot
    // keeps an (i) whose page only says COMING SOON!! - no name, no details.
    if (!wordUnlocked)  p.addIconButton(BtnModeInfoWord,  Panel::Icon::Info, {188.f, 130.f}, {14.f, 12.f});
    if (!snakeUnlocked) p.addIconButton(BtnModeInfoSnake, Panel::Icon::Info, {188.f, 172.f}, {14.f, 12.f});
    p.addIconButton(BtnModeInfoSoon, Panel::Icon::Info, {188.f, 208.f}, {14.f, 12.f});

    // The 4th slot teases an unannounced mode: dull, unclickable, and the
    // only words on it are COMING SOON.
    p.addButton(BtnReverse, "COMING SOON!", {112.f, 206.f}, {128.f, 18.f}, 8.f, Panel::Icon::Restart, false);

    p.addButton(BtnBack, "BACK", {112.f, 236.f}, {64.f, 14.f}, 8.f, Panel::Icon::Back);
}

void Menus::buildWordSlot(Panel& p, bool finished, int letters) {
    p.clear();
    if (finished) {
        p.addText("YOUR WORD HAS " + std::to_string(letters) + " LETTERS", {112.f, 168.f}, kCyan);
        p.addButton(BtnSpin,     "SPIN AGAIN", {60.f, 196.f},  {104.f, 16.f}, 8.f, Panel::Icon::Restart);
        p.addButton(BtnPlayWord, "PLAY",       {160.f, 196.f}, {64.f, 16.f},  8.f, Panel::Icon::Play);
        p.addButton(BtnBack,     "BACK",       {112.f, 222.f}, {64.f, 14.f},  8.f, Panel::Icon::Back);
    } else {
        p.addText("SPINNING...", {112.f, 168.f}, kYellow);
        p.addButton(BtnBack, "BACK", {112.f, 196.f}, {64.f, 14.f}, 8.f, Panel::Icon::Back);
    }
}

void Menus::buildWordWin(Panel& p, const std::string& word, int level, int score, float seconds, int bonus) {
    p.clear();
    p.setDim(215);

    int total = static_cast<int>(seconds);
    std::string timeText = std::to_string(total / 60) + ":" + (total % 60 < 10 ? "0" : "") + std::to_string(total % 60);

    p.addText("WORD FOUND!", {112.f, 50.f}, kYellow, 16.f);
    p.addText(word,          {112.f, 80.f}, kCyan,   16.f);
    p.addText("LEVEL " + std::to_string(level), {112.f, 104.f}, kOrange);
    p.addText("TIME " + timeText,               {112.f, 122.f}, kWhite);
    if (bonus > 0) p.addText("TIME BONUS +" + std::to_string(bonus), {112.f, 134.f}, kYellow);
    else           p.addText("NO TIME BONUS",                          {112.f, 134.f}, kWhite);
    p.addText("SCORE", {112.f, 154.f}, kCyan);
    p.addText(std::to_string(score), {112.f, 166.f}, kWhite);
    p.addButton(BtnNext, "NEXT WORD", {112.f, 194.f}, kBtn, 8.f, Panel::Icon::Play);
    p.addButton(BtnMenu, "MENU",      {112.f, 216.f}, kBtn, 8.f, Panel::Icon::Home);
}

void Menus::buildWordSpin(Panel& p, bool finished, int letters, int level) {
    p.clear();
    p.addText("LEVEL " + std::to_string(level), {112.f, 76.f}, kOrange);
    if (finished) p.addText("YOUR WORD HAS " + std::to_string(letters) + " LETTERS", {112.f, 168.f}, kCyan);
    else          p.addText("SPINNING...", {112.f, 168.f}, kYellow);
    p.addButton(BtnSkip, "BACK", {112.f, 200.f}, {64.f, 14.f}, 8.f, Panel::Icon::Back);     // skips the animation
}

void Menus::buildConfirm(Panel& p, const char* line1, const char* line2) {
    p.clear();
    p.setDim(240);
    p.addText(line1, {112.f, 80.f},  kYellow, 16.f);
    p.addText(line2, {112.f, 100.f}, kYellow, 16.f);

    // CANCEL is added first, so the arrow keys land on it first (the safe choice)
    p.addButton(BtnQuitCancel, "CANCEL", {152.f, 150.f}, {72.f, 18.f}, 8.f, Panel::Icon::Cross);
    p.addButton(BtnQuitYes,    "YES",    {72.f, 150.f},  {72.f, 18.f}, 8.f, Panel::Icon::Check);
}

void Menus::buildUpdate(Panel& p, const std::string& ver, UpdateChecker::State st, int progress) {
    p.clear();
    p.setDim(240);
    if (st == UpdateChecker::Downloading) {
        p.addText("DOWNLOADING", {112.f, 84.f}, kYellow, 16.f);
        if (progress > 0) p.addText(std::to_string(progress) + "%", {112.f, 104.f}, kCyan, 16.f);
        else              p.addText("THE NEW INSTALLER", {112.f, 104.f}, kWhite, 8.f);
        return;                        // nothing clickable: the download is already running
    }
    p.addText("UPDATE", {112.f, 64.f}, kYellow, 16.f);
    if (st == UpdateChecker::Revoked) {
        // This build's release was removed from GitHub on purpose: the game
        // stays behind this dialog — UPDATE NOW or EXIT GAME, no LATER.
        p.addText("UPDATE REQUIRED", {112.f, 56.f}, kRed, 16.f);
        p.addText("V" + std::string(WORDMAN_VERSION) + " IS NO LONGER ON GITHUB", {112.f, 86.f}, kWhite, 8.f);
        p.addText("UPDATE TO V" + ver + " TO KEEP PLAYING", {112.f, 98.f}, kRed, 8.f);
        // UPDATE NOW is added first, so the arrow keys land on it first:
        // updating is the way back into the game.
        p.addButton(BtnUpdateNow, "UPDATE NOW", {72.f, 150.f}, {84.f, 18.f}, 8.f, Panel::Icon::Download);
        p.addButton(BtnUpdateExit, "EXIT GAME", {152.f, 150.f}, {84.f, 18.f}, 8.f, Panel::Icon::Power);
        return;
    }
    if (st == UpdateChecker::Failed) {
        p.addText("FAILED", {112.f, 84.f}, kYellow, 16.f);
        p.addText("CHECK YOUR INTERNET", {112.f, 104.f}, kWhite, 8.f);
        p.addButton(BtnUpdateNow, "TRY AGAIN", {64.f, 150.f}, {84.f, 18.f}, 8.f, Panel::Icon::Download);
    } else {
        p.addText("AVAILABLE!", {112.f, 84.f}, kYellow, 16.f);
        p.addText("VERSION " + ver + " IS OUT", {112.f, 104.f}, kWhite, 8.f);
        p.addButton(BtnUpdateNow, "UPDATE NOW", {64.f, 150.f}, {84.f, 18.f}, 8.f, Panel::Icon::Download);
    }
    // LATER is added first, so the arrow keys land on it first (the safe choice)
    p.addButton(BtnUpdateLater, "LATER", {160.f, 150.f}, {84.f, 18.f}, 8.f, Panel::Icon::Cross);
}

void Menus::buildSettings(Panel& p, float volume01, bool muted, bool fullscreen, bool scoresCleared,
                          bool canUninstall, const std::string& resLabel) {
    p.clear();
    p.setDim(235);
    const sf::Vector2f wide(152.f, 16.f);

    p.addText("SETTINGS", {112.f, 34.f}, kYellow, 16.f);

    p.addText("SOUND",  {112.f, 62.f}, kCyan);
    p.addText("VOLUME", {112.f, 78.f}, kWhite);
    // v0.1.6: the sound row is one full-width button again - the speaker
    // glyph sits at its LEFT edge, the volume bar stays centered in the row,
    // and the percentage reads on the right. The icon IS the state: the
    // speaking wave while the sound is on, the crossed speaker while it is
    // muted. One click on the row swaps it (the bar claims its own hits
    // first, so dragging the volume never toggles), and Enter, the gamepad
    // and the M key toggle the same way the old SOUND: ON/OFF row did. The
    // row keeps the page a single centered column, so Up / Down walk it top
    // to bottom (verified in scripts/nav_check.cpp).
    p.addIconButton(BtnMute, muted ? Panel::Icon::Mute : Panel::Icon::Sound, {112.f, 92.f}, wide);
    p.setSlider({112.f, 92.f}, 72.f, volume01);

    // v0.1.6: the row's icon follows the state too - the outward corners
    // while windowed (click = go fullscreen), the inward spokes while
    // fullscreen is ON (click = leave it). The page is rebuilt on every
    // toggle, so the glyph always matches the label beside it.
    p.addButton(BtnFullscreen, fullscreen ? "FULLSCREEN: ON" : "FULLSCREEN: OFF", {112.f, 114.f}, wide, 8.f,
                fullscreen ? Panel::Icon::Compress : Panel::Icon::Expand);
    p.addText("RESOLUTION", {112.f, 132.f}, kCyan);
    // v0.1.6: RESOLUTION wears its own monitor icon - the corners glyph belongs
    // to FULLSCREEN alone, so the two rows are told apart at a glance.
    p.addButton(BtnResolution, resLabel, {112.f, 146.f}, wide, 8.f, Panel::Icon::Screen);
    p.addButton(BtnKeyBinds, "KEY BINDS", {112.f, 164.f}, wide, 8.f, Panel::Icon::Key);
    p.addButton(BtnResetScores, scoresCleared ? "SCORES RESET" : "RESET SCORES", {112.f, 182.f}, wide, 8.f, Panel::Icon::Restart);
    if (canUninstall)   // only the installed version has an uninstaller next to the exe
        p.addButton(BtnUninstall, "UNINSTALL", {112.f, 200.f}, wide, 8.f, Panel::Icon::Trash);

    p.addButton(BtnBack, "BACK", {112.f, 218.f}, {64.f, 14.f}, 8.f, Panel::Icon::Back);
}

// The RESOLUTION page (the settings' RESOLUTION row opens it): every size
// this machine can take as its own button - AUTO first, the default that
// measures the monitor and takes the biggest exact-4:3 window. The live
// choice carries the check mark; picking a row applies the size at once.
void Menus::buildResolution(Panel& p, const std::vector<std::string>& options, int current) {
    p.clear();
    p.setDim(235);

    p.addText("RESOLUTION", {112.f, 26.f}, kYellow, 16.f);
    p.addText("AUTO = BEST FOR YOUR SCREEN", {112.f, 50.f}, kWhite, 6.f);

    for (int i = 0; i < static_cast<int>(options.size()); ++i)
        p.addButton(BtnResPick + i, options[static_cast<std::size_t>(i)],
                    {112.f, 66.f + 18.f * static_cast<float>(i)}, {128.f, 14.f}, 8.f,
                    i == current ? Panel::Icon::Check : Panel::Icon::None);

    p.addButton(BtnBack, "BACK", {112.f, 214.f}, {64.f, 14.f}, 8.f, Panel::Icon::Back);
}

// v0.1.6: shown when a player clicks a size while RESOLUTION is still AUTO -
// the same WARNING! layout as the uninstall dialog (red headline, the safe
// choice lands first, Esc and B close it). AUTO already measures the screen,
// so the change is optional and the player gets room to reconsider.
void Menus::buildResAutoWarning(Panel& p) {
    p.clear();
    p.setDim(245);

    p.addText("WARNING!", {112.f, 52.f}, kRed, 16.f);
    p.addText("RESOLUTION IS ON AUTO",        {112.f, 92.f},  kWhite);
    p.addText("THIS CHANGE IS NOT NECESSARY", {112.f, 104.f}, kWhite);
    p.addText("AUTO FITS YOUR SCREEN BEST!",  {112.f, 126.f}, kRed);
    p.addText("THE GAME WILL GO FULLSCREEN",  {112.f, 146.f}, kCyan);

    // CANCEL is added first, so the arrow keys land on it first (the safe choice)
    p.addButton(BtnQuitCancel, "CANCEL",   {152.f, 186.f}, {72.f, 18.f});
    p.addButton(BtnQuitYes,    "CONTINUE", {72.f, 186.f},  {72.f, 18.f});
}

void Menus::buildAbout(Panel& p, const std::string& ver, UpdateChecker::State st, bool offline) {
    p.clear();
    p.setDim(235);

    p.addText("ABOUT", {112.f, 20.f}, kYellow, 16.f);
    p.addText(std::string("WORD-MAN  V") + WORDMAN_VERSION, {112.f, 42.f}, kYellow);
    p.addText("FAN-MADE PAC-MAN STYLE", {112.f, 56.f}, kWhite);
    p.addText("WORD FINDING GAME",     {112.f, 68.f}, kWhite);
    p.addText("DEV: L-MALAKAR",        {112.f, 86.f}, kOrange);

    // The updater's verdict, rebuilt live whenever its state moves: the
    // CHECK UPDATE button answers right here, and a newer release
    // additionally pops the one-click dialog over this page.
    const char* note = "LINKS OPEN IN YOUR BROWSER";   // Idle: nothing checked yet
    sf::Color noteColor = kWhite;
    std::string versioned;
    switch (st) {
        case UpdateChecker::Checking:
            note = "CHECKING GITHUB..."; noteColor = kWhite; break;
        case UpdateChecker::UpToDate:
            versioned = std::string("V") + WORDMAN_VERSION + " IS THE LATEST";
            note = versioned.c_str(); noteColor = kCyan; break;
        case UpdateChecker::Available:
            versioned = "V" + ver + " IS OUT!";
            note = versioned.c_str(); noteColor = kYellow; break;
        case UpdateChecker::Downloading:
            note = "DOWNLOADING UPDATE..."; noteColor = kYellow; break;
        case UpdateChecker::Ready:
            note = "INSTALLING THE UPDATE..."; noteColor = kYellow; break;
        case UpdateChecker::Failed:
            note = "CHECK FAILED - OFFLINE?"; noteColor = kRed; break;
        case UpdateChecker::Revoked:
            versioned = std::string("V") + WORDMAN_VERSION + " WAS REMOVED";
            note = versioned.c_str(); noteColor = kRed; break;
        default: break;
    }
    p.addText(note, {112.f, 100.f}, noteColor, 8.f);

    // The browser links need an internet connection: when the update check
    // says this machine is offline they go dull and unclickable (the CHECK
    // UPDATE button stays alive — offline it is exactly what explains why).
    p.addButton(BtnAboutSrc,    "SOURCE CODE",       {112.f, 114.f}, kBtn, 8.f, Panel::Icon::Code,     !offline);
    p.addButton(BtnAboutZip,    "SOURCE ZIP",        {112.f, 134.f}, kBtn, 8.f, Panel::Icon::Download, !offline);
    p.addButton(BtnAboutBug,    "REPORT A BUG",      {112.f, 154.f}, kBtn, 8.f, Panel::Icon::Bug,      !offline);
    p.addButton(BtnAboutFeat,   "NEW FEATURE",       {112.f, 174.f}, kBtn, 8.f, Panel::Icon::Plus,     !offline);
    p.addButton(BtnAboutDev,    "DEV PROFILE",       {112.f, 194.f}, kBtn, 8.f, Panel::Icon::Person,   !offline);
    // v0.1.6: CHECK UPDATE wears its own magnifier now - the tray arrow that
    // it used to share with SOURCE ZIP stays on SOURCE ZIP alone, so the two
    // download-ish rows read differently at a glance.
    p.addButton(BtnCheckUpdate, "CHECK UPDATE",    {112.f, 214.f}, kBtn, 8.f, Panel::Icon::Refresh);
    // v0.1.6: HELP (the F1 page) joins BACK on the bottom line. It stays
    // clickable even when the update check says this machine is offline -
    // the F1 key opens the same page from anywhere, and the browser answers
    // for itself when there is no internet.
    p.addButton(BtnHelp,        "HELP",              {82.f, 234.f}, {56.f, 16.f}, 8.f, Panel::Icon::F1);
    p.addButton(BtnAboutBack,   "BACK",              {142.f, 234.f}, {56.f, 16.f}, 8.f, Panel::Icon::Back);
}

void Menus::buildScores(Panel& p, int classic, int word, int snake) {
    p.clear();
    p.setDim(235);

    p.addText("HIGH SCORES", {112.f, 26.f}, kYellow, 16.f);
    p.addText("THE BEST RUN ON EACH MAP", {112.f, 50.f}, kWhite, 6.f);

    p.addText("CLASSIC",      {64.f, 86.f},  kCyan);
    p.addText(std::to_string(classic), {138.f, 86.f},  kWhite);
    p.addIconButton(BtnResetClassic, Panel::Icon::Trash, {186.f, 86.f}, {18.f, 14.f});
    p.addText("WORD FINDING", {64.f, 116.f}, kCyan);
    p.addText(std::to_string(word),    {138.f, 116.f}, kWhite);
    p.addIconButton(BtnResetWord, Panel::Icon::Trash, {186.f, 116.f}, {18.f, 14.f});
    p.addText("PAC-SNAKE",    {64.f, 146.f}, kCyan);
    p.addText(std::to_string(snake),   {138.f, 146.f}, kWhite);
    p.addIconButton(BtnResetSnake, Panel::Icon::Trash, {186.f, 146.f}, {18.f, 14.f});

    // Full-width stack: "RESET ALL" is 9 chars + icon — too wide for the
    // half-width pair, its centered label ran into the glyph. The About
    // page's full-width rows fit icon and text side by side.
    p.addButton(BtnResetAllScores, "RESET ALL", {112.f, 180.f}, kBtn, 8.f, Panel::Icon::Restart);
    // v0.1.7: the history system's PROFILE page joins BACK on the bottom
    // line - the same half-width pair the INFO page carries (HELP | BACK).
    // The career page reads the whole profile.txt: every run, win, kill,
    // death and level the player ever banked, per mode and lifetime.
    p.addButton(BtnProfile,     "PROFILE", {82.f, 206.f}, {56.f, 14.f}, 8.f);
    p.addButton(BtnScoresBack,  "BACK",    {142.f, 206.f}, {56.f, 14.f}, 8.f);
}

// The PROFILE page (v0.1.7): the player's whole career, read straight out
// of the history system. A per-mode table (runs, deaths, kills, best level)
// and the lifetime rows underneath - dots, pellets, fruit, level clears,
// word wins, the tail's kills, extra lives and the time actually played.
// RESET SCORES never touches any of it: the high scores are the files this
// page is opened from, the profile is the history behind them.
// The bottom line is a half-width pair: SHARE opens the share sheet (the
// clipboard route and the app rows live there now); BACK leaves the page.
void Menus::buildProfile(Panel& p, bool justShared) {
    p.clear();
    p.setDim(235);

    p.addText("PROFILE",                {112.f, 22.f}, kYellow, 16.f);
    if (justShared)
        p.addText("COPIED TO CLIPBOARD!", {112.f, 44.f}, kYellow, 6.f);
    else
        p.addText("EVERY RUN REMEMBERED",   {112.f, 44.f}, kWhite, 6.f);

    // The per-mode table: three number columns, one row per stat. The label
    // column sits left (left-aligned so long words never cross the table),
    // the numbers are centered in their columns like the scores page's.
    p.addText("CLASSIC", {100.f, 58.f}, kCyan, 6.f);
    p.addText("WORD",    {148.f, 58.f}, kCyan, 6.f);
    p.addText("SNAKE",   {196.f, 58.f}, kCyan, 6.f);

    struct Row { const char* label; int a, b, c; };
    const Row rows[] = {
        { "RUNS",       Profile::runs(Profile::Mode::Classic),
                        Profile::runs(Profile::Mode::Word),
                        Profile::runs(Profile::Mode::Snake) },
        { "DEATHS",     Profile::deaths(Profile::Mode::Classic),
                        Profile::deaths(Profile::Mode::Word),
                        Profile::deaths(Profile::Mode::Snake) },
        { "KILLS",      Profile::kills(Profile::Mode::Classic),
                        Profile::kills(Profile::Mode::Word),
                        Profile::kills(Profile::Mode::Snake) },
        { "BEST LEVEL", Profile::bestLevel(Profile::Mode::Classic),
                        Profile::bestLevel(Profile::Mode::Word),
                        Profile::bestLevel(Profile::Mode::Snake) },
    };
    for (int i = 0; i < 4; ++i) {
        const float y = 72.f + 12.f * i;
        p.addText(rows[i].label, {20.f, y}, kWhite, 6.f, Panel::Align::Left);
        p.addText(std::to_string(rows[i].a), {100.f, y}, kWhite, 6.f);
        p.addText(std::to_string(rows[i].b), {148.f, y}, kWhite, 6.f);
        p.addText(std::to_string(rows[i].c), {196.f, y}, kWhite, 6.f);
    }

    // The lifetime block: one centered line per pair, the time in yellow.
    p.addText("LIFETIME", {112.f, 124.f}, kCyan, 6.f);
    p.addText("DOTS " + std::to_string(Profile::dotsEaten())
              + " - PELLETS " + std::to_string(Profile::pelletsEaten())
              + " - FRUIT " + std::to_string(Profile::fruitEaten()),
              {112.f, 138.f}, kWhite, 6.f);
    p.addText("LEVELS CLEARED " + std::to_string(Profile::levelsCleared())
              + " - WORDS WON " + std::to_string(Profile::wordWins()),
              {112.f, 152.f}, kWhite, 6.f);
    p.addText("TAIL KILLS " + std::to_string(Profile::tailKills())
              + " - EXTRA LIVES " + std::to_string(Profile::extraLives()),
              {112.f, 166.f}, kWhite, 6.f);
    p.addText("TIME PLAYED " + Profile::timePlayed(), {112.f, 180.f}, kYellow, 6.f);

    // The bottom pair (the INFO page's HELP | BACK shape): SHARE opens the
    // share sheet, BACK closes the page.
    p.addButton(BtnProfileShare, "SHARE", {82.f, 208.f}, {56.f, 14.f}, 8.f, Panel::Icon::Share);
    p.addButton(BtnProfileBack,  "BACK",  {142.f, 208.f}, {56.f, 14.f}, 8.f, Panel::Icon::Back);
}

// The share sheet (v0.1.7): opened by the PROFILE page's SHARE button - the
// career card leaves the game the way other games hand a profile off. COPY
// TEXT keeps the always-works clipboard route (the PROFILE page answers
// COPIED TO CLIPBOARD! when the sheet closes); the app rows open a
// pre-filled share in the player's own browser - WhatsApp and Telegram
// carry the whole card into a chat, X posts the short line, Facebook and
// Reddit share the repo link, EMAIL sends the card as the message body.
// BACK returns to the career page.
void Menus::buildShare(Panel& p) {
    p.clear();
    p.setDim(235);

    p.addText("SHARE", {112.f, 26.f}, kYellow, 16.f);
    p.addText("WHERE SHOULD IT GO?", {112.f, 48.f}, kWhite, 6.f);

    // One centered column - the About page's shape - so the arrows walk it
    // top to bottom with no cone detours: the clipboard route first (it
    // works offline too), then the apps, BACK at the foot of the stack.
    p.addButton(BtnShareCopy,     "COPY TEXT",   {112.f, 74.f},  kBtn, 8.f, Panel::Icon::Share);
    p.addButton(BtnShareWhatsapp, "WHATSAPP",    {112.f, 96.f},  kBtn, 8.f);
    p.addButton(BtnShareTelegram, "TELEGRAM",    {112.f, 118.f}, kBtn, 8.f);
    p.addButton(BtnShareTwitter,  "TWITTER / X", {112.f, 140.f}, kBtn, 8.f);
    p.addButton(BtnShareFacebook, "FACEBOOK",    {112.f, 162.f}, kBtn, 8.f);
    p.addButton(BtnShareReddit,   "REDDIT",      {112.f, 184.f}, kBtn, 8.f);
    p.addButton(BtnShareEmail,    "EMAIL",       {112.f, 206.f}, kBtn, 8.f, Panel::Icon::Letter);
    p.addButton(BtnShareBack,     "BACK",        {112.f, 228.f}, kBtn, 8.f, Panel::Icon::Back);
}

// The locked skin's info page (opened by the (i) in the skin box's corner):
// LOCKED + the reveal goal until one run reaches it, then the mission and its
// persisted N/M progress underneath.
void Menus::buildSkinInfo(Panel& p, Skins::Skin s) {
    p.clear();
    p.setDim(235);
    p.setMcBox(sf::FloatRect({16.f, 10.f}, {192.f, 216.f}));   // the Minecraft-style text box

    const bool unlocked = Skins::isUnlocked(s);
    p.addText(Skins::displayName(s), {112.f, 26.f}, kYellow, 16.f);

    if (unlocked) {
        p.addText("UNLOCKED!",               {112.f, 78.f}, kCyan);
        p.addText("EQUIP IT IN THE SKIN BOX", {112.f, 92.f}, kWhite);
    } else if (!Skins::gateCrossed(s)) {   // not that good yet: the mission stays secret
        p.addText("LOCKED!",   {112.f, 78.f}, kRed);
        p.addText(gateLine(s), {112.f, 96.f}, kWhite, 6.f);
    } else if (s == Skins::Skin::MsPack) {
        p.addText("THE MISSION",        {112.f, 50.f}, kWhite, 6.f);
        p.addText("CLEAR LEVELS 1-3",   {112.f, 78.f}, kCyan);
        p.addText("WITHOUT DYING ONCE", {112.f, 92.f}, kCyan);
        p.addText("PROGRESS: " + progressLine(s), {112.f, 116.f}, kYellow);
    } else if (s == Skins::Skin::BadMan) {
        p.addText("THE MISSION", {112.f, 50.f}, kWhite, 6.f);
        p.addText("EAT " + std::to_string(Skins::PICKUPS_TARGET) + " PICKUPS", {112.f, 78.f}, kCyan);
        p.addText("IN TOTAL, ANY MODE", {112.f, 92.f}, kCyan);
        p.addText("PROGRESS: " + progressLine(s), {112.f, 116.f}, kYellow);
    } else {
        p.addText("THE MISSION", {112.f, 50.f}, kWhite, 6.f);
        p.addText("EAT " + std::to_string(Skins::GHOSTS_TARGET) + " GHOSTS", {112.f, 78.f}, kCyan);
        p.addText("IN TOTAL, ANY MODE", {112.f, 92.f}, kCyan);
        p.addText("PROGRESS: " + progressLine(s), {112.f, 116.f}, kYellow);
    }

    p.addButton(BtnSkinInfoBack, "BACK", {112.f, 210.f}, kBtn, 8.f, Panel::Icon::Back);
}

// A locked mode row's (i) page: the exact unlock rule. Unlocked rows have no
// (i) at all, so the page only ever shows for locked modes. Same page style
// as the skin mission box - a Minecraft-style text box over a dim screen.
// The COMING SOON slot's (i) opens a page that only says COMING SOON!!: the
// mode stays nameless until it ships.
void Menus::buildModeInfo(Panel& p, ModeInfoPage m) {
    p.clear();
    p.setDim(235);
    p.setMcBox(sf::FloatRect({16.f, 10.f}, {192.f, 216.f}));

    if (m == MiWord) {
        p.addText("WORD FINDING", {112.f, 26.f}, kYellow, 16.f);
        p.addText("LOCKED!", {112.f, 62.f}, kRed);
        p.addText("REACH 1000 POINTS",      {112.f, 96.f}, kWhite, 6.f);
        p.addText("AND LEVEL 2 IN CLASSIC", {112.f, 108.f}, kWhite, 6.f);
        p.addText("SCORE AND LEVEL IN THE SAME",  {112.f, 144.f}, kWhite, 6.f);
        p.addText("CLASSIC RUN TO UNLOCK A MODE", {112.f, 156.f}, kWhite, 6.f);
    } else if (m == MiSnake) {
        p.addText("PAC-SNAKE", {112.f, 26.f}, kYellow, 16.f);
        p.addText("LOCKED!", {112.f, 62.f}, kRed);
        p.addText("REACH 2000 POINTS",      {112.f, 96.f}, kWhite, 6.f);
        p.addText("AND LEVEL 4 IN CLASSIC", {112.f, 108.f}, kWhite, 6.f);
        p.addText("SCORE AND LEVEL IN THE SAME",  {112.f, 144.f}, kWhite, 6.f);
        p.addText("CLASSIC RUN TO UNLOCK A MODE", {112.f, 156.f}, kWhite, 6.f);
    } else {
        p.addText("COMING SOON!!", {112.f, 84.f}, kOrange);
    }

    p.addButton(BtnModesInfoBack, "BACK", {112.f, 210.f}, kBtn, 8.f, Panel::Icon::Back);
}
