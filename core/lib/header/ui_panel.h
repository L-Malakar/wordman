#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// A simple menu screen: dim background, text, clickable buttons and one slider.
// Positions are in MAP pixels (the maze is 224x248, the HUD rows sit above and below it).
class Panel {
public:
    enum class Align { Left, Center, Right };
    enum class Icon { None, Gear, Info, Key, Play, Power, Restart, Home, Back,
                      Expand, Compress, Trash, Sound, Mute, Plus, Bug, Person,
                      Download, Refresh, Code, Check, Cross, Letter, Screen, F1,
                      Share };

    static bool loadFont(const std::string& path);      // once, shared by every panel

    void setTransform(sf::Vector2f origin, float scale) { m_origin = origin; m_scale = scale; }
    void clear();
    void setDim(int alpha) { m_dim = alpha; }           // 0..255 black layer over the whole game
    // Width (map pixels) the dim layer covers. Set once from MapBox's real maze
    // width: the maze's right wall sits one column past the arcade's 224-wide
    // playfield and used to stay bright under every dimmed menu.
    static void setDimWidth(float mapPixels) { s_dimW = mapPixels; }

    void addText(const std::string& text, sf::Vector2f mapPos, sf::Color color,
                 float size = 8.f, Align align = Align::Center);
    // `enabled = false` renders the button dull (grey frame and ink) and makes
    // it unclickable: the mouse ignores it and keyboard focus skips over it.
    void addButton(int id, const std::string& label, sf::Vector2f center, sf::Vector2f size,
                   float textSize = 8.f, Icon icon = Icon::None, bool enabled = true);
    void setSlider(sf::Vector2f center, float width, float value01);
    void setSliderLocked(bool locked);   // a locked bar ignores the mouse (freezes the volume while muted)
    void addIconButton(int id, Icon icon, sf::Vector2f center, sf::Vector2f size);

    float sliderValue()    const { return m_slider.value; }      // 0..1
    bool  sliderDragging() const { return m_slider.dragging; }

    // `world` = mouse position in window coordinates (window.mapPixelToCoords)
    void mouseMoved(sf::Vector2f world);
    int  mousePressed(sf::Vector2f world);              // id of the clicked button, or 0
    void mouseReleased();

    // Keyboard: arrows move the highlight to the nearest button inside a 45°
    // cone around the pressed direction (every button stays reachable),
    // Tab steps through the buttons, Enter uses it
    void keyNavigate(int delta);        // -1 = previous button, +1 = next (wraps around; Tab)
    bool keyDir(int dx, int dy);        // spatial step: (0,-1)=up (1,0)=right ...
                                        // true when the highlight moved
    int  focusedId() const;             // id of the highlighted button, or 0 if none
    void resetFocus();                  // no button highlighted (a fresh screen)

    // ---- motion (see motion.h) ----
    // Advance the hover/focus easing and the focus glide. Call once per frame
    // for the panel that is on screen, with REAL time (runs while the game
    // itself is paused). Drawing a panel that was never updated is safe: the
    // appear value starts fully visible.
    void update(float dt);
    // Restart the slide-in/fade of this panel (called when it becomes the
    // active screen).
    void show();

    void draw(sf::RenderTarget& target);
    void draw(sf::RenderTarget& target, float alphaMult);   // same draw under an extra alpha (smooth fade-outs)
    void setMcBox(sf::FloatRect box);    // sit the page's content inside a Minecraft-style text box
    void drawVolumeToast(sf::RenderTarget& target, float volume01, bool muted,
                         float secondsLeft, float secondsTotal, float sinceAppear);
    bool volumeToastHit(sf::Vector2f world) const;   // true when a view-coordinate click lands on the volume toast

private:
    struct TextItem   { std::string text; sf::Vector2f pos; sf::Color color; float size; Align align; };
    struct ButtonItem { int id; std::string label; sf::FloatRect rect; bool hover = false;
                        float anim = 0.f; float textSize = 8.f; Icon icon = Icon::None;
                        bool enabled = true; };   // anim: 0..1 hover/focus easing
    struct SliderItem { bool active = false; sf::Vector2f center; float width = 0.f;
                        float value = 0.f; bool dragging = false; bool locked = false; };

    sf::FloatRect m_mcBox = {};           // when set, the content sits inside a Minecraft-style box

    sf::Vector2f toMap(sf::Vector2f world) const { return (world - m_origin) / m_scale; }
    const ButtonItem* findButton(int id) const;
    void setFocusId(int id);            // records the glide start when the highlight moves
    sf::Color tint(sf::Color c) const;  // multiplies in the panel's appear alpha
    sf::Vector2f originNow() const;     // draw origin, slid by the appear animation
    void drawText(sf::RenderTarget& t, const std::string& s, sf::Vector2f pos,
                  sf::Color color, float size, Align align);
    void drawRect(sf::RenderTarget& t, sf::FloatRect rect, sf::Color fill,
                  sf::Color outline, float thickness);
    void drawMcFrame(sf::RenderTarget& t, sf::FloatRect box);
    void setSliderFromMouse(sf::Vector2f mapPos);
    void drawGlyph(sf::RenderTarget& t, Icon icon, sf::Vector2f center, sf::Color color);
    void drawBitmap9(sf::RenderTarget& t, const char* const* rows,
                     sf::Vector2f center, sf::Color color);   // all icons are 9x9 pixel glyphs

    std::vector<TextItem>   m_texts;
    std::vector<ButtonItem> m_buttons;
    SliderItem m_slider;
    int  m_focusId = 0;                 // highlighted button (0 = none); kept when a screen is rebuilt
    bool m_focusFromMouse = false;
    int   m_dim = 0;

    // Motion state: m_appear runs 0 -> 1 while the panel slides in; the glide
    // carries the highlight rectangle from the old button to the new one.
    float        m_appear    = 1.f;     // 0 just shown, 1 fully in place
    float        m_alphaEff  = 1.f;     // easeOutCubic(m_appear), refreshed at draw time
    bool         m_gliding   = false;
    float        m_glideT    = 1.f;     // 0..1 progress of the focus glide
    sf::FloatRect m_glideFrom{sf::Vector2f(0.f, 0.f), sf::Vector2f(0.f, 0.f)};
    sf::FloatRect m_glideTo  {sf::Vector2f(0.f, 0.f), sf::Vector2f(0.f, 0.f)};

    sf::Vector2f m_origin{0.f, 0.f};
    float m_scale = 1.f;

    static inline float s_dimW = 224.f;    // arcade width until the map is parsed
};
