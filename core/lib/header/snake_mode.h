#pragma once
#include <SFML/Graphics.hpp>
#include <deque>

// Pac-Snake mode: the tail Pac-Man drags behind him.
//
// Every tile the head leaves becomes a tail segment that lingers behind him
// (oldest first). Ghosts that touch a solid segment die like frightened ones;
// Pac-Man himself dies when he enters a solid segment. A segment only becomes
// solid after a short delay, so turning around into the tile you just left is
// never an unfair death, and while a power-pellet phase runs, self-crossing
// is forgiven completely. Eating grows the tail, time shrinks it: the tail is
// a creature that needs feeding, and the maze fills with your own body.
//
// Zero assets: segments are drawn as small circles, tinted the equipped
// skin's body colour (setSolidColor; yellow when unset) - cyan while a phase
// runs, the passable colour, which also stops the ghosts from dodging it -
// blinking the solid colour through the phase's last seconds as the
// "solid again" warning.
// Coordinates follow the ghost tile convention: tile
// centers sit at (4 + 8*col, 4 + 8*row) map pixels, tile size 8 (see ghost.cpp).
class SnakeTrail {
public:
    void setTransform(sf::Vector2f origin, float scale) { m_origin = origin; m_scale = scale; }

    // The tail wears the player's skin: it drags behind the pac's body, so it
    // takes that body's colour (Skins::tailColor). Call once per fresh run -
    // the skin cannot change while a run is playing. Defaults to yellow.
    void setSolidColor(sf::Color c) { m_solid = c; }

    void reset();                       // empty tail (new game, new level, respawn)
    void grow(int dots);                // dots eaten: the tail keeps kGrowPerDot more tiles
    void startPhase(float seconds);     // pellet: crossing your own tail is forgiven
    bool phaseActive() const { return m_phase > 0.f; }
    int  length()       const { return static_cast<int>(m_cells.size()); }

    // Pac-Snake ghost AI: "is this tile (maze tile coordinates) one of my
    // solid segments?" Active ghosts ask this while choosing a direction,
    // so they weave around the body instead of killing themselves on it.
    bool solidCellAt(int col, int row) const;

    // Advance the trail's own clock (game time: frozen while the game freezes),
    // apply decay, and record the tile the head just left. Call once per frame
    // while playing, after the player has moved.
    void update(float dt, sf::Vector2f headWindowPos);

    // True when the head stands on one of its own solid segments (self-collision).
    // Always false while a phase runs.
    bool hitsHead(sf::Vector2f headWindowPos) const;

    // True when a body at this position (map pixels) overlaps a solid segment.
    // Ghost bodies ask this; the reach is the same 6 map pixels the
    // ghost-vs-Pac-Man collision uses.
    bool solidAtMap(sf::Vector2f mapPos) const;

    void draw(sf::RenderTarget& target) const;

private:
    struct Cell {
        int   col;
        int   row;
        float vacated;                  // trail time when the head left this tile
    };

    sf::Vector2i cellOfMap(sf::Vector2f mapPos) const;
    sf::Vector2f centerOf(sf::Vector2i cell) const {
        return {4.f + 8.f * static_cast<float>(cell.x), 4.f + 8.f * static_cast<float>(cell.y)};
    }
    bool solid(const Cell& c) const { return m_time - c.vacated >= kSolidDelay; }

    sf::Vector2f m_origin{0.f, 0.f};
    float        m_scale = 1.f;
    sf::Color    m_solid{255, 255, 0};   // the tail's solid colour (the skin's body)
    std::deque<Cell> m_cells;           // oldest first, newest last
    sf::Vector2i m_headCell{0, 0};      // the tile the head is in right now (not a segment yet)
    bool         m_hasHead = false;
    int          m_budget = 0;          // how many segments the tail may keep (never above kMaxCells)
    float        m_time = 0.f;          // trail time in seconds (game time)
    float        m_decayTimer = 0.f;
    float        m_phase = 0.f;         // seconds of self-cross forgiveness left

    static constexpr int   kGrowPerDot = 3;     // tail tiles gained per food dot
    static constexpr int   kMaxCells   = 60;    // hard cap: about a quarter of the corridors
    static constexpr float kDecayEvery = 1.5f;  // one tile of budget melts away per this many seconds
    static constexpr float kSolidDelay = 0.4f;  // a vacated tile turns solid after this long
    static constexpr float kPhaseWarn  = 2.0f;  // the tail blinks its solid colour through the
                                                // phase's last two seconds: crossing is ending
};
