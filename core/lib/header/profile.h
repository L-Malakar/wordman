#pragma once
#include <string>

// The player's history: everything Word-Man remembers about the person
// playing it, saved to main/Data/User_data/profile.txt and shown on the
// PROFILE page (the button beside BACK on the HIGH SCORES page). Just like
// any other game's career page: every run started, ghost killed, death
// suffered and level cleared is kept - per mode where it makes sense,
// lifetime everywhere else - plus dots, power pellets, fruit, the tail's
// kills, extra lives and the time actually spent playing.
//
// The high scores live in their own files (highscore*.txt) and RESET SCORES
// wipes only those: the profile is history, and history survives a reset.
// The file is written at run events (a run started, a death, a level clear,
// the game over, the menu, the exit) - never per frame.
namespace Profile {
enum class Mode { Classic = 0, Word, Snake };
inline constexpr int MODE_COUNT = 3;       // Classic, Word Finding, PAC-SNAKE

void load();                               // once at startup (a missing file is a fresh profile)
void save();                               // flushed at the run events above

// ---- the game reports; every note* call is cheap and rare ----
void noteRun(Mode m);                      // a run began (first PLAY and every retry alike)
void noteDeath(Mode m);                    // one life lost
void noteGhosts(Mode m, int frightened, int tail);   // ghosts eaten; the tail's kills count too
void noteDots(int food, int power);        // dots and power pellets eaten (kept in memory
                                           // until the next event flushes the file)
void noteFruit(int n);                     // bonus fruit
void noteLevelCleared(Mode m, int levelJustCleared); // levels++, best level, word wins
void noteExtraLife();                      // the 10,000-point life
void noteGameOver(Mode m, int levelDiedOn);          // the run's last word: best level, save
void tickTime(float dt, bool playing);     // seconds on the clock while the maze actually runs

// ---- the PROFILE page reads these ----
int  runs(Mode m);                         // runs played (attempts, retries included)
int  deaths(Mode m);
int  kills(Mode m);                        // ghosts eaten (frightened + tail kills)
int  bestLevel(Mode m);                    // the highest level ever reached (0 = never played)
int  levelsCleared();                      // every level clear, every mode
int  wordWins();                           // Word Finding words completed
int  dotsEaten();
int  pelletsEaten();
int  fruitEaten();
int  tailKills();                          // PAC-SNAKE: ghosts the solid tail ate
int  extraLives();
std::string timePlayed();                  // "3H 24M" / "42M" / "0M"
std::string shareText();                   // the whole career as a paste-ready block,
                                           // repo link included - the share sheet's
                                           // COPY TEXT payload (v0.1.7)
std::string shareSummary();                // the same career as one URL-safe line -
                                           // headline, best levels, the clock and the
                                           // repo link - for the app rows that take a
                                           // short text (the X post, the Reddit title)
}
