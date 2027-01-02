#include "ui_panel.h"

#include "motion.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
sf::Font g_font;
bool     g_loaded = false;
float    g_top = 0.f, g_h = 8.f;

const sf::Color kLavender(222, 222, 255);
const sf::Color kYellow(255, 255, 0);
const sf::Color kBlue(33, 33, 255);
const sf::Color kRed(255, 0, 0);
}

bool Panel::loadFont(const std::string& path) {
    if (g_loaded) return true;
    if (!g_font.openFromFile(path)) {
        std::cerr << "[Panel] Cannot load font: " << path << "\n";
        return false;
    }
    g_font.setSmooth(false);
    sf::Text ref(g_font, "H", 8);
    sf::FloatRect b = ref.getLocalBounds();
    g_top = b.position.y;
    g_h   = b.size.y;
    g_loaded = true;
    return true;
}

void Panel::clear() {
    m_texts.clear();
    m_buttons.clear();
    m_slider = SliderItem{};
    m_dim = 0;
}

void Panel::addText(const std::string& text, sf::Vector2f mapPos, sf::Color color, float size, Align align) {
    m_texts.push_back({text, mapPos, color, size, align});
}

void Panel::addButton(int id, const std::string& label, sf::Vector2f center, sf::Vector2f size,
                      float textSize, Icon icon, bool enabled) {
    ButtonItem b;
    b.id = id;
    b.textSize = textSize;
    b.label = label;
    b.icon = icon;
    b.enabled = enabled;
    b.rect = sf::FloatRect({center.x - size.x / 2.f, center.y - size.y / 2.f}, size);
    m_buttons.push_back(b);
}

void Panel::setSlider(sf::Vector2f center, float width, float value01) {
    m_slider.active = true;
    m_slider.center = center;
    m_slider.width = width;
    m_slider.value = std::clamp(value01, 0.f, 1.f);
    m_slider.dragging = false;
}

void Panel::setSliderLocked(bool locked) {
    m_slider.locked = locked;          // muted volume: the bar freezes until un-mute
}

void Panel::setSliderFromMouse(sf::Vector2f mapPos) {
    float left = m_slider.center.x - m_slider.width / 2.f;
    m_slider.value = std::clamp((mapPos.x - left) / m_slider.width, 0.f, 1.f);
}

// ---------------------------------------------------------------- motion

const Panel::ButtonItem* Panel::findButton(int id) const {
    for (const ButtonItem& b : m_buttons)
        if (b.id == id) return &b;
    return nullptr;
}

void Panel::setFocusId(int id) {
    if (id != 0) {
        const ButtonItem* b = findButton(id);
        if (b && !b->enabled) return;          // never focus a dull button
    }
    if (id == m_focusId) return;
    const ButtonItem* from = findButton(m_focusId);
    const ButtonItem* to = findButton(id);
    if (from && to) {                        // two real buttons: the highlight glides across
        m_glideFrom = from->rect;
        m_glideTo = to->rect;
        m_glideT = 0.f;
        m_gliding = true;
    } else {
        m_gliding = false;                   // highlight appearing or vanishing: no glide
    }
    m_focusId = id;
}

void Panel::resetFocus() {
    setFocusId(0);
    m_focusFromMouse = false;
}

void Panel::show() {
    m_appear = 0.f;                          // the slide-in starts from the bottom
}

void Panel::update(float dt) {
    m_appear = Motion::approach(m_appear, 1.f, 9.f, dt);
    if (m_gliding) {
        m_glideT += dt / 0.12f;              // the highlight crosses in about 120 ms
        if (m_glideT >= 1.f) { m_glideT = 1.f; m_gliding = false; }
    }
    for (ButtonItem& b : m_buttons) {
        const float target = (b.hover || b.id == m_focusId) ? 1.f : 0.f;
        b.anim = Motion::approach(b.anim, target, 14.f, dt);
    }
}

sf::Color Panel::tint(sf::Color c) const {
    return sf::Color(c.r, c.g, c.b,
                     static_cast<std::uint8_t>(static_cast<float>(c.a) * m_alphaEff));
}

sf::Vector2f Panel::originNow() const {
    // the panel rises 10 map pixels into place while fading in; hit tests
    // keep using the settled m_origin so clicks never miss during the slide.
    // Computed on the fly, NOT cached at draw time: panels that are not on
    // screen never draw, and anything drawn through them must not use a
    // stale origin (the volume toast draws through the HUD panel on menu
    // screens — with a cached origin it sat at the window corner until the
    // first game had been drawn)
    return m_origin + sf::Vector2f(0.f, (1.f - Motion::easeOutCubic(m_appear)) * 10.f * m_scale);
}

// ---------------------------------------------------------------- mouse

void Panel::mouseMoved(sf::Vector2f world) {
    sf::Vector2f m = toMap(world);
    int hoveredId = 0;
    for (ButtonItem& b : m_buttons) {
        b.hover = b.enabled && b.rect.contains(m);   // dull buttons never light up
        if (b.hover) hoveredId = b.id;
    }
    if (hoveredId > 0)         { setFocusId(hoveredId); m_focusFromMouse = true; }
    else if (m_focusFromMouse) { m_focusId = 0;         m_focusFromMouse = false; }
    if (m_slider.dragging) setSliderFromMouse(m);
}

int Panel::mousePressed(sf::Vector2f world) {
    sf::Vector2f m = toMap(world);

    if (m_slider.active && !m_slider.locked) {   // a locked bar (muted) never starts a drag
        sf::FloatRect hit({m_slider.center.x - m_slider.width / 2.f - 4.f, m_slider.center.y - 8.f},
                          {m_slider.width + 8.f, 16.f});
        if (hit.contains(m)) {
            m_slider.dragging = true;
            setSliderFromMouse(m);
            return 0;
        }
    }
    for (const ButtonItem& b : m_buttons)
        if (b.enabled && b.rect.contains(m)) return b.id;   // dull buttons do not click
    return 0;
}

void Panel::mouseReleased() { m_slider.dragging = false; }

// ---------------------------------------------------------------- drawing

void Panel::drawText(sf::RenderTarget& t, const std::string& s, sf::Vector2f pos,
                     sf::Color color, float size, Align align) {
    if (!g_loaded) return;
    // v0.1.5 optimizer pass: every drawn frame used to build a fresh sf::Text
    // per string - a small heap allocation each time, dozens of them per
    // frame across all screens, for the whole life of the game. One scratch
    // object reused in place does the same job: drawing is single-threaded
    // and the font never changes, so sharing it is safe. The static only
    // initializes on the first call, which happens after the font loaded.
    static sf::Text text(g_font, "", 8);
    text.setString(s);
    text.setFillColor(tint(color));
    float w = 8.f * static_cast<float>(s.size());
    float ox = (align == Align::Center) ? w / 2.f : (align == Align::Right ? w : 0.f);
    text.setOrigin({ox, g_top + g_h / 2.f});
    float k = m_scale * size / 8.f;
    text.setScale({k, k});
    text.setPosition(originNow() + pos * m_scale);
    t.draw(text);
}

void Panel::drawRect(sf::RenderTarget& t, sf::FloatRect rect, sf::Color fill,
                     sf::Color outline, float thickness) {
    sf::RectangleShape r({rect.size.x * m_scale, rect.size.y * m_scale});
    r.setPosition(originNow() + rect.position * m_scale);
    r.setFillColor(tint(fill));
    r.setOutlineColor(tint(outline));
    r.setOutlineThickness(-thickness * m_scale);          // drawn inside the rectangle
    t.draw(r);
}

void Panel::setMcBox(sf::FloatRect box) { m_mcBox = box; }

// The Minecraft tooltip look: a near-black slab with a dark purple rim and
// a brighter purple edge drawn just inside it.
void Panel::drawMcFrame(sf::RenderTarget& t, sf::FloatRect box) {
    drawRect(t, box, sf::Color(14, 2, 20, 244), sf::Color(52, 16, 92), 1.f);
    const sf::FloatRect rim({box.position.x + 1.f, box.position.y + 1.f},
                            {box.size.x - 2.f, box.size.y - 2.f});
    drawRect(t, rim, sf::Color::Transparent, sf::Color(150, 56, 238), 1.f);
}

void Panel::draw(sf::RenderTarget& target) {
    draw(target, 1.f);
}

void Panel::draw(sf::RenderTarget& target, float alphaMult) {
    // Refresh the appear alpha once per draw: everything below picks up the
    // same eased alpha. The slid draw origin comes straight from originNow().
    // alphaMult lets the caller fade the whole page smoothly (the skin info
    // box) without touching the slide-in itself.
    m_alphaEff = Motion::easeOutCubic(m_appear) * alphaMult;

    if (m_dim > 0)                                         // darken the whole game area
        // s_dimW is the real maze width (set from MapBox at startup); the hard
        // coded arcade width 224 stopped one column short of the maze's right
        // wall, so that blue line stayed bright under every dimmed menu
        drawRect(target, sf::FloatRect({0.f, -24.f}, {s_dimW, 288.f}),
                 sf::Color(0, 0, 0, static_cast<std::uint8_t>(m_dim)), sf::Color::Transparent, 0.f);

    if (m_mcBox.size.x > 0.f)                              // the Minecraft-style text box
        drawMcFrame(target, m_mcBox);

    for (const TextItem& t : m_texts)
        drawText(target, t.text, t.pos, t.color, t.size, t.align);

    // The highlighted button's frame glides from the previously highlighted
    // one to the current one; every button swells a little under hover/focus.
    sf::FloatRect glideRect;
    bool haveGlide = false;
    if (const ButtonItem* fb = findButton(m_focusId)) {
        glideRect = fb->rect;
        if (m_gliding) {
            const float k = Motion::easeInOutCubic(m_glideT);
            glideRect.position = m_glideFrom.position + (m_glideTo.position - m_glideFrom.position) * k;
            glideRect.size     = m_glideFrom.size     + (m_glideTo.size     - m_glideFrom.size)     * k;
        }
        haveGlide = true;
    }

    auto grownRect = [](const sf::FloatRect& r, float k) {
        const sf::Vector2f c = r.position + r.size / 2.f;
        const sf::Vector2f s = r.size * (1.f + k);
        return sf::FloatRect(c - s / 2.f, s);
    };

    for (const ButtonItem& b : m_buttons) {
        const bool focused = b.enabled && (b.id == m_focusId);
        const float grow = 0.06f * Motion::easeOutCubic(b.anim);   // hovered/focused: up to +6%
        const sf::FloatRect r = grownRect((focused && haveGlide) ? glideRect : b.rect, grow);
        // A dull button keeps its place in the layout but greys out: dark
        // frame, grey ink, no hover swell, no click (see mousePressed/focus).
        const sf::Color line = b.enabled ? (focused ? kYellow : kLavender)
                                         : sf::Color(88, 88, 112);
        const sf::Color ink  = b.enabled ? (focused ? kYellow : sf::Color::White)
                                         : sf::Color(104, 104, 128);
        drawRect(target, r, focused ? kBlue : sf::Color::Black, line, 1.f);
        if (b.icon != Icon::None) {                       // small pixel glyph on the button
            const bool iconOnly = b.label.empty();        // icon-only buttons keep it centered
            // ...unless the button is a whole row: the settings' sound button
            // is a wide, wordless button whose speaker glyph sits at its LEFT
            // edge while the volume bar and the percentage share the rest of
            // the row (the small icon buttons elsewhere stay centered)
            const bool wideIconOnly = iconOnly && b.rect.size.x >= 40.f;
            const sf::Vector2f c = (iconOnly && !wideIconOnly)
                ? r.position + r.size / 2.f
                : sf::Vector2f(r.position.x + 6.5f, r.position.y + r.size.y / 2.f);
            drawGlyph(target, b.icon, c, ink);
        }
        sf::Vector2f textPos = r.position + r.size / 2.f;
        if (b.icon != Icon::None && !b.label.empty())
            textPos.x += 3.f;                             // make room for the glyph
        drawText(target, b.label, textPos, ink, b.textSize * (1.f + grow), Align::Center);
    }

    if (m_slider.active) {
        float left = m_slider.center.x - m_slider.width / 2.f;
        float cy = m_slider.center.y;
        drawRect(target, sf::FloatRect({left, cy - 2.f}, {m_slider.width, 4.f}),
                 sf::Color(40, 40, 90), kLavender, 1.f);
        drawRect(target, sf::FloatRect({left, cy - 2.f}, {m_slider.width * m_slider.value, 4.f}),
                 kYellow, sf::Color::Transparent, 0.f);
        drawRect(target, sf::FloatRect({left + m_slider.width * m_slider.value - 2.f, cy - 5.f}, {4.f, 10.f}),
                 sf::Color::White, sf::Color::Transparent, 0.f);
        drawText(target, std::to_string(static_cast<int>(m_slider.value * 100.f + 0.5f)) + "%",
                 {m_slider.center.x + m_slider.width / 2.f + 18.f, cy}, sf::Color::White, 8.f, Align::Center);
    }
}

// Small box in the middle of the maze that shows the volume for a moment.
// Fades in quickly at the start of its life and out over the last third.
void Panel::drawVolumeToast(sf::RenderTarget& target, float volume01, bool muted,
                            float secondsLeft, float secondsTotal, float sinceAppear) {
    // The fade-in runs once per APPEARANCE (the caller counts the age of the
    // toast itself): a volume change while the toast is already on screen
    // only refreshes its numbers, it never replays the appear/disappear
    // animation — spinning the mouse wheel used to make it flicker.
    const float in = sinceAppear / 0.10f;                       // first 100 ms: fade in
    const float out = secondsLeft / (0.35f * secondsTotal);     // last 35%: fade out
    const float fade = std::clamp(std::min(in, out), 0.f, 1.f);
    const float saved = m_alphaEff;
    m_alphaEff = std::min(m_alphaEff, fade);                    // tint() picks it up everywhere
    drawRect(target, sf::FloatRect({64.f, 112.f}, {96.f, 28.f}),
             sf::Color::Black, kLavender, 1.f);
    drawText(target, muted ? "MUTED" : "VOLUME", {112.f, 121.f},
             muted ? kRed : sf::Color::White, 8.f, Align::Center);

    int filled = static_cast<int>(volume01 * 10.f + 0.5f);
    for (int i = 0; i < 10; ++i) {
        bool on = (i < filled) && !muted;
        drawRect(target, sf::FloatRect({73.f + 8.f * static_cast<float>(i), 130.f}, {6.f, 4.f}),
                 on ? kYellow : sf::Color(60, 60, 100), sf::Color::Transparent, 0.f);
    }
    m_alphaEff = saved;
}

bool Panel::volumeToastHit(sf::Vector2f world) const {
    // The same box drawVolumeToast paints, in this panel's local space; toMap
    // is the exact mapping mousePressed uses for button rects, so a click on
    // the toast is as precise as a click on a button.
    return sf::FloatRect({64.f, 112.f}, {96.f, 28.f}).contains(toMap(world));
}

void Panel::keyNavigate(int delta) {
    if (m_buttons.empty()) return;
    const int n = static_cast<int>(m_buttons.size());

    int cur = -1;
    for (int i = 0; i < n; ++i)
        if (m_buttons[static_cast<size_t>(i)].id == m_focusId) cur = i;

    int next = (cur < 0) ? ((delta > 0) ? 0 : n - 1) : cur;
    for (int seen = 0; seen < n; ++seen) {           // step over dull buttons
        next = (next + delta + n) % n;
        if (m_buttons[static_cast<size_t>(next)].enabled) break;
    }
    setFocusId(m_buttons[static_cast<size_t>(next)].id);
    m_focusFromMouse = false;
}

// Arrows move the highlight SPATIALLY: a candidate must lie inside a 45°
// cone around the pressed direction (|sideways| <= |forward|), and the
// nearest one wins. The cone keeps Up/Down inside a column and Left/Right
// inside a row, while the 45° tolerance keeps every button reachable — a
// hop inside the cone always shortens the distance to any target, so no
// button can be orphaned by the layout (the first rule orphaned RESET
// DEFAULTS on the KEY BINDS screen; scripts/nav_check.cpp proves both
// properties). When nothing is focused yet, the highlight enters from the
// edge you pressed toward (Down lands on the topmost button).
bool Panel::keyDir(int dx, int dy) {
    if (m_buttons.empty() || (dx == 0 && dy == 0)) return false;

    if (!findButton(m_focusId)) {                      // nothing focused: enter from the edge
        const ButtonItem* best = nullptr;
        float bx = 0.f, by = 0.f;
        for (const ButtonItem& b : m_buttons) {
            if (!b.enabled) continue;                  // dull buttons stay out of the path
            const float x = b.rect.position.x + b.rect.size.x / 2.f;
            const float y = b.rect.position.y + b.rect.size.y / 2.f;
            const bool better = !best || (dy > 0 && y < by) || (dy < 0 && y > by) ||
                                (dy == 0 && dx > 0 && x < bx) ||
                                (dy == 0 && dx < 0 && x > bx);
            if (better) { best = &b; bx = x; by = y; }
        }
        if (!best) return false;                       // every button on screen is dull
        setFocusId(best->id);
        m_focusFromMouse = false;
        return true;
    }

    const ButtonItem* cur = findButton(m_focusId);
    const sf::Vector2f c = cur->rect.position + cur->rect.size / 2.f;
    const ButtonItem* best = nullptr;
    float bestDist = 0.f;
    for (const ButtonItem& b : m_buttons) {
        if (b.id == m_focusId) continue;
        if (!b.enabled) continue;                      // dull buttons are not on the path
        const sf::Vector2f d = (b.rect.position + b.rect.size / 2.f) - c;
        const float along = d.x * dx + d.y * dy;       // distance along the direction
        if (along <= 1.f) continue;                    // must actually lie that way
        const float perp = std::fabs(d.x * dy) + std::fabs(d.y * dx);
        if (perp > along) continue;                    // outside the 45-degree cone
        const float dist = d.x * d.x + d.y * d.y;      // inside the cone: the nearest wins
        if (!best || dist < bestDist) { best = &b; bestDist = dist; }
    }
    if (!best) return false;                           // at the edge: keep the highlight
    setFocusId(best->id);
    m_focusFromMouse = false;
    return true;
}

int Panel::focusedId() const {
    for (const ButtonItem& b : m_buttons)
        if (b.id == m_focusId) return b.enabled ? m_focusId : 0;   // dull: nothing to confirm
    return 0;
}

void Panel::addIconButton(int id, Icon icon, sf::Vector2f center, sf::Vector2f size) {
    addButton(id, "", center, size);                  // no label, the icon is the picture
    m_buttons.back().icon = icon;
}

// The menu-button icons are 9x9 pixel-art glyphs ('X' = one map pixel),
// drawn as one batch of triangles in the same chunky style as the rest of the UI
void Panel::drawBitmap9(sf::RenderTarget& t, const char* const* rows,
                        sf::Vector2f center, sf::Color color) {
    // Corner positions are computed once, so neighbouring squares share exact edges (no gaps)
    const sf::Vector2f org = originNow();
    float xs[10], ys[10];
    for (int i = 0; i < 10; ++i) {
        xs[i] = org.x + (center.x - 4.5f + static_cast<float>(i)) * m_scale;
        ys[i] = org.y + (center.y - 4.5f + static_cast<float>(i)) * m_scale;
    }

    std::vector<sf::Vertex> v;
    auto add = [&](float x, float y) {
        sf::Vertex p;
        p.position = {x, y};
        p.color = tint(color);
        v.push_back(p);
    };

    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            if (rows[r][c] != 'X') continue;
            add(xs[c], ys[r]);     add(xs[c + 1], ys[r]);     add(xs[c], ys[r + 1]);
            add(xs[c + 1], ys[r]); add(xs[c + 1], ys[r + 1]); add(xs[c], ys[r + 1]);
        }
    }
    t.draw(v.data(), v.size(), sf::PrimitiveType::Triangles);
}

// The menu-button glyphs are 9x9 pixel-art ('X' = one map pixel), matching the
// chunky style of the rest of the UI; returns nullptr for Icon::None
static const char* const* glyphBitmap(Panel::Icon icon) {
    static const char* kGear[9] = {
        "...XXX...",
        ".X.XXX.X.",
        "..XXXXX..",
        "XXX...XXX",
        "XXX...XXX",
        "XXX...XXX",
        "..XXXXX..",
        ".X.XXX.X.",
        "...XXX..."
    };
    static const char* kInfo[9] = {                  // a little "i"
        "...XXX...",
        "...XXX...",
        ".........",
        "..XXXXX..",
        "...XXX...",
        "...XXX...",
        "...XXX...",
        "..XXXXX..",
        "........."
    };
    static const char* kKey[9] = {                   // little keyboard for KEY BINDS
        ".........",
        ".XXXXXXX.",
        "X.X.X.X.X",
        "X..XXX..X",
        "X.......X",
        ".XXXXXXX.",
        ".........",
        ".........",
        "........."
    };
    static const char* kPlay[9] = {                  // right-pointing triangle
        "X........",
        "XX.......",
        "XXX......",
        "XXXX.....",
        "XXXXX....",
        "XXXX.....",
        "XXX......",
        "XX.......",
        "X........"
    };
    static const char* kPower[9] = {                 // the exit symbol
        "...XXX...",
        "...XXX...",
        ".........",
        ".XX...XX.",
        "X.......X",
        "X.......X",
        "X.......X",
        ".XX...XX.",
        "..XXXXX.."
    };
    static const char* kRestart[9] = {               // circular arrow
        "..XXXX...",
        ".X....X..",
        "X.....XXX",
        "X....XXXX",
        "X........",
        "X........",
        ".X....X..",
        "..XXXX...",
        "........."
    };
    static const char* kHome[9] = {                  // little house = menu
        "....X....",
        "...XXX...",
        "..XXXXX..",
        ".XXXXXXX.",
        "..XXXXX..",
        "..XX.XX..",
        "..XX.XX..",
        "..XX.XX..",
        "........."
    };
    static const char* kBack[9] = {                  // left arrow
        ".........",
        "....X....",
        "...XX....",
        ".XXXXXXX.",
        "...XX....",
        "....X....",
        ".........",
        ".........",
        "........."
    };
    static const char* kExpand[9] = {                // fullscreen corners
        "XX.....XX",
        "X.......X",
        ".........",
        ".........",
        ".........",
        ".........",
        ".........",
        "X.......X",
        "XX.....XX"
    };
    static const char* kCompress[9] = {              // v0.1.6: the same four corner
                                                     // weights as kExpand, but the
                                                     // spokes run inward - the
                                                     // FULLSCREEN row wears this
                                                     // while fullscreen is ON
                                                     // (click = leave fullscreen)
        "X.......X",
        "XX.....XX",
        "..X...X..",
        "...X.X...",
        "....X....",
        "...X.X...",
        "..X...X..",
        "XX.....XX",
        "X.......X"
    };
    static const char* kScreen[9] = {                // a monitor = RESOLUTION (v0.1.6:
                                                     // fullscreen keeps the corners icon)
        ".XXXXXXX.",
        ".X.....X.",
        ".X.XXX.X.",
        ".X.XXX.X.",
        ".X.XXX.X.",
        ".X.....X.",
        ".XXXXXXX.",
        "...X.X...",
        "..XXXXX.."
    };
    static const char* kTrash[9] = {                 // wipe / uninstall
        "...XXX...",
        ".XXXXXXX.",
        ".........",
        ".X.....X.",
        ".X.....X.",
        ".X.....X.",
        "..X...X..",
        "..XXXXX..",
        "........."
    };
    static const char* kSound[9] = {                 // speaker with one wave
        "..X......",
        ".XX...X..",
        "XXX....X.",
        "XXX....X.",
        "XXX....X.",
        "XXX....X.",
        ".XX...X..",
        "..X......",
        "........."
    };
    static const char* kMute[9] = {                  // crossed speaker = sound is off
                                                     // (v0.1.6: the settings' sound button
                                                     // wears this while muted)
        "..X......",
        ".XX......",
        "XXX.X...X",
        "XXX..X.X.",
        "XXX...X..",
        "XXX..X.X.",
        "XXX.X...X",
        "..X......",
        "........."
    };
    static const char* kPlus[9] = {                  // new feature
        ".........",
        "....X....",
        "....X....",
        "....X....",
        ".XXXXXXX.",
        "....X....",
        "....X....",
        "....X....",
        "........."
    };
    static const char* kBug[9] = {                   // report a bug
        "..X...X..",
        "...XXX...",
        ".XXXXXXX.",
        "XX.XXX.XX",
        ".XXXXXXX.",
        "XX.XXX.XX",
        ".XXXXXXX.",
        "..XXXXX..",
        "........."
    };
    static const char* kPerson[9] = {                // dev profile
        "...XXX...",
        "...XXX...",
        ".........",
        "..XXXXX..",
        ".XXXXXXX.",
        ".XXXXXXX.",
        ".XXXXXXX.",
        ".XXXXXXX.",
        "........."
    };
    static const char* kDownload[9] = {              // arrow into a tray
        "....X....",
        "....X....",
        "....X....",
        "....X....",
        "..XXXXX..",
        "...XXX...",
        "....X....",
        "XX.....XX",
        "XXXXXXXXX"
    };
    static const char* kRefresh[9] = {               // v0.1.6: a magnifier = look
                                                     // for something = CHECK UPDATE
                                                     // (it no longer wears the
                                                     // tray arrow, which belongs
                                                     // to SOURCE ZIP's download)
        ".XXXX....",
        "X...X....",
        "X...X....",
        "X...X....",
        ".XXXX....",
        "....XX...",
        ".....XX..",
        "......XX.",
        ".......XX"
    };
    static const char* kCode[9] = {                  // angle brackets
        ".........",
        ".........",
        "...X.X...",
        "..X...X..",
        ".X.....X.",
        "..X...X..",
        "...X.X...",
        ".........",
        "........."
    };
    static const char* kCheck[9] = {                 // yes
        ".........",
        ".........",
        "......XX.",
        ".....XX..",
        "X...XX...",
        "XX.XX....",
        ".XXX.....",
        "..X......",
        "........."
    };
    static const char* kCross[9] = {                 // no / cancel
        ".........",
        ".X.....X.",
        "..X...X..",
        "...X.X...",
        "....X....",
        "...X.X...",
        "..X...X..",
        ".X.....X.",
        "........."
    };
    static const char* kLetter[9] = {                // "A" = word finding
        ".........",
        "...XXX...",
        "..X...X..",
        "..X...X..",
        ".XXXXXXX.",
        ".X.....X.",
        ".X.....X.",
        ".X.....X.",
        "........."
    };
    static const char* kF1[9] = {                    // the F1 key = HELP
        ".........",
        "XXXX...X.",
        "X....XX..",
        "XXX...X..",
        "X.....X..",
        "X.....X..",
        "X....XXX.",
        ".........",
        "........."
    };
    static const char* kShare[9] = {                 // v0.1.7: the share symbol - one node
                                                     // wired to two others. The PROFILE
                                                     // page's SHARE button wears it.
        "......XX.",
        ".....XXX.",
        "....X....",
        "...X.....",
        "XXX......",
        "XXX......",
        "...X.....",
        "....X.XX.",
        ".....XXX."
    };
    switch (icon) {
        case Panel::Icon::Gear:     return kGear;
        case Panel::Icon::Info:     return kInfo;
        case Panel::Icon::Key:      return kKey;
        case Panel::Icon::Play:     return kPlay;
        case Panel::Icon::Power:    return kPower;
        case Panel::Icon::Restart:  return kRestart;
        case Panel::Icon::Home:     return kHome;
        case Panel::Icon::Back:     return kBack;
        case Panel::Icon::Expand:   return kExpand;
        case Panel::Icon::Compress: return kCompress;
        case Panel::Icon::Screen:   return kScreen;
        case Panel::Icon::Trash:    return kTrash;
        case Panel::Icon::Sound:    return kSound;
        case Panel::Icon::Mute:     return kMute;
        case Panel::Icon::Plus:     return kPlus;
        case Panel::Icon::Bug:      return kBug;
        case Panel::Icon::Person:   return kPerson;
        case Panel::Icon::Download: return kDownload;
        case Panel::Icon::Refresh:  return kRefresh;
        case Panel::Icon::Code:     return kCode;
        case Panel::Icon::Check:    return kCheck;
        case Panel::Icon::Cross:    return kCross;
        case Panel::Icon::Letter:   return kLetter;
        case Panel::Icon::F1:       return kF1;
        case Panel::Icon::Share:    return kShare;
        default: return nullptr;
    }
}

void Panel::drawGlyph(sf::RenderTarget& t, Icon icon, sf::Vector2f center, sf::Color color) {
    if (const char* const* rows = glyphBitmap(icon))
        drawBitmap9(t, rows, center, color);
}
