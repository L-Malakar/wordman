#include "snake_mode.h"

#include <algorithm>
#include <cmath>

void SnakeTrail::reset() {
    m_cells.clear();
    m_hasHead = false;
    m_budget = 0;
    m_time = 0.f;
    m_decayTimer = 0.f;
    m_phase = 0.f;
}

void SnakeTrail::grow(int dots) {
    if (dots <= 0) return;
    m_budget = std::min(kMaxCells, m_budget + kGrowPerDot * dots);
}

void SnakeTrail::startPhase(float seconds) {
    m_phase = seconds;
}

sf::Vector2i SnakeTrail::cellOfMap(sf::Vector2f mapPos) const {
    // Tile centers at 4 + 8*col (same convention the ghosts use); round to
    // the nearest center so a moving head flips to the next tile at its edge.
    const int col = static_cast<int>(std::lround((mapPos.x - 4.f) / 8.f));
    const int row = static_cast<int>(std::lround((mapPos.y - 4.f) / 8.f));
    return {col, row};
}

void SnakeTrail::update(float dt, sf::Vector2f headWindowPos) {
    m_time += dt;
    if (m_phase > 0.f) m_phase -= dt;

    // The tail needs feeding: one tile of keep-budget melts every kDecayEvery
    // seconds, and a shrinking budget releases the oldest segments first.
    m_decayTimer += dt;
    while (m_decayTimer >= kDecayEvery) {
        m_decayTimer -= kDecayEvery;
        if (m_budget > 0) --m_budget;
    }
    while (static_cast<int>(m_cells.size()) > m_budget)
        m_cells.pop_front();

    const sf::Vector2i cell = cellOfMap((headWindowPos - m_origin) / m_scale);
    if (!m_hasHead) {
        m_headCell = cell;
        m_hasHead = true;
        return;
    }
    if (cell == m_headCell) return;             // still inside the same tile

    m_cells.push_back({m_headCell.x, m_headCell.y, m_time});   // the tile just left
    m_headCell = cell;
    while (static_cast<int>(m_cells.size()) > m_budget)
        m_cells.pop_front();
}

bool SnakeTrail::hitsHead(sf::Vector2f headWindowPos) const {
    if (m_phase > 0.f) return false;            // the pellet forgives self-crossing
    if (m_cells.empty()) return false;
    const sf::Vector2i cell = cellOfMap((headWindowPos - m_origin) / m_scale);
    for (const Cell& c : m_cells)
        if (c.col == cell.x && c.row == cell.y && solid(c)) return true;
    return false;
}

bool SnakeTrail::solidAtMap(sf::Vector2f mapPos) const {
    for (const Cell& c : m_cells) {
        if (!solid(c)) continue;
        const sf::Vector2f d = mapPos - centerOf({c.col, c.row});
        if (d.x * d.x + d.y * d.y <= 36.f) return true;   // 6 map pixels, as ghost-vs-Pac-Man
    }
    return false;
}

// Tile-exact lookup for the ghost AI: the ghosts pick directions per maze
// tile, so they ask per tile (solidAtMap answers with the 6-pixel body reach
// instead, which is what the kill check needs). Unknown tiles are never tail.
bool SnakeTrail::solidCellAt(int col, int row) const {
    for (const Cell& c : m_cells)
        if (c.col == col && c.row == row && solid(c)) return true;
    return false;
}

void SnakeTrail::draw(sf::RenderTarget& target) const {
    if (m_cells.empty()) return;
    const bool phase = m_phase > 0.f;
    // v0.1.6: through the phase's last two seconds the tail blinks its solid
    // colour on the same beat the frightened ghosts flash - the flash previews
    // exactly what the tail turns back into when the crossing grace ends
    // (the tail wears the skin, so the warning wears the skin with it).
    const bool warn = phase && m_phase <= kPhaseWarn;
    const bool blinkSolid = warn && (static_cast<int>(m_phase / 0.2f) % 2 == 0);
    const int n = static_cast<int>(m_cells.size());
    int i = 0;
    for (const Cell& c : m_cells) {
        const sf::Vector2f center = centerOf({c.col, c.row});
        // Tunnel mouth tiles sit outside the drawn maze; never paint there.
        if (center.x < 8.f || center.x > 220.f || center.y < 8.f || center.y > 240.f) { ++i; continue; }

        // Bright at the head, dimmer toward the tail tip; a tile that is not
        // solid yet (the head just left it) shows faintly, so the safe tiles
        // read at a glance. The pellet phase turns the whole tail cyan, and
        // its final seconds blink the tail's own colour (the solid-again
        // warning) - the tail wears the player's skin.
        const bool fresh = !solid(c);
        const int fade = (n > 1) ? (110 + (255 - 110) * i / (n - 1)) : 255;
        sf::Color color = phase ? sf::Color(0, 255, 255) : m_solid;
        if (blinkSolid) color = m_solid;
        color.a = static_cast<std::uint8_t>(fresh ? 80 : fade);

        const float r = 3.f * m_scale;
        sf::CircleShape dot(r);
        dot.setOrigin({r, r});
        dot.setPosition(m_origin + center * m_scale);
        dot.setFillColor(color);
        target.draw(dot);
        ++i;
    }
}
