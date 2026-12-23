#pragma once
#include <SFML/Graphics.hpp>

// Player skins: the same Pac-Man, dressed in code. No new image files - the
// bow and the eyes are drawn as shapes over the movement GIF frames, and the
// cookie body is the shipped texture recolored pixel by pixel (a plain sprite
// tint would turn the yellow body green, not blue).
//
// Unlocking: a skin is earned in ANY mode when one run reaches the level AND
// holds the score at the same time. The flags and the equipped choice are
// saved to main/Data/User_data/skins.txt and survive restarts.
namespace Skins {
enum class Skin { Classic = 0, MsPack, CookieMan, None = -1 };
inline constexpr int COUNT = 3;   // Classic, MsPack, CookieMan

void        load();                            // read the save file (call once at startup)
bool        isUnlocked(Skin s);
Skin        selected();                        // the equipped skin
bool        select(Skin s);                    // equip + save; false when s is locked
Skin        skinAt(int index);                 // 0..COUNT-1 -> Skin (wraps safely)
int         index(Skin s);

// The goal line under the locked skins: reach the level AND the score in one run
int         needLevel(Skin s);                 // 0 = unlocked from the start
int         needScore(Skin s);
const char* displayName(Skin s);

// Progress check while a run is going: unlocks and saves the first skin whose
// goal is met, returns it (Skin::None when nothing new was earned)
Skin        checkProgress(int level, int score);

// ---- the maze wears the skin too ----
// Wall colors, per skin: Classic keeps the blue that ships in the map file;
// Ms Pack paints the walls pink, Cookie-Man a cookie gray.
sf::Color   wallColor(Skin s);                 // the maze walls
sf::Color   wallFlash(Skin s);                 // the pale color the wall flash switches to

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
