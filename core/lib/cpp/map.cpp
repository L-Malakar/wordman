#include "map.h"

#include <algorithm>
#include <iostream>

bool Map::load(const std::string& dir, const sf::Image* maze,
               const sf::Image* food, const sf::Image* power,
               const sf::Color* wallColor) {
    std::string base = dir;
    if (!base.empty() && base.back() != '/' && base.back() != '\\') base += '/';

    // One maze file on disk: the full maze (walls + dots). The walls-only
    // texture and the white flash texture are derived from it in code.
    sf::Image img;
    if (maze) {
        img = *maze;                                   // shared with MapBox: decoded once
    } else if (!img.loadFromFile(base + "map/map_full_.png")) {
        std::cerr << "[Map] Cannot load: " << base << "map/map_full_.png\n";
        return false;
    }
    if (!m_fullTex.loadFromImage(img)) {
        std::cerr << "[Map] Cannot build the maze texture\n";
        return false;
    }

    // Walls-only variant: only the dot-colored pixels become transparent.
    // The exact peach match matters now that generated mazes paint their own
    // wall colors (a loose test would erase e.g. the amber OTTO walls).
    sf::Image walls = img;
    const sf::Vector2u size = walls.getSize();
    const sf::Color dot(255, 183, 174);            // the peach the overlays use
    for (unsigned y = 0; y < size.y; ++y) {
        for (unsigned x = 0; x < size.x; ++x) {
            sf::Color c = walls.getPixel({x, y});
            if (c.a > 0 && c.r == dot.r && c.g == dot.g && c.b == dot.b)
                walls.setPixel({x, y}, sf::Color(0, 0, 0, 0));
        }
    }
    if (!m_wallsTex.loadFromImage(walls)) {
        std::cerr << "[Map] Cannot build the walls texture\n";
        return false;
    }
    m_walls.emplace(m_wallsTex);
    m_full.emplace(m_fullTex);

    // White version of the same maze: only the wall pixels change color.
    // With a wallColor (the generated mazes) the match is exact; without one
    // the classic image's maze blue is detected by its channel test.
    {
        sf::Image white = img;
        for (unsigned y = 0; y < size.y; ++y) {
            for (unsigned x = 0; x < size.x; ++x) {
                sf::Color c = white.getPixel({x, y});
                bool isWallPx = wallColor
                    ? (c.a > 0 && c.r == wallColor->r && c.g == wallColor->g && c.b == wallColor->b)
                    : (c.a > 0 && c.b > 200 && c.r < 80);   // the maze blue (33,33,255)
                if (isWallPx) white.setPixel({x, y}, sf::Color(222, 222, 255));
            }
        }
        if (!m_whiteTex.loadFromImage(white)) {
            std::cerr << "[Map] Could not build the white maze\n";
            return false;
        }
    }

    if (food) {
        if (!m_foodTex.loadFromImage(*food)) {
            std::cerr << "[Map] Cannot build the food texture\n";
            return false;
        }
    } else if (!m_foodTex.loadFromFile(base + "map/food.png")) {
        std::cerr << "[Map] Cannot load: " << base << "map/food.png\n";
        return false;
    }
    if (power) {
        if (!m_powerTex.loadFromImage(*power)) {
            std::cerr << "[Map] Cannot build the power texture\n";
            return false;
        }
    } else if (!m_powerTex.loadFromFile(base + "map/power_up.png")) {
        std::cerr << "[Map] Cannot load: " << base << "map/power_up.png\n";
        return false;
    }
    m_food.emplace(m_foodTex);
    m_power.emplace(m_powerTex);
    return true;
}

void Map::fitToWindow(sf::Vector2u windowSize) {
    if (!m_walls || !m_full || !m_food || !m_power) return;

    sf::Vector2u tex = m_wallsTex.getSize();
    m_scale = std::min(static_cast<float>(windowSize.x) / tex.x,
                       static_cast<float>(windowSize.y) / tex.y);

    float w = tex.x * m_scale;
    float h = tex.y * m_scale;
    m_pos = {(windowSize.x - w) / 2.f, (windowSize.y - h) / 2.f};

    for (auto* s : {&*m_walls, &*m_full, &*m_food, &*m_power}) {
        s->setScale({m_scale, m_scale});
        s->setPosition(m_pos);
    }
}

void Map::draw(sf::RenderTarget& target, bool withDots) {
    if (withDots) {
        if (m_full) target.draw(*m_full);
    } else {
        if (m_walls) target.draw(*m_walls);
    }

    // Food and power-ups are drawn on top of the map
    // food is drawn by EatSystem now
    // power-ups are drawn (and blink) in EatSystem now
}

void Map::startFlash(float duration, float interval) {
    m_flashing      = true;
    m_flashWhite    = true;            // the first change is to white
    m_flashElapsed  = 0.f;
    m_flashTimer    = 0.f;
    m_flashDuration = duration;
    m_flashInterval = interval;
    if (m_full) m_full->setTexture(m_whiteTex);
}

void Map::stopFlash() {
    m_flashing   = false;
    m_flashWhite = false;
    if (m_full) m_full->setTexture(m_fullTex);
}

void Map::update(float dt) {
    if (m_flashing) {
        m_flashElapsed += dt;
        m_flashTimer   += dt;
        while (m_flashTimer >= m_flashInterval) {
            m_flashTimer -= m_flashInterval;
            m_flashWhite = !m_flashWhite;
        }
        if (m_flashElapsed >= m_flashDuration) {
            m_flashing   = false;
            m_flashWhite = false;
        }
        if (m_full) m_full->setTexture(m_flashWhite ? m_whiteTex : m_fullTex);
    }
    const float blinkTime = 0.23f;   // seconds per on/off phase (arcade-like)
    m_blinkTimer += dt;
    while (m_blinkTimer >= blinkTime) {
        m_blinkTimer -= blinkTime;
        m_powerVisible = !m_powerVisible;
    }
}

void Map::fitWithMargins(sf::Vector2u windowSize, float topMargin, float bottomMargin) {
    if (!m_walls || !m_full || !m_food || !m_power) return;

    sf::Vector2u tex = m_wallsTex.getSize();
    float totalH = tex.y + topMargin + bottomMargin;           // maze + HUD rows
    m_scale = std::min(static_cast<float>(windowSize.x) / tex.x,
                       static_cast<float>(windowSize.y) / totalH);

    float w = tex.x * m_scale;
    float h = totalH * m_scale;
    m_pos = {(windowSize.x - w) / 2.f, (windowSize.y - h) / 2.f + topMargin * m_scale};

    for (auto* s : {&*m_walls, &*m_full, &*m_food, &*m_power}) {
        s->setScale({m_scale, m_scale});
        s->setPosition(m_pos);
    }
}