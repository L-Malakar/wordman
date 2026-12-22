// Headless checks for the Wordman motion layer (motion.h / motion.cpp).
// Pure math - no SFML needed. Verifies the easing curves and the
// frame-rate independence guarantee that the UI motion relies on.
#include "motion.h"

#include <cmath>
#include <cstdio>

static int g_fail = 0;
#define CHECK(cond, msg)                                                     \
    do {                                                                     \
        if (cond) printf("PASS  %s\n", (msg));                               \
        else { printf("FAIL  %s\n", (msg)); ++g_fail; }                      \
    } while (0)

int main() {
    // 1. endpoints
    CHECK(Motion::easeOutCubic(0.f) == 0.f && Motion::easeOutCubic(1.f) == 1.f,
          "easeOutCubic: starts at 0, ends at 1");
    CHECK(Motion::easeInOutCubic(0.f) == 0.f && Motion::easeInOutCubic(1.f) == 1.f,
          "easeInOutCubic: starts at 0, ends at 1");
    CHECK(std::fabs(Motion::easeInOutCubic(0.5f) - 0.5f) < 1e-6f,
          "easeInOutCubic: passes through the middle");

    // 2. monotonic non-decreasing over the whole range (no visual stutter)
    bool monoOut = true, monoInOut = true;
    float prevOut = -1.f, prevInOut = -1.f;
    for (int i = 0; i <= 1000; ++i) {
        const float t = i / 1000.f;
        const float o = Motion::easeOutCubic(t), io = Motion::easeInOutCubic(t);
        if (o < prevOut) monoOut = false;
        if (io < prevInOut) monoInOut = false;
        prevOut = o; prevInOut = io;
    }
    CHECK(monoOut, "easeOutCubic: monotonic over 1001 samples");
    CHECK(monoInOut, "easeInOutCubic: monotonic over 1001 samples");

    // 3. easing output stays in [0, 1] even for out-of-range t (clamped)
    bool inRange = true;
    for (float t = -2.f; t <= 3.f; t += 0.037f) {
        const float o = Motion::easeOutCubic(t), io = Motion::easeInOutCubic(t);
        if (o < 0.f || o > 1.f || io < 0.f || io > 1.f) inRange = false;
    }
    CHECK(inRange, "easing clamps out-of-range t into [0, 1]");

    // 4. frame-rate independence: one 1 s step == 60 x (1/60) s == 7 x (1/7) s
    const float rate = 9.f, from = 0.1f, to = 0.9f;
    const float one = Motion::approach(from, to, rate, 1.f);
    float sixty = from;
    for (int i = 0; i < 60; ++i) sixty = Motion::approach(sixty, to, rate, 1.f / 60.f);
    float seven = from;
    for (int i = 0; i < 7; ++i) seven = Motion::approach(seven, to, rate, 1.f / 7.f);
    CHECK(std::fabs(one - sixty) < 1e-4f && std::fabs(one - seven) < 1e-4f,
          "approach: same wall-clock time, same result at any frame rate");

    // 5. approach never overshoots and never moves when the game is frozen
    float p = 0.f;
    bool overshoot = false;
    for (int i = 0; i < 2000; ++i) {
        p = Motion::approach(p, 1.f, 14.f, 1.f / 30.f);
        if (p > 1.f) overshoot = true;
    }
    CHECK(!overshoot && std::fabs(p - 1.f) < 1e-3f,
          "approach: converges to the target without overshooting");
    CHECK(Motion::approach(0.3f, 1.f, 14.f, 0.f) == 0.3f,
          "approach: dt = 0 (frozen game) keeps the value");
    CHECK(Motion::approach(0.3f, 1.f, 0.f, 0.1f) == 0.3f,
          "approach: rate = 0 keeps the value");

    printf("=== %s: %d failures ===\n", g_fail ? "FAILED" : "ALL GREEN", g_fail);
    return g_fail ? 1 : 0;
}
