#include "enemy/ghost.h"

#include <algorithm>
#include <iostream>
#include <random>

namespace {
std::mt19937& rng() {
    static std::mt19937 gen{std::random_device{}()};
    return gen;
}
const int kOpposite[5] = {0, 2, 1, 4, 3};

// The shipped sprites are Blinky-red; every ghost recolors that body color
// to its own at load time. Eye whites and pupils are left alone, so all four
// ghosts come out pixel-identical to their old per-ghost sprites.
const sf::Color kBodyBase(255, 0, 0);

void recolorBody(GifAnimation& anim, const sf::Color& body) {
    for (sf::Texture& tex : anim.frames) {
        sf::Image img = tex.copyToImage();
        const sf::Vector2u size = img.getSize();
        for (unsigned y = 0; y < size.y; ++y)
            for (unsigned x = 0; x < size.x; ++x)
                if (img.getPixel({x, y}) == kBodyBase) img.setPixel({x, y}, body);
        // same-size in-memory reload - on the impossible failure the frame
        // simply keeps its pre-recolor content
        if (!tex.loadFromImage(img)) std::cerr << "[Gfx] frame reload failed\n";
    }
}

// Right-facing frames: a mirrored copy of the left-facing ones (the ghost
// body is symmetric and the eyes mirror correctly).
void mirrorAnim(const GifAnimation& src, GifAnimation& dst) {
    dst.delays = src.delays;
    auto mirror = [](const std::vector<sf::Texture>& in) {
        std::vector<sf::Texture> out;
        out.reserve(in.size());
        for (const sf::Texture& t : in) {
            sf::Image img = t.copyToImage();
            img.flipHorizontally();
            sf::Texture nt;
            if (!nt.loadFromImage(img)) std::cerr << "[Gfx] mirrored frame reload failed\n";
            out.push_back(std::move(nt));
        }
        return out;
    };
    dst.frames     = mirror(src.frames);
    dst.frightened = mirror(src.frightened);
    dst.flashing   = mirror(src.flashing);
}
}

Ghost::Ghost(const std::string& name, sf::Vector2f houseSpot, sf::Color body)
    : m_name(name), m_house(houseSpot), m_body(body) {}

bool Ghost::load(const std::string& dir) {
    std::string base = dir;
    if (!base.empty() && base.back() != '/' && base.back() != '\\') base += '/';

    // One sprite set for all four ghosts: enemy_up / enemy_down / enemy_side
    // (left-facing). Right is mirrored from left and the body is recolored
    // per ghost - the files on disk stay exactly one small set.
    const char* names[3] = {"enemy_up", "enemy_down", "enemy_side"};
    for (int d = 1; d <= 3; ++d)
        if (!m_anims[d].load(base + "enemy/" + names[d - 1] + std::string(".gif"))) return false;
    mirrorAnim(m_anims[3], m_anims[4]);
    for (int d = 1; d <= 4; ++d) recolorBody(m_anims[d], m_body);

    m_sprite.emplace(m_anims[3].frames[0]);
    reset();
    return true;
}

// ---------------------------------------------------------------- state changes

void Ghost::startActive() {
    m_state  = State::Active;
    m_col    = 14;
    m_row    = 11;
    m_dir    = 3;                 // leaves heading left, 4 pixels past the door
    m_offset = 4.f;
    m_pos    = {112.f, 92.f};
}

void Ghost::reset() {
    m_frightened = false;
    m_flash = false;
    m_animFrame = 0;
    m_animTimer = 0.f;
    m_path.clear();
    m_pathIdx = 0;

    if (startsOutside()) {
        startActive();
    } else {
        m_state = State::InHouse;
        m_pos = m_house;
        m_dir = 1;
        m_bobDir = -1.f;
    }
}

// The scared look follows the player's skin: every direction's animation
// rebuilds its frightened frames in the given body colour (the white flash
// frames never change). Animations that never loaded answer with a no-op.
void Ghost::setScaredBody(sf::Color body) {
    for (GifAnimation& a : m_anims) a.setScaredBody(body);
}

void Ghost::release() {
    if (m_state != State::InHouse) return;
    m_state = State::Leaving;
    m_path = {{112.f, 116.f}, {112.f, 92.f}};   // to the middle, then up through the door
    m_pathIdx = 0;
}

void Ghost::reverse() {
    if (m_state != State::Active) return;
    m_col += kDX[m_dir];
    m_row += kDY[m_dir];
    m_dir = kOpposite[m_dir];
    m_offset = 8.f - m_offset;
}

void Ghost::frighten() {
    if (m_state == State::Eaten || m_state == State::Entering) return;
    m_frightened = true;
    m_flash = false;
    reverse();
}

void Ghost::getEaten() {
    m_frightened = false;
    m_flash = false;
    if (m_state == State::Active) {
        m_state = State::Eaten;                 // eyes run home along the maze
    } else {
        m_state = State::Entering;              // eaten inside the house: go straight back
        m_path = {{112.f, 116.f}};
        m_pathIdx = 0;
    }
}

// ---------------------------------------------------------------- movement

float Ghost::currentSpeed() const {
    if (m_state == State::Eaten) return kSpeedEyes;
    bool tunnel = (m_row == 14) && (m_col <= 4 || m_col >= 23);
    if (tunnel) return m_vTunnel;
    if (m_frightened) return m_vFright;
    return m_elroySpeed > 0.f ? m_elroySpeed : m_vNormal;
}

bool Ghost::followPath(float dist) {
    while (dist > 1e-5f && m_pathIdx < m_path.size()) {
        sf::Vector2f d = m_path[m_pathIdx] - m_pos;
        float len = std::hypot(d.x, d.y);
        if (len < 1e-4f) { ++m_pathIdx; continue; }

        if (std::fabs(d.x) > std::fabs(d.y)) m_dir = d.x < 0.f ? 3 : 4;
        else                                  m_dir = d.y < 0.f ? 1 : 2;

        float s = std::min(dist, len);
        m_pos += d / len * s;
        dist -= s;
        if (s >= len - 1e-4f) ++m_pathIdx;
    }
    return m_pathIdx >= m_path.size();
}

bool Ghost::stepOpen(int col, int row, int dir) const {
    return m_box && m_box->tileOpenMap(4.f + 8.f * col, 4.f + 8.f * row, kDX[dir], kDY[dir]);
}

// Called when the ghost arrives at a tile center: pick the direction to leave by
void Ghost::chooseDirection(const GhostContext& ctx) {
    const int back = kOpposite[m_dir];
    const bool scared = m_frightened && m_state == State::Active;

    // Pac-Snake: active ghosts dodge the tail instead of killing themselves
    // on it. Three refusals, in rising order of desperation: a step onto a
    // solid segment is refused outright (rank 3); a step into a pocket the
    // tail has already sealed is refused too (rank 2 - the ghost would only
    // get trapped); and when nothing ahead is safe the ghost turns back the
    // way it came (the retreat). Only a ghost sealed in from every side -
    // which only the player can arrange - still meets the tail. While a
    // power-pellet phase runs the tail is blue, the passable colour: the
    // probe answers false for every tile, so the ghosts stop dodging and
    // cross it as freely as Pac-Man does. Outside Pac-Snake mode the probe
    // is null and every exit ranks 0, which makes this function behave
    // exactly like the arcade rule below.
    const bool dodge = (ctx.tailSolid != nullptr) && m_state == State::Active;
    auto tailAt = [&ctx](int c, int r) { return ctx.tailSolid && (*ctx.tailSolid)(c, r); };

    sf::Vector2f target{0.f, 0.f};
    if (m_state == State::Eaten)  target = {13.5f, 11.f};              // above the door
    else if (!scared)             target = (ctx.chase || m_elroySpeed > 0.f)
                                         ? chaseTarget(ctx, {static_cast<float>(m_col), static_cast<float>(m_row)})
                                         : scatterTarget();

    // The arcade checks up, left, down, right: that order breaks ties
    static const int order[4] = {1, 3, 2, 4};
    // Four tiles where ghosts may not turn upward (above the house and in the lower middle)
    const bool noUpTile = (m_col == 12 || m_col == 15) && (m_row == 11 || m_row == 23);

    // A pocket is a region the tail has closed off: from the tile the step
    // would land on, flood through open, tail-free tiles (the tile we stand
    // on is walled off for the flood - that is the way back). A region of a
    // handful of tiles is a trap the tail built; the ghost refuses to enter
    // and waits for the tail to melt instead. Big regions are the maze at
    // large and flood freely.
    constexpr int kPocketTiles = 8;
    auto sealedAhead = [&](int d) {
        const int sc = m_col + kDX[d], sr = m_row + kDY[d];
        unsigned char seen[36][38] = {};            // indexed [col + 3][row + 3]
        int qc[36 * 38], qr[36 * 38];
        int head = 0, tail = 0, count = 0;
        qc[tail] = sc; qr[tail] = sr; ++tail;
        seen[sc + 3][sr + 3] = 1;
        while (head < tail && count <= kPocketTiles) {
            const int c = qc[head], r = qr[head]; ++head;
            ++count;
            for (int e = 1; e <= 4; ++e) {
                const int nc = c + kDX[e], nr = r + kDY[e];
                if (nc < -3 || nc > 32 || nr < -3 || nr > 34) continue;
                if (seen[nc + 3][nr + 3]) continue;
                seen[nc + 3][nr + 3] = 1;
                if (nc == m_col && nr == m_row) continue;   // the way home is no exit
                if (!stepOpen(c, r, e)) continue;
                if (tailAt(nc, nr)) continue;
                qc[tail] = nc; qr[tail] = nr; ++tail;
            }
        }
        return count <= kPocketTiles;               // flood exhausted inside a handful of tiles
    };

    // Exit ranks: 0 = a safe corridor, 2 = a sealed pocket, 3 = into the
    // tail. The best rank wins; inside one rank the arcade's greedy target
    // distance picks (the frightened dice roll inside the winning rank).
    int candDir[4], candRank[4];
    int n = 0;
    for (int d : order) {
        if (d == back || !stepOpen(m_col, m_row, d)) continue;
        if (d == 1 && noUpTile && m_state == State::Active && !scared) continue;
        int rank = 0;
        if (dodge) {
            if (tailAt(m_col + kDX[d], m_row + kDY[d])) rank = 3;
            else if (sealedAhead(d))                    rank = 2;
        }
        candDir[n] = d; candRank[n] = rank; ++n;
    }
    // Turning back is the escape hatch: it outranks pockets and the tail
    // (the corridor the ghost came along was live), but it never beats a
    // forward exit - so chasing, scatter and scared wandering keep their flow.
    const bool retreat = dodge && stepOpen(m_col, m_row, back) &&
                         !tailAt(m_col + kDX[back], m_row + kDY[back]);

    int bestRank = 99, best = -1;
    float bestDist = 1e9f;
    for (int i = 0; i < n; ++i) {
        if (retreat && candRank[i] > 1) continue;       // worse than turning back: skip
        const float dx = static_cast<float>(m_col + kDX[candDir[i]]) - target.x;
        const float dy = static_cast<float>(m_row + kDY[candDir[i]]) - target.y;
        const float dist = dx * dx + dy * dy;
        if (candRank[i] < bestRank || (candRank[i] == bestRank && dist < bestDist)) {
            bestRank = candRank[i]; best = candDir[i]; bestDist = dist;
        }
    }

    if (best < 0) {                                 // nothing forward: turn around
        if (retreat) { m_dir = back; return; }      // dodge: back out while the tail melts
        m_dir = stepOpen(m_col, m_row, back) ? back : m_dir;   // dead end (arcade rule)
        return;
    }
    if (scared) {
        int pool[4], m = 0;
        for (int i = 0; i < n; ++i)
            if (candRank[i] == bestRank && !(retreat && candRank[i] > 1)) pool[m++] = candDir[i];
        if (m > 0) {
            std::uniform_int_distribution<int> pick(0, m - 1);
            best = pool[pick(rng())];
        }
    }
    m_dir = best;
}

void Ghost::stepActive(float dist, const GhostContext& ctx) {
    while (dist > 1e-5f) {
        float step = std::min(dist, 8.f - m_offset);
        m_offset += step;
        dist -= step;

        if (m_offset >= 7.9999f) {                  // arrived at the next tile center
            m_col += kDX[m_dir];
            m_row += kDY[m_dir];
            m_offset = 0.f;

            // Tunnel: leaving one side comes out the other
            if (m_dir == 3 && m_col <= -2)      m_col = 29;
            else if (m_dir == 4 && m_col >= 29) m_col = -2;

            // Eyes reached the spot above the door: enter the house
            if (m_state == State::Eaten && m_row == 11 && (m_col == 13 || m_col == 14)) {
                m_pos = {4.f + 8.f * m_col, 4.f + 8.f * m_row};
                m_state = State::Entering;
                m_path = {{112.f, 92.f}, {112.f, 116.f}};
                m_pathIdx = 0;
                return;
            }
            chooseDirection(ctx);
        }
    }
    m_pos = sf::Vector2f(4.f + 8.f * m_col + static_cast<float>(kDX[m_dir]) * m_offset,
                         4.f + 8.f * m_row + static_cast<float>(kDY[m_dir]) * m_offset);
}

// ---------------------------------------------------------------- update / draw

void Ghost::update(float dt, const GhostContext& ctx) {
    switch (m_state) {
        case State::InHouse:
            m_pos.y += m_bobDir * kSpeedBob * dt;
            if (m_pos.y < m_house.y - 4.f) { m_pos.y = m_house.y - 4.f; m_bobDir =  1.f; }
            if (m_pos.y > m_house.y + 4.f) { m_pos.y = m_house.y + 4.f; m_bobDir = -1.f; }
            m_dir = m_bobDir < 0.f ? 1 : 2;
            break;

        case State::Leaving:
            if (followPath(kSpeedHouse * dt)) startActive();
            break;

        case State::Entering:
            if (followPath(kSpeedEyes * dt)) {      // back inside: come out again
                m_state = State::Leaving;
                m_path = {{112.f, 116.f}, {112.f, 92.f}};
                m_pathIdx = 0;
            }
            break;

        case State::Active:
        case State::Eaten:
            {
                float v = currentSpeed();
                if (m_speedLimit > 0.f) v = std::min(v, m_speedLimit);   // keep a gap to the ghost ahead
                stepActive(v * dt, ctx);
            }
            break;
    }

    // GIF animation
    const GifAnimation& a = m_anims[m_dir];
    if (!a.frames.empty()) {
        if (m_animFrame >= a.frames.size()) m_animFrame = 0;
        m_animTimer += dt;
        while (m_animTimer >= a.delays[m_animFrame]) {
            m_animTimer -= a.delays[m_animFrame];
            m_animFrame = (m_animFrame + 1) % a.frames.size();
        }
    }
}

void Ghost::draw(sf::RenderTarget& target, sf::Vector2f origin, float scale) {
    sf::Vector2f p = origin + m_pos * scale;
    if (m_hidden) return;                       // hidden during the ghost-eaten freeze
    const bool eyesOnly = (m_state == State::Eaten || m_state == State::Entering);

    if (eyesOnly) {
        // Eaten ghost: only the eyes, looking where it travels
        float r = 2.4f * scale, rp = 1.2f * scale;
        sf::CircleShape white(r), pupil(rp);
        white.setFillColor(sf::Color::White);
        pupil.setFillColor(sf::Color(33, 33, 255));
        white.setOrigin({r, r});
        pupil.setOrigin({rp, rp});
        sf::Vector2f look(static_cast<float>(kDX[m_dir]) * 1.2f * scale,
                          static_cast<float>(kDY[m_dir]) * 1.2f * scale);
        for (float sx : {-3.f, 3.f}) {
            sf::Vector2f eye = p + sf::Vector2f(sx * scale, -1.f * scale);
            white.setPosition(eye);
            pupil.setPosition(eye + look);
            target.draw(white);
            target.draw(pupil);
        }
        return;
    }

    if (!m_sprite) return;
    const GifAnimation& a = m_anims[m_dir];
    if (a.frames.empty()) return;

    size_t i = m_animFrame % a.frames.size();
    const sf::Texture& tex = m_frightened ? (m_flash ? a.flashing[i] : a.frightened[i]) : a.frames[i];

    m_sprite->setTexture(tex, true);
    sf::Vector2u sz = tex.getSize();
    m_sprite->setOrigin({sz.x / 2.f, sz.y / 2.f});
    m_sprite->setPosition(p);
    m_sprite->setScale({scale, scale});
    target.draw(*m_sprite);
}
