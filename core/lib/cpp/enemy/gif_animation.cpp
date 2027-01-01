#include "enemy/gif_animation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>

#include "stb_image.h"   // declarations only: the implementation is compiled in player.cpp

namespace {
// The shipped scared blue (what the classic arcade ghosts turn when Pac-Man
// bites a power pellet) - the default body of the frightened frames.
constexpr sf::Color kClassicScared(33, 33, 255);

// The scared recolor, shared by load(), setScaredBody() and setFlashBody():
// every visible pixel becomes the body colour, the near-white eye pixels
// take the eye colour. Coral reads on the darker bodies, but a LIGHT body
// washes it out (BAD-MAN's bright white glare) - there the eyes go plain
// red, the contrast the white body needs.
sf::Image scaredOf(const sf::Image& src, sf::Color body) {
    const bool lightBody = std::min({body.r, body.g, body.b}) >= 200;
    const sf::Color eyes = lightBody ? sf::Color(255, 0, 0)          // red on a light body
                                     : sf::Color(255, 184, 174);     // coral elsewhere
    sf::Image out = src;
    const sf::Vector2u size = src.getSize();
    for (unsigned y = 0; y < size.y; ++y)
        for (unsigned x = 0; x < size.x; ++x) {
            sf::Color c = src.getPixel({x, y});
            if (c.a == 0) continue;
            const bool eye = c.r > 200 && c.g > 200 && c.b > 200;
            out.setPixel({x, y}, eye ? eyes : body);
        }
    return out;
}

// The COOKIE-MAN power look, drawn in code like the skin decorations (no new
// image files): a golden disc with a darker baked edge, a pale highlight on
// the upper-left rim and five hand-placed chocolate chips - the sticker art
// the skin teases, one frame at a time. Every other frame sits one pixel
// lower, a small bob that keeps the cookie alive while it waddles down a
// corridor.
constexpr sf::Color kCookieBase(243, 197, 95);    // the golden dough
constexpr sf::Color kCookieRim(211, 156, 62);     // the darker baked edge
constexpr sf::Color kCookieChip(66, 42, 26);      // the chocolate chips
constexpr sf::Color kCookieHigh(252, 226, 150);   // pale arc, light from top-left

sf::Image cookieFrame(sf::Vector2u size, bool bob) {
    sf::Image img(size, sf::Color::Transparent);
    const float w = static_cast<float>(size.x);
    const float h = static_cast<float>(size.y);
    const float cx = (w - 1.f) * 0.5f;
    const float cy = (h - 1.f) * 0.5f + (bob ? 1.f : 0.f);
    const float r  = std::min(w, h) * 0.5f - 1.f;   // a 12px disc in the 14px frame
    for (unsigned y = 0; y < size.y; ++y)
        for (unsigned x = 0; x < size.x; ++x) {
            const float dx = static_cast<float>(x) - cx;
            const float dy = static_cast<float>(y) - cy;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d > r) continue;
            sf::Color c = kCookieBase;
            if (d > r - 1.35f) c = kCookieRim;      // the baked edge all around
            const float hx = dx + 1.2f, hy = dy + 1.2f;
            const float hd = std::sqrt(hx * hx + hy * hy);
            if (hd > r - 2.1f && hd <= r - 0.9f) c = kCookieHigh;   // pale top-left arc
            img.setPixel({x, y}, c);
        }
    // The chips: fixed spots on the shipped 14x14 grid, scaled to any frame
    // size (every sprite set ships in one size, but the drawing does not
    // care) - and never floating off the dough.
    constexpr float kChips[5][2] = {
        { 4.f / 14.f,  4.f / 14.f}, { 9.f / 14.f, 5.f / 14.f}, { 6.f / 14.f, 8.f / 14.f},
        {10.f / 14.f,  9.f / 14.f}, { 3.f / 14.f, 8.f / 14.f}};
    for (const auto& chip : kChips) {
        const int px = static_cast<int>(chip[0] * w + 0.5f);
        const int py = static_cast<int>(chip[1] * h + 0.5f) + (bob ? 1 : 0);
        if (px < 0 || py < 0 ||
            px >= static_cast<int>(size.x) || py >= static_cast<int>(size.y)) continue;
        const sf::Vector2u spot{static_cast<unsigned>(px), static_cast<unsigned>(py)};
        if (img.getPixel(spot).a != 0) img.setPixel(spot, kCookieChip);
    }
    return img;
}
}

bool GifAnimation::load(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[Ghost] Cannot open: " << path << "\n";
        return false;
    }
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),
                                      std::istreambuf_iterator<char>());
    // Same guard as the player sprites: game GIFs are tiny, and the cap keeps
    // the byte count inside int for the decoder call.
    if (bytes.size() > 32u * 1024u * 1024u) {
        std::cerr << "[Ghost] GIF too large: " << path << "\n";
        return false;
    }

    int* delaysMs = nullptr;
    int w = 0, h = 0, count = 0, comp = 0;
    unsigned char* data = stbi_load_gif_from_memory(
        bytes.data(), static_cast<int>(bytes.size()),
        &delaysMs, &w, &h, &count, &comp, 4);
    if (!data || w <= 0 || h <= 0 || count <= 0 ||
        static_cast<long long>(w) * h * count > 64LL * 1024 * 1024) {
        std::cerr << "[Ghost] Failed to decode GIF: " << path << "\n";
        if (data)    stbi_image_free(data);
        if (delaysMs) stbi_image_free(delaysMs);
        return false;
    }

    frames.clear(); frightened.clear(); flashing.clear(); delays.clear();
    m_base.clear();
    frames.reserve(count); frightened.reserve(count); flashing.reserve(count);
    m_base.reserve(count);

    auto addTexture = [](const sf::Image& img, std::vector<sf::Texture>& out) {
        sf::Texture t;
        if (!t.loadFromImage(img)) return false;
        out.push_back(std::move(t));
        return true;
    };

    const size_t frameSize = static_cast<size_t>(w) * h * 4;
    bool ok = true;
    for (int i = 0; i < count && ok; ++i) {
        sf::Image img(sf::Vector2u(static_cast<unsigned>(w), static_cast<unsigned>(h)),
                      data + i * frameSize);
        // Scared look: the body takes the scared colour (the shipped blue
        // until told otherwise), pale eyes stay light. The flash copy ships
        // as the classic white blink (red eyes on the white body). The base
        // image is kept so setScaredBody / setFlashBody can re-derive both
        // copies (per skin, and per ghost's own colour for the flash).
        m_base.push_back(img);

        ok = addTexture(img, frames)
          && addTexture(scaredOf(img, kClassicScared),          frightened)
          && addTexture(scaredOf(img, sf::Color(255, 255, 255)), flashing);

        float d = delaysMs ? delaysMs[i] / 1000.f : 0.1f;
        if (d < 0.02f) d = 0.1f;               // many GIFs store 0 delay
        delays.push_back(d);
    }

    stbi_image_free(data);
    if (delaysMs) stbi_image_free(delaysMs);
    if (!ok) std::cerr << "[Ghost] Texture failed: " << path << "\n";
    return ok && !frames.empty();
}

void GifAnimation::setScaredBody(sf::Color body) {
    if (m_base.empty()) return;                // nothing loaded yet
    std::vector<sf::Texture> built;
    built.reserve(m_base.size());
    for (const sf::Image& img : m_base) {
        sf::Texture t;
        if (!t.loadFromImage(scaredOf(img, body))) {
            std::cerr << "[Ghost] Scared rebuild failed - keeping the old set\n";
            return;                            // all or nothing: never half-dressed
        }
        built.push_back(std::move(t));
    }
    frightened = std::move(built);
}

// The COOKIE-MAN power look: the frightened frames stop being ghosts and
// become plain chocolate-chip cookies, one per frame (every other frame one
// pixel lower). All or nothing, like setScaredBody - and setScaredBody is
// also what brings the coloured-ghost look back for any other skin, so the
// two can switch freely inside one session. The kept base frames are never
// touched here.
void GifAnimation::setCookieBody() {
    if (m_base.empty()) return;                // nothing loaded yet
    std::vector<sf::Texture> built;
    built.reserve(m_base.size());
    for (std::size_t i = 0; i < m_base.size(); ++i) {
        sf::Texture t;
        if (!t.loadFromImage(cookieFrame(m_base[i].getSize(), (i % 2) == 1))) {
            std::cerr << "[Ghost] Cookie rebuild failed - keeping the old set\n";
            return;                            // all or nothing: never half-dressed
        }
        built.push_back(std::move(t));
    }
    frightened = std::move(built);
}

// The end-of-phase flash wears the ghost's own colour: the frightened look
// blinks between the skin's scared body (the cookies under COOKIE-MAN) and
// the colour this ghost is known by, so the warning previews exactly the
// body that is coming back. All or
// nothing, like setScaredBody - a failed frame keeps the whole old set.
void GifAnimation::setFlashBody(sf::Color body) {
    if (m_base.empty()) return;                // nothing loaded yet
    std::vector<sf::Texture> built;
    built.reserve(m_base.size());
    for (const sf::Image& img : m_base) {
        sf::Texture t;
        if (!t.loadFromImage(scaredOf(img, body))) {
            std::cerr << "[Ghost] Flash rebuild failed - keeping the old set\n";
            return;                            // all or nothing: never half-dressed
        }
        built.push_back(std::move(t));
    }
    flashing = std::move(built);
}

// The right-facing copy of a left-facing animation (the ghost body is
// symmetric and the eyes mirror correctly; the cookie frames are symmetric
// too, so a mirrored frightened cookie is the same cookie). Every texture
// set flips - and
// the kept base frames flip along with them, so setScaredBody finds base
// images here too. Without them the copy skipped every scared rebuild and
// its frightened frames kept the shipped blue: a frightened ghost walking
// right wore the classic look on any skin.
void GifAnimation::mirrorFrom(const GifAnimation& src) {
    delays = src.delays;
    auto mirror = [](const std::vector<sf::Texture>& in) {
        std::vector<sf::Texture> out;
        out.reserve(in.size());
        for (const sf::Texture& t : in) {
            sf::Image img = t.copyToImage();
            img.flipHorizontally();
            sf::Texture nt;
            if (!nt.loadFromImage(img)) std::cerr << "[Ghost] mirrored frame reload failed\n";
            out.push_back(std::move(nt));
        }
        return out;
    };
    frames     = mirror(src.frames);
    frightened = mirror(src.frightened);
    flashing   = mirror(src.flashing);
    m_base.clear();
    m_base.reserve(src.m_base.size());
    for (const sf::Image& img : src.m_base) {
        sf::Image flipped = img;
        flipped.flipHorizontally();
        m_base.push_back(std::move(flipped));
    }
}
