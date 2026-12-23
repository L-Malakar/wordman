#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>

class Map {
public:
    Map() = default;
    Map(const Map&) = delete;             // sprites point at our textures
    Map& operator=(const Map&) = delete;

    // Loads the maze from "map/map_full_.png" in `dir` — the only maze file on
    // disk. The walls-only texture and the white flash texture are derived from
    // it in code. Pass `maze` (the image MapBox already parsed) to reuse the
    // same decoded image instead of reading the file twice.
    bool load(const std::string& dir, const sf::Image* maze = nullptr);

    // Repaints the three maze textures for a skin: `wall` replaces the shipped
    // maze blue, `flash` is the pale color the wall flash switches to. The pink
    // pellets (dots and the door) keep their color. Call again whenever the
    // equipped skin changes - the source image is kept for the rebuild.
    bool setWallColor(sf::Color wall, sf::Color flash);

    // Scales the map to fill the window height and centers it horizontally
    void fitToWindow(sf::Vector2u windowSize);

    // withDots = true draws the full maze, false draws the derived walls-only texture
    void draw(sf::RenderTarget& target, bool withDots = true);
    void update(float dt);

    // Fit the maze into the window and leave room above and below for the HUD
    // (margins are in map pixels)
    void fitWithMargins(sf::Vector2u windowSize, float topMargin, float bottomMargin);

    // Flash the maze between the blue and the white image
    void startFlash(float duration, float interval);   // interval = seconds per color
    void stopFlash();                                   // back to blue right away   // call every frame: blinks the power-ups

    sf::Vector2f getPosition() const { return m_pos; }
    float        getScale()    const { return m_scale; }
    sf::Vector2u getTextureSize() const { return m_wallsTex.getSize(); }

private:
    sf::Image   m_mazeImg;               // the decoded source, kept for setWallColor
    sf::Texture m_wallsTex;
    sf::Texture m_fullTex;
    std::optional<sf::Sprite> m_walls;   // SFML 3 sprites need a texture at creation
    std::optional<sf::Sprite> m_full;

    sf::Texture m_foodTex;
    sf::Texture m_powerTex;
    std::optional<sf::Sprite> m_food;
    std::optional<sf::Sprite> m_power;

    sf::Texture m_whiteTex;            // white maze, derived in code from the full texture
    bool  m_flashing      = false;
    bool  m_flashWhite    = false;
    float m_flashElapsed  = 0.f;
    float m_flashTimer    = 0.f;
    float m_flashDuration = 0.f;
    float m_flashInterval = 0.25f;

    float m_blinkTimer    = 0.f;
    bool  m_powerVisible  = true;
    sf::Vector2f m_pos{0.f, 0.f};
    float m_scale = 1.f;
};