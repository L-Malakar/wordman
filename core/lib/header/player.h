#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>
#include "map_box.h"
#include "key_binds.h"
#include "skins.h"

enum class Direction { None, Up, Down, Left, Right };

class Player {
public:
    Player() = default;

    bool load(const std::string& dir);   // loads the movement GIF from this folder
    void handleInput();                  // the bound steering keys (arrows / WASD by default)
    void setBinds(const KeyBinds* binds) { m_binds = binds; }   // rebindable steering keys

    void setDirection(Direction d);
    Direction getDirection() const { return m_dir; }
    void setMoving(bool moving) { m_moving = moving; }  // false = freeze animation

    // The selected skin: recolors the body (Cookie-Man) and adds the drawn-on
    // decorations (the bow, the eyes) on top of the shared movement GIF
    void setSkin(Skins::Skin s);
    Skins::Skin skin() const { return m_skin; }

    void setPosition(sf::Vector2f p) { m_pos = p; }
    void setScale(float s)           { m_scale = s; }
    void setSpeed(float pxPerSec)    { m_speed = pxPerSec; }
    void setMapBox(const MapBox* box) { m_box = box; }

    // Death animation (plays once, like the arcade)
    void startDeath();
    void revive();                                   // back to normal after the animation
    bool isDying() const       { return m_dying; }
    bool deathFinished() const { return m_dying && m_deathDone; }

    // Pac-Man picture for the life icons (a mid-chomp frame; the closed mouth
    // looks the same from every side, so the one shared GIF serves here too)
    const sf::Texture* lifeTexture() const {
        return m_move.frames.empty() ? nullptr : &m_move.frames[m_move.frames.size() / 2];
    }
    sf::Vector2f getPosition() const { return m_pos; }

    // Half the sprite width in window pixels (used to time the tunnel teleport)
    float getHalfWidth() const {
        return m_move.frames.empty() ? 0.f : m_move.frames[0].getSize().x * m_scale / 2.f;
    }

    // The plain movement GIF, for the menu's animated skin preview
    size_t moveFrameCount() const { return m_move.frames.size(); }
    const sf::Texture& moveFrame(size_t i) const { return m_move.frames[i]; }
    float moveFrameDelay(size_t i) const { return m_move.delays[i]; }

    void update(float dt);
    void draw(sf::RenderTarget& target);

private:
    struct Animation {
        std::vector<sf::Texture> frames;
        std::vector<float>       delays;   // seconds per frame
    };

    bool loadGif(const std::string& path, Animation& out);
    Animation& current();

    Animation m_move;                  // one GIF; the sprite is rotated to face the direction
    Animation m_skinMove;              // the recolored frames (cookie blue / bad-man silver),
                                       // built on demand for the skin in m_skinMoveFor
    Animation m_skinDeath;             // the death GIF recolored the same way (optional file)
    Skins::Skin m_skin       = Skins::Skin::Classic;
    Skins::Skin m_skinMoveFor = Skins::Skin::None;   // which skin m_skinMove was recolored for
    Direction m_dir     = Direction::Right;
    Direction m_lastDir = Direction::None;
    Direction m_wanted  = Direction::None;    // direction of the key held right now
    std::vector<Direction> m_held;

    Animation m_death;
    bool m_dying = false;
    bool m_deathDone = false;
    void updateDeath(float dt);            // held keys, newest last
    bool m_keyDown[4]   = {false, false, false, false};   // Up, Down, Left, Right last frame
    sf::Vector2f m_snap{0.f, 0.f};                         // remaining glide into a corridor
    const MapBox* m_box = nullptr;
    const KeyBinds* m_binds = nullptr;    // the user's key bindings (null = built-in keys)
    bool      m_moving  = false;
    float     m_speed   = 240.f;
    float     m_scale   = 1.f;
    float     m_timer   = 0.f;
    size_t    m_frame   = 0;
    sf::Vector2f m_pos{400.f, 300.f};
    std::optional<sf::Sprite> m_sprite;   // SFML 3 sprites need a texture at creation
};