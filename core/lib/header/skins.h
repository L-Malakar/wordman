#pragma once
#include <SFML/Graphics.hpp>

// Player skins: the same Pac-Man, dressed in code. No new image files - the
// bow and the eyes are drawn as shapes over the movement GIF frames, and the
// cookie body is the shipped texture recolored pixel by pixel (a plain sprite
// tint would turn the yellow body green, not blue).
//
// Unlocking: every skin hides behind a MISSION that is tracked across runs
// and shown (with its N/M progress) on the locked skin's info page:
//   - MS. PACK: clear levels 1-3 in ONE run without dying once — the best
//     attempt is kept, shown as N/3;
//   - COOKIE-MAN: eat 50 ghosts in total, any mode, any number of runs, N/50;
//   - BAD-MAN: eat 20 pickups in total, any mode, any number of runs, N/20.
// A locked skin's mission stays secret until one run reaches the skin's
// LEVEL + SCORE gate; the skin box shows that gate until then.
// The flags, the progress and the equipped choice are saved to
// main/Data/User_data/skins.txt and survive restarts.
namespace Skins {
enum class Skin { Classic = 0, MsPack, CookieMan, BadMan, None = -1 };
inline constexpr int COUNT = 4;             // Classic, Ms Pack, Cookie-Man, Bad-Man

inline constexpr int MS_CLEAN_TARGET = 3;   // levels 1-3 without dying once
inline constexpr int GHOSTS_TARGET   = 50;  // ghosts eaten in total (Cookie-Man)
inline constexpr int PICKUPS_TARGET  = 20;  // pickups eaten in total (Bad-Man)

void        load();                            // read the save file (call once at startup)
bool        isUnlocked(Skin s);
Skin        selected();                        // the equipped skin
bool        select(Skin s);                    // equip + save; false when s is locked
Skin        skinAt(int index);                 // 0..COUNT-1 -> Skin (wraps safely)
int         index(Skin s);

const char* displayName(Skin s);

// ---- mission progress (persisted; feeds the info page's N/3, N/50 and N/20) ----
int  msCleanBest();                            // best levels cleared in one run without dying
int  ghostsTotal();                            // ghosts eaten over every run so far
int  pickupsTotal();                           // pickups eaten over every run so far
Skin noteLevelCleared(int levelJustCleared, int deathsThisRun);   // mission book-keeping;
Skin noteGhostsEaten(int n);                                      // both return the skin they
Skin notePickupsEaten(int n);                                     // unlock, or Skin::None

// ---- the reveal gate: a locked skin's MISSION stays secret until one run
//      reaches its level AND score; until then the info page says LOCKED ----
int  gateLevel(Skin s);                        // 0 = no gate (the classic skin)
int  gateScore(Skin s);
bool gateCrossed(Skin s);                      // the goal was reached once (persisted)
bool noteRunGate(int level, int score);        // per-frame book-keeping; true when a gate is
                                               // newly crossed (the caller refreshes the title)

// ---- the maze wears the skin too ----
// Wall colors, per skin: Classic keeps the blue that ships in the map file;
// Ms Pack paints the walls pink, Cookie-Man a cookie gray.
sf::Color   wallColor(Skin s);                 // the maze walls
sf::Color   wallFlash(Skin s);                 // the pale color the wall flash switches to
sf::Color   tailColor(Skin s);                 // the pac-snake tail: the skin's body color
sf::Color   scaredColor(Skin s);               // the frightened ghost body (power-pellet phase)

// ---- rendering helpers (shared by the player, the HUD life icons and the
//      menu preview) ----
void recolorImage(sf::Image& img, Skin s);    // yellow body -> cookie blue, alpha kept

// Draws the skin decorations of a pac whose sprite center is `center`, facing
// `facing` (the movement GIF faces right at angle zero), scaled so that one
// sprite pixel is `scale` window pixels. `mirrored` flips the decorations
// horizontally, matching a pac that runs left by mirroring instead of turning
// upside down - that is what keeps the bow on top of the head and the eyes
// looking where he goes. `alive` = false hides the decorations while the death
// animation plays (the death GIF has its own art).
void drawOverlays(sf::RenderTarget& target, Skin s, sf::Vector2f center,
                  sf::Angle facing, float scale, bool alive, bool mirrored = false);
}
