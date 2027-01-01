#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

#include "enemy/blinky.h"
#include "enemy/pinky.h"
#include "enemy/inky.h"
#include "enemy/clyde.h"
#include "level_config.h"
#include "skins.h"

struct EnemyResult {
    bool playerHit   = false;   // a ghost caught Pac-Man
    int  ghostsEaten = 0;       // ghosts Pac-Man ate this frame
    int  score       = 0;       // points for those ghosts (200, 400, 800, 1600)
    sf::Vector2f eatenAt{0.f, 0.f};   // where the last ghost was eaten (map pixels)
};

// Owns the four ghosts: scatter/chase timing, scared mode, house release, collisions.
class EnemyManager {
public:
    EnemyManager();
    EnemyManager(const EnemyManager&) = delete;
    EnemyManager& operator=(const EnemyManager&) = delete;

    bool load(const std::string& dir);
    void setMap(const MapBox* box);
    void setTransform(sf::Vector2f origin, float scale) { m_origin = origin; m_scale = scale; }

    void reset();                                          // everyone back to the start
    void markNewLevel() { m_afterDeath = false; m_counterBase = 0; m_elroyHold = false; }
    void markDeath(int dotsEaten) { m_afterDeath = true; m_counterBase = dotsEaten; m_elroyHold = true; }

    // Call every frame: speeds, scatter/chase timing and Blinky's speed-up for this level
    void setDifficulty(int level, const LevelConfig& cfg, float topSpeed, int dotsLeft);

    void frighten(float seconds, int flashes = 5);         // power pellet eaten
    void hideEaten(bool hide);                             // hides the eaten ghost during the freeze

    // The frightened ghost body follows the player's skin, picked in ONE
    // place: applySkin(s) dresses all four ghosts as cookies under
    // COOKIE-MAN, in Skins::scaredColor(s) for every other skin. Call at
    // every fresh run AND whenever the equipped skin changes on the home
    // menu - the skin is fixed only while a run is playing.
    void applySkin(Skins::Skin s);
    // The two looks applySkin chooses between: the frightened body in one
    // colour (rebuilds the scared frames of all four ghosts), or plain
    // cookies (the COOKIE-MAN variant).
    void setScaredColor(sf::Color body);
    void setCookieBodies();

    // Pac-Snake mode: the ghosts read the tail through this probe (tile
    // coordinates -> "is this a solid segment?") and dodge it while picking
    // directions (see Ghost::chooseDirection). The probe stays valid for the
    // manager's life; outside Pac-Snake the trail it reads is just empty,
    // and while a power-pellet phase runs the trail answers false for every
    // tile - a blue tail is the passable colour, so nobody dodges it.
    void setTrailProbe(std::function<bool(int, int)> probe) { m_tailSolid = std::move(probe); }

    // playerWindowPos: Pac-Man's center in window coordinates
    // playerDir: 1 up, 2 down, 3 left, 4 right
    // dotsEaten: dots eaten so far this level
    EnemyResult update(float dt, sf::Vector2f playerWindowPos, int playerDir, int dotsEaten);

    // Pac-Snake mode: every active ghost whose body sits on a solid trail cell
    // is eaten exactly like a frightened catch (eyes run home along the maze).
    // `solid` receives ghost positions in map pixels and answers whether a
    // solid tail cell overlaps them. Returns how many ghosts died; `eatenAt`
    // (optional) receives the last victim's position in map pixels.
    int killByTrail(const std::function<bool(sf::Vector2f mapPos)>& solid,
                    sf::Vector2f* eatenAt = nullptr);

    void draw(sf::RenderTarget& target);

    // For the background sound
    bool anyFrightened() const { return m_frightTimer > 0.f; }
    bool anyEaten() const {                                // eyes running back to the house
        for (const Ghost* g : m_ghosts)
            if (g->state() == Ghost::State::Eaten || g->state() == Ghost::State::Entering) return true;
        return false;
    }

private:
    static constexpr int   kPhaseCount = 7;
    static constexpr float kHitbox = 8.f;   // ghosts closer than this (map pixels) can't travel stacked

    Blinky m_blinky;
    Pinky  m_pinky;
    Inky   m_inky;
    Clyde  m_clyde;
    Ghost* m_ghosts[4];

    const MapBox* m_box = nullptr;
    sf::Vector2f  m_origin{0.f, 0.f};
    float         m_scale = 1.f;

    LevelConfig m_cfg;
    std::function<bool(int, int)> m_tailSolid;   // Pac-Snake: solid-tail probe for the ghost AI
    int   m_level = 1;
    int   m_phase = 0;          // index into the schedule (even = scatter, odd = chase)
    float m_phaseTimer = 0.f;
    float m_frightTimer = 0.f;
    float m_flashTime = 2.f;    // how long the scared ghosts flash at the end
    int   m_chain = 0;          // ghosts eaten in this scared period
    int   m_lastDots = 0;
    float m_idleTimer = 0.f;    // time since the last dot was eaten
    bool  m_afterDeath = false; // after a death, ghosts use a separate dot counter
    bool  m_elroyHold = false;  // after a death, Cruise Elroy waits for the first dot (arcade rule)
    int   m_counterBase = 0;
};
