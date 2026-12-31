#include "player.h"

#include <fstream>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <iterator>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_GIF
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool Player::loadGif(const std::string& path, Animation& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[Player] Cannot open: " << path << "\n";
        return false;
    }
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),
                                      std::istreambuf_iterator<char>());
    // The game's GIFs are a few KB; anything huge is not a game asset.
    // The cap also keeps the size inside int for the decoder call (a value
    // above INT_MAX would truncate to a negative and confuse the parser).
    if (bytes.size() > 32u * 1024u * 1024u) {
        std::cerr << "[Player] GIF too large: " << path << "\n";
        return false;
    }

    int* delays = nullptr;
    int w = 0, h = 0, frameCount = 0, comp = 0;
    unsigned char* data = stbi_load_gif_from_memory(
        bytes.data(), static_cast<int>(bytes.size()),
        &delays, &w, &h, &frameCount, &comp, 4);   // force RGBA
    if (!data || w <= 0 || h <= 0 || frameCount <= 0 ||
        static_cast<long long>(w) * h * frameCount > 64LL * 1024 * 1024) {
        std::cerr << "[Player] Failed to decode GIF: " << path << "\n";
        if (data)   stbi_image_free(data);
        if (delays) stbi_image_free(delays);
        return false;
    }

    out.frames.clear();
    out.delays.clear();
    out.frames.reserve(frameCount);

    const size_t frameSize = static_cast<size_t>(w) * h * 4;
    for (int i = 0; i < frameCount; ++i) {
        sf::Image img(sf::Vector2u(static_cast<unsigned>(w), static_cast<unsigned>(h)),
                      data + i * frameSize);
        sf::Texture tex;
        if (!tex.loadFromImage(img)) {
            std::cerr << "[Player] Texture failed: " << path << "\n";
            stbi_image_free(data);
            if (delays) stbi_image_free(delays);
            return false;
        }
        out.frames.push_back(tex);

        float d = delays ? delays[i] / 1000.f : 0.1f;
        if (d < 0.02f) d = 0.1f;                   // many GIFs store 0 delay
        out.delays.push_back(d);
    }

    stbi_image_free(data);
    if (delays) stbi_image_free(delays);
    return !out.frames.empty();
}

bool Player::load(const std::string& dir) {
    std::string base = dir;
    if (!base.empty() && base.back() != '/' && base.back() != '\\') base += '/';

    // One movement GIF for all four directions: the sprite is rotated
    // 0/90/180/270 degrees to face where Pac-Man goes.
    if (!loadGif(base + "Pac-Man-move.gif", m_move)) return false;

    loadGif(base + "Pac-Man (Death Animation).gif", m_death);   // optional: skipped if missing

    m_sprite.emplace(m_move.frames[0]);
    sf::Vector2u size = m_move.frames[0].getSize();
    m_sprite->setOrigin({size.x / 2.f, size.y / 2.f});   // position = center

    m_lastDir = Direction::None;
    m_frame = 0;
    m_timer = 0.f;
    return true;
}

Player::Animation& Player::current() {
    // A recolored skin (cookie blue / bad-man silver) walks around in its own
    // frames once they are built - and only while the cache really is his
    if ((m_skin == Skins::Skin::CookieMan || m_skin == Skins::Skin::BadMan) &&
        m_skinMoveFor == m_skin && !m_skinMove.frames.empty()) return m_skinMove;
    return m_move;                     // the same frames; facing comes from the rotation
}

void Player::setSkin(Skins::Skin s) {
    m_skin = s;
    // Classic / Ms Pack walk in the plain GIF (the bow is drawn over it)
    if (s != Skins::Skin::CookieMan && s != Skins::Skin::BadMan) return;
    if (!m_skinMove.frames.empty() && m_skinMoveFor == s) return;   // already built for him
    // Cookie-Man and BAD-MAN: one recolored copy of the movement frames each,
    // rebuilt when the worn recolor skin changes (the cache holds one body)
    m_skinMove.delays = m_move.delays;
    m_skinMove.frames.clear();
    for (const sf::Texture& tex : m_move.frames) {
        sf::Image img = tex.copyToImage();
        Skins::recolorImage(img, s);
        sf::Texture recolored;
        if (!recolored.loadFromImage(img)) {
            std::cerr << "[Player] Skin recolor failed\n";
            m_skinMove.frames.clear();
            m_skinMoveFor = Skins::Skin::None;
            return;
        }
        m_skinMove.frames.push_back(recolored);
    }
    m_skinMoveFor = s;
    // the death animation wears the same body (skipped when the GIF is absent)
    if (!m_death.frames.empty()) {
        m_skinDeath.delays = m_death.delays;
        m_skinDeath.frames.clear();
        for (const sf::Texture& tex : m_death.frames) {
            sf::Image img = tex.copyToImage();
            Skins::recolorImage(img, s);
            sf::Texture recolored;
            if (!recolored.loadFromImage(img)) break;
            m_skinDeath.frames.push_back(recolored);
        }
    }
}

void Player::setDirection(Direction d) {
    if (d == Direction::None) return;
    m_dir = d;            // starting heading
    m_moving = true;      // from now on Pac-Man never stops by himself
}

void Player::handleInput() {
    namespace K = sf::Keyboard;

    // The steering keys come from the user's bindings; without them (m_binds
    // == null) the built-in arrows + WASD are used.
    auto held = [&](KeyBinds::Action a, K::Key fallback) {
        return K::isKeyPressed(m_binds ? m_binds->key(a) : fallback);
    };

    bool down[4] = {
        held(KeyBinds::Action::Up,    K::Key::Up)    || held(KeyBinds::Action::AltUp,    K::Key::W),
        held(KeyBinds::Action::Down,  K::Key::Down)  || held(KeyBinds::Action::AltDown,  K::Key::S),
        held(KeyBinds::Action::Left,  K::Key::Left)  || held(KeyBinds::Action::AltLeft,  K::Key::A),
        held(KeyBinds::Action::Right, K::Key::Right) || held(KeyBinds::Action::AltRight, K::Key::D)
    };
    const Direction dirs[4] = {Direction::Up, Direction::Down, Direction::Left, Direction::Right};

    // Gamepad: left stick or D-pad counts as held keys
    if (sf::Joystick::isConnected(0)) {
        float jx = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::X);
        float jy = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::Y);
        float px = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::PovX);
        float py = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::PovY);
        if (jy < -50.f || py >  50.f) down[0] = true;     // up
        if (jy >  50.f || py < -50.f) down[1] = true;     // down
        if (jx < -50.f || px < -50.f) down[2] = true;     // left
        if (jx >  50.f || px >  50.f) down[3] = true;     // right
    }

    // Ordered list of held keys: the newest held key is the wanted direction.
    // Releasing a key removes it, which cancels a pending turn.
    for (int i = 0; i < 4; ++i) {
        auto it = std::find(m_held.begin(), m_held.end(), dirs[i]);
        if (down[i] && it == m_held.end())       m_held.push_back(dirs[i]);
        else if (!down[i] && it != m_held.end()) m_held.erase(it);
    }
    m_wanted = m_held.empty() ? Direction::None : m_held.back();
}

namespace {
sf::Vector2f dirVec(Direction d) {
    switch (d) {
        case Direction::Up:    return {0.f, -1.f};
        case Direction::Down:  return {0.f,  1.f};
        case Direction::Left:  return {-1.f, 0.f};
        case Direction::Right: return {1.f,  0.f};
        default:               return {0.f,  0.f};
    }
}

// The movement GIF faces right; rotation turns him to the wanted side.
sf::Angle dirAngle(Direction d) {
    switch (d) {
        case Direction::Down:  return sf::degrees(90.f);
        case Direction::Left:  return sf::degrees(180.f);
        case Direction::Up:    return sf::degrees(270.f);
        default:               return sf::Angle::Zero;   // Right
    }
}
}

void Player::update(float dt) {
    if (!m_sprite) return;

    if (m_dying) { updateDeath(dt); return; }

    bool advancing = false;

    if (m_moving) {
        if (m_box) {
            // Direction enum order (None, Up, Down, Left, Right) matches MapBox's 0..4 codes
            int dir = static_cast<int>(m_dir);
            advancing = m_box->advance(m_pos, dir, static_cast<int>(m_wanted), m_speed * dt);
            m_dir = static_cast<Direction>(dir);
        } else {
            if (m_wanted != Direction::None) m_dir = m_wanted;
            m_pos += dirVec(m_dir) * (m_speed * dt);
            advancing = true;
        }
    }

    Animation& anim = current();
    if (anim.frames.empty()) return;

    if (m_dir != m_lastDir) {          // direction changed -> switch GIF
        m_lastDir = m_dir;
        if (m_frame >= anim.frames.size()) m_frame = 0;
        m_timer = 0.f;
    }

    if (advancing) {                   // animation freezes while blocked by a wall
        m_timer += dt;
        while (m_timer >= anim.delays[m_frame]) {
            m_timer -= anim.delays[m_frame];
            m_frame = (m_frame + 1) % anim.frames.size();
        }
    }

    m_sprite->setTexture(anim.frames[m_frame], true);
    m_sprite->setPosition(m_pos);
    // Left is a mirror of the right-facing GIF, not a 180-degree turn: turned
    // upside down, the bow and the eyes would end up below the head
    const bool left = (m_dir == Direction::Left);
    m_sprite->setRotation(left ? sf::Angle::Zero : dirAngle(m_dir));
    m_sprite->setScale({left ? -m_scale : m_scale, m_scale});
}

void Player::draw(sf::RenderTarget& target) {
    if (!m_sprite) return;
    if (m_dying && m_deathDone) return;                  // he has disappeared
    const bool mirrored = (m_dir == Direction::Left) && !m_dying;
    if (!m_box) {
        target.draw(*m_sprite);
        Skins::drawOverlays(target, m_skin, m_pos, dirAngle(m_dir), m_scale, !m_dying, mirrored);
        return;
    }

    // Clip to the map so Pac-Man disappears into the tunnel
    // instead of showing up in the black margin around the maze
    sf::Vector2f ts(target.getSize());
    sf::FloatRect r = m_box->getMapRect();
    sf::View old = target.getView();

    // Where the map rectangle lands on screen with the current (letterboxed) view
    sf::Vector2f p0(target.mapCoordsToPixel(r.position, old));
    sf::Vector2f p1(target.mapCoordsToPixel(r.position + r.size, old));

    sf::View clip(r);
    clip.setViewport(sf::FloatRect({p0.x / ts.x, p0.y / ts.y},
                                   {(p1.x - p0.x) / ts.x, (p1.y - p0.y) / ts.y}));
    target.setView(clip);
    target.draw(*m_sprite);
    Skins::drawOverlays(target, m_skin, m_pos, dirAngle(m_dir), m_scale, !m_dying, mirrored);
    target.setView(old);
}
void Player::startDeath() {
    m_dying = true;
    m_deathDone = false;
    m_frame = 0;
    m_timer = 0.f;
    m_held.clear();
    m_wanted = Direction::None;
}

void Player::revive() {
    m_dying = false;
    m_deathDone = false;
    m_frame = 0;
    m_timer = 0.f;
    m_lastDir = Direction::None;      // forces the normal sprite to refresh
    m_held.clear();
    m_wanted = Direction::None;
}

void Player::updateDeath(float dt) {
    if (!m_sprite) return;
    if (m_death.frames.empty()) { m_deathDone = true; return; }   // no GIF: skip the animation

    if (!m_deathDone) {
        m_timer += dt;
        while (m_timer >= m_death.delays[m_frame]) {
            if (m_frame + 1 >= m_death.frames.size()) {            // last frame shown: finished
                m_deathDone = true;
                m_timer = 0.f;
                break;
            }
            m_timer -= m_death.delays[m_frame];
            ++m_frame;
        }
    }

    // v0.1.6 fix: BAD-MAN's death wore the shipped yellow frames - only
    // COOKIE-MAN was tested against the recolor. Both recolor skins wear
    // their own body through the whole death animation now (the size guard
    // still falls back when the GIF recolor failed or is missing).
    const bool recoloredBody = (m_skin == Skins::Skin::CookieMan || m_skin == Skins::Skin::BadMan);
    const sf::Texture& tex =
        (recoloredBody && m_skinDeath.frames.size() == m_death.frames.size())
            ? m_skinDeath.frames[m_frame] : m_death.frames[m_frame];
    m_sprite->setTexture(tex, true);
    sf::Vector2u sz = tex.getSize();
    m_sprite->setOrigin({sz.x / 2.f, sz.y / 2.f});                // the death GIF may have another size
    m_sprite->setPosition(m_pos);
    m_sprite->setRotation(sf::Angle::Zero);                       // the death GIF spins by itself
    m_sprite->setScale({m_scale, m_scale});
}
