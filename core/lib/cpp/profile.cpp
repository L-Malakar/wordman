#include "profile.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
const char* kSavePath = "main/Data/User_data/profile.txt";

// Per-mode history and the lifetime totals. Everything sits behind the same
// rule as the skins save: parse what is there, clamp nonsense to zero, and
// a missing file is simply a player who never played.
std::array<int, Profile::MODE_COUNT> s_runs   = {};
std::array<int, Profile::MODE_COUNT> s_deaths = {};
std::array<int, Profile::MODE_COUNT> s_kills  = {};
std::array<int, Profile::MODE_COUNT> s_best   = {};   // highest level reached, per mode
int  s_tail    = 0;                    // ghosts the PAC-SNAKE tail ate
int  s_levels  = 0;                    // levels cleared, every mode
int  s_words   = 0;                    // Word Finding words completed
int  s_dots    = 0;
int  s_pellets = 0;
int  s_fruit   = 0;
int  s_extras  = 0;                    // extra lives earned at 10,000 points
long s_seconds = 0;                    // time the maze actually ran
float s_timeAccum = 0.f;               // the sub-second remainder of the ticks

int idx(Profile::Mode m) {
    const int i = static_cast<int>(m);
    return (i >= 0 && i < Profile::MODE_COUNT) ? i : 0;
}

void save() {
    // The folder is made at startup, but make it here too: a save must never
    // be lost just because the folder was wiped while the game was running
    std::error_code ec;
    std::filesystem::create_directories("main/Data/User_data", ec);
    std::ofstream f(kSavePath);
    if (!f) {
        std::cerr << "[Profile] Cannot save: " << kSavePath << "\n";
        return;
    }
    f << "runs0="   << s_runs[idx(Profile::Mode::Classic)]   << "\n"
      << "runs1="   << s_runs[idx(Profile::Mode::Word)]      << "\n"
      << "runs2="   << s_runs[idx(Profile::Mode::Snake)]     << "\n"
      << "deaths0=" << s_deaths[idx(Profile::Mode::Classic)] << "\n"
      << "deaths1=" << s_deaths[idx(Profile::Mode::Word)]    << "\n"
      << "deaths2=" << s_deaths[idx(Profile::Mode::Snake)]   << "\n"
      << "kills0="  << s_kills[idx(Profile::Mode::Classic)]  << "\n"
      << "kills1="  << s_kills[idx(Profile::Mode::Word)]     << "\n"
      << "kills2="  << s_kills[idx(Profile::Mode::Snake)]    << "\n"
      << "best0="   << s_best[idx(Profile::Mode::Classic)]   << "\n"
      << "best1="   << s_best[idx(Profile::Mode::Word)]      << "\n"
      << "best2="   << s_best[idx(Profile::Mode::Snake)]     << "\n"
      << "tail="    << s_tail    << "\n"
      << "levels="  << s_levels  << "\n"
      << "words="   << s_words   << "\n"
      << "dots="    << s_dots    << "\n"
      << "pellets=" << s_pellets << "\n"
      << "fruit="   << s_fruit   << "\n"
      << "extras="  << s_extras  << "\n"
      << "time="    << s_seconds << "\n";
}
}

namespace Profile {

void load() {
    std::ifstream f(kSavePath);
    if (!f) return;                        // fresh install: the profile starts empty
    std::string line;
    while (std::getline(f, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        long long value = 0;
        try {
            value = std::stoll(line.substr(eq + 1));
        } catch (const std::exception&) {
            continue;                      // malformed line: ignore it
        }
        if (value < 0) value = 0;          // a negative is never history
        const int v = static_cast<int>(std::min<long long>(value, 2000000000LL));
        if      (key == "runs0")   s_runs[idx(Mode::Classic)]   = v;
        else if (key == "runs1")   s_runs[idx(Mode::Word)]      = v;
        else if (key == "runs2")   s_runs[idx(Mode::Snake)]     = v;
        else if (key == "deaths0") s_deaths[idx(Mode::Classic)] = v;
        else if (key == "deaths1") s_deaths[idx(Mode::Word)]    = v;
        else if (key == "deaths2") s_deaths[idx(Mode::Snake)]   = v;
        else if (key == "kills0")  s_kills[idx(Mode::Classic)]  = v;
        else if (key == "kills1")  s_kills[idx(Mode::Word)]     = v;
        else if (key == "kills2")  s_kills[idx(Mode::Snake)]    = v;
        else if (key == "best0")   s_best[idx(Mode::Classic)]   = v;
        else if (key == "best1")   s_best[idx(Mode::Word)]      = v;
        else if (key == "best2")   s_best[idx(Mode::Snake)]     = v;
        else if (key == "tail")    s_tail    = v;
        else if (key == "levels")  s_levels  = v;
        else if (key == "words")   s_words   = v;
        else if (key == "dots")    s_dots    = v;
        else if (key == "pellets") s_pellets = v;
        else if (key == "fruit")   s_fruit   = v;
        else if (key == "extras")  s_extras  = v;
        else if (key == "time")    s_seconds = std::min<long long>(value, 4000000000LL);
    }
}

void save() { ::save(); }              // the flush the exit paths call (the notes below save
                                       // at their own events; the dots' memory rides along)

void noteRun(Mode m) {
    ++s_runs[idx(m)];
    ::save();
}

void noteDeath(Mode m) {
    ++s_deaths[idx(m)];
    ::save();
}

void noteGhosts(Mode m, int frightened, int tail) {
    if (frightened <= 0 && tail <= 0) return;
    s_kills[idx(m)] += frightened + tail;
    s_tail += std::max(tail, 0);
    ::save();
}

void noteDots(int food, int power) {
    if (food <= 0 && power <= 0) return;
    s_dots    += std::max(food, 0);
    s_pellets += std::max(power, 0);   // no save here: the dots arrive in bursts, the
                                       // next run event flushes the file for them
}

void noteFruit(int n) {
    if (n <= 0) return;
    s_fruit += n;
    ::save();
}

void noteLevelCleared(Mode m, int levelJustCleared) {
    ++s_levels;
    const int i = idx(m);
    s_best[i] = std::max(s_best[i], levelJustCleared + 1);   // the next level is now reached
    if (m == Mode::Word) ++s_words;    // completing the word IS the level clear there
    ::save();
}

void noteExtraLife() {
    ++s_extras;
    ::save();
}

void noteGameOver(Mode m, int levelDiedOn) {
    const int i = idx(m);
    s_best[i] = std::max(s_best[i], levelDiedOn);   // the level being fought counts as reached
    ::save();                           // also the flush for the run's dots and seconds
}

void tickTime(float dt, bool playing) {
    if (!playing || dt <= 0.f) return;
    s_timeAccum += dt;
    while (s_timeAccum >= 1.f) {       // whole seconds only: the file stores an integer
        s_timeAccum -= 1.f;
        ++s_seconds;
    }
}

int runs(Mode m)        { return s_runs[idx(m)]; }
int deaths(Mode m)      { return s_deaths[idx(m)]; }
int kills(Mode m)       { return s_kills[idx(m)]; }
int bestLevel(Mode m)   { return s_best[idx(m)]; }
int levelsCleared()     { return s_levels; }
int wordWins()          { return s_words; }
int dotsEaten()         { return s_dots; }
int pelletsEaten()      { return s_pellets; }
int fruitEaten()        { return s_fruit; }
int tailKills()         { return s_tail; }
int extraLives()        { return s_extras; }

std::string timePlayed() {
    const long long h = s_seconds / 3600;
    const long long m = (s_seconds % 3600) / 60;
    if (h > 0) return std::to_string(h) + "H " + (m < 10 ? "0" : "") + std::to_string(m) + "M";
    return std::to_string(m) + "M";
}

std::string shareText() {
    // The share sheet's COPY TEXT payload (v0.1.7): the whole career as one
    // paste-ready block for anywhere a friend might read it, closing with
    // the repo link so they can download and play too. Same numbers and
    // wording the PROFILE page shows, summed across the modes like the
    // headline of a score sheet.
    const auto sum = [](const std::array<int, MODE_COUNT>& a) {
        return a[idx(Mode::Classic)] + a[idx(Mode::Word)] + a[idx(Mode::Snake)];
    };
    return "MY WORD-MAN PROFILE\n"
           "RUNS "    + std::to_string(sum(s_runs)) +
           " - DEATHS " + std::to_string(sum(s_deaths)) +
           " - KILLS "  + std::to_string(sum(s_kills)) + "\n"
           "BEST LEVEL: CLASSIC " + std::to_string(s_best[idx(Mode::Classic)])
         + " - WORD "  + std::to_string(s_best[idx(Mode::Word)])
         + " - SNAKE " + std::to_string(s_best[idx(Mode::Snake)]) + "\n"
           "DOTS "    + std::to_string(s_dots)
         + " - PELLETS " + std::to_string(s_pellets)
         + " - FRUIT "   + std::to_string(s_fruit) + "\n"
           "LEVELS CLEARED " + std::to_string(s_levels)
         + " - WORDS WON " + std::to_string(s_words) + "\n"
           "TAIL KILLS " + std::to_string(s_tail)
         + " - EXTRA LIVES " + std::to_string(s_extras) + "\n"
           "TIME PLAYED " + timePlayed() + "\n"
           "PLAY FREE: https://github.com/L-Malakar/Wordman";
}

std::string shareSummary() {
    // The share sheet's short line (v0.1.7): the same career as ONE line,
    // for the app rows that carry a short text instead of the whole card
    // (the X post and the Reddit title). One line also means one
    // percent-encodable run with no newlines to survive a URL.
    const auto sum = [](const std::array<int, MODE_COUNT>& a) {
        return a[idx(Mode::Classic)] + a[idx(Mode::Word)] + a[idx(Mode::Snake)];
    };
    return "MY WORD-MAN PROFILE"
           " - RUNS "   + std::to_string(sum(s_runs))
         + " - DEATHS " + std::to_string(sum(s_deaths))
         + " - KILLS "  + std::to_string(sum(s_kills))
         + " - BEST LEVELS CLASSIC " + std::to_string(s_best[idx(Mode::Classic)])
         + " / WORD "  + std::to_string(s_best[idx(Mode::Word)])
         + " / SNAKE " + std::to_string(s_best[idx(Mode::Snake)])
         + " - TIME PLAYED " + timePlayed()
         + " - PLAY FREE: https://github.com/L-Malakar/Wordman";
}
}
