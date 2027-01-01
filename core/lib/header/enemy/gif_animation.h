#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// One animated GIF, decoded into textures.
// Also builds a blue and a white copy of every frame for the scared look.
// v0.1.6: the scared body colour follows the player's skin - setScaredBody
// rebuilds the frightened frames from the kept base images (the white
// end-of-phase flash stays white for every skin).
struct GifAnimation {
    std::vector<sf::Texture> frames;       // normal colors
    std::vector<sf::Texture> frightened;   // scared ghost (skin's scared colour)
    std::vector<sf::Texture> flashing;     // white ghost (end of scared time)
    std::vector<float>       delays;       // seconds per frame

    bool load(const std::string& path);
    // Rebuilds the frightened frames in `body` (default: the shipped blue).
    // All or nothing: on any texture failure the previous set stays.
    void setScaredBody(sf::Color body);
    // The right-facing copy of a left-facing animation: every texture set is
    // mirrored, and the kept base frames flip along with them - so a later
    // setScaredBody finds base images here too and the copy's frightened
    // frames rebuild in the same skin colour as the original's.
    void mirrorFrom(const GifAnimation& src);
    bool empty() const { return frames.empty(); }

private:
    std::vector<sf::Image> m_base;         // decoded frames, kept for rebuilds
};
