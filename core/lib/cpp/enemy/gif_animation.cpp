#include "enemy/gif_animation.h"

#include <fstream>
#include <iostream>
#include <iterator>

#include "stb_image.h"   // declarations only: the implementation is compiled in player.cpp

namespace {
// The shipped scared blue (what the classic arcade ghosts turn when Pac-Man
// bites a power pellet) - the default body of the frightened frames.
constexpr sf::Color kClassicScared(33, 33, 255);

// The scared recolor, shared by load() and setScaredBody(): every visible
// pixel becomes the scared body colour, the near-white eye pixels stay pale
// (coral on the coloured body, red on the white variant).
sf::Image scaredOf(const sf::Image& src, sf::Color body, bool toWhite) {
    sf::Image out = src;
    const sf::Vector2u size = src.getSize();
    for (unsigned y = 0; y < size.y; ++y)
        for (unsigned x = 0; x < size.x; ++x) {
            sf::Color c = src.getPixel({x, y});
            if (c.a == 0) continue;
            const bool eye = c.r > 200 && c.g > 200 && c.b > 200;
            out.setPixel({x, y}, eye ? (toWhite ? sf::Color(255, 0, 0)
                                                : sf::Color(255, 184, 174))
                                     : (toWhite ? sf::Color(255, 255, 255) : body));
        }
    return out;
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
        // until told otherwise), pale eyes stay light. The base image is
        // kept so setScaredBody / setFlashBody can re-derive both copies
        // (per skin, and per ghost's own colour for the flash).
        m_base.push_back(img);

        ok = addTexture(img, frames)
          && addTexture(scaredOf(img, kClassicScared, false), frightened)
          && addTexture(scaredOf(img, kClassicScared, true),  flashing);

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
        if (!t.loadFromImage(scaredOf(img, body, false))) {
            std::cerr << "[Ghost] Scared rebuild failed - keeping the old set\n";
            return;                            // all or nothing: never half-dressed
        }
        built.push_back(std::move(t));
    }
    frightened = std::move(built);
}

// The end-of-phase flash wears the ghost's own colour: the frightened body
// blinks between the skin's scared colour and the colour this ghost is known
// by, so the warning previews exactly the body that is coming back. All or
// nothing, like setScaredBody - a failed frame keeps the whole old set.
void GifAnimation::setFlashBody(sf::Color body) {
    if (m_base.empty()) return;                // nothing loaded yet
    std::vector<sf::Texture> built;
    built.reserve(m_base.size());
    for (const sf::Image& img : m_base) {
        sf::Texture t;
        if (!t.loadFromImage(scaredOf(img, body, false))) {
            std::cerr << "[Ghost] Flash rebuild failed - keeping the old set\n";
            return;                            // all or nothing: never half-dressed
        }
        built.push_back(std::move(t));
    }
    flashing = std::move(built);
}

// The right-facing copy of a left-facing animation (the ghost body is
// symmetric and the eyes mirror correctly). Every texture set flips - and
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
