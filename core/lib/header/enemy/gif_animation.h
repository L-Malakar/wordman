#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// One animated GIF, decoded into textures.
// Also builds a scared copy and an end-of-phase flash copy of every frame.
// v0.1.6: the scared look follows the player's skin - setScaredBody rebuilds
// the frightened frames from the kept base images in the skin's colour
// (COOKIE-MAN's scared look is setCookieBody instead: plain cookies, not a
// colour), and setFlashBody dresses the flash copy in the ghost's own colour
// (the blink previews the body that is coming back).
struct GifAnimation {
    std::vector<sf::Texture> frames;       // normal colors
    std::vector<sf::Texture> frightened;   // scared ghost (skin's scared colour, or cookies)
    std::vector<sf::Texture> flashing;     // end-of-phase flash (the ghost's own colour)
    std::vector<float>       delays;       // seconds per frame

    bool load(const std::string& path);
    // Rebuilds the frightened frames in `body` (default: the shipped blue).
    // The near-white eye pixels go coral - or plain red when `body` itself
    // is light (BAD-MAN's bright white), where coral would wash out.
    // All or nothing: on any texture failure the previous set stays.
    void setScaredBody(sf::Color body);
    // Rebuilds the frightened frames as plain chocolate-chip cookies - the
    // COOKIE-MAN power look (the chased enemies are cookies, like the skin's
    // tease art). All or nothing, like setScaredBody; the kept base frames
    // are untouched, so the coloured-ghost look can come back anytime.
    void setCookieBody();
    // Rebuilds the flash frames in `body` - the ghost's own colour, set once
    // at load, so the end-of-phase blink previews the body coming back.
    // All or nothing, like setScaredBody.
    void setFlashBody(sf::Color body);
    // The right-facing copy of a left-facing animation: every texture set is
    // mirrored, and the kept base frames flip along with them - so a later
    // setScaredBody finds base images here too and the copy's frightened
    // frames rebuild in the same skin colour as the original's.
    void mirrorFrom(const GifAnimation& src);
    bool empty() const { return frames.empty(); }

private:
    std::vector<sf::Image> m_base;         // decoded frames, kept for rebuilds
};
