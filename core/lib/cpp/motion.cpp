#include "motion.h"

#include <algorithm>
#include <cmath>

namespace Motion {

float easeOutCubic(float t) {
    t = std::clamp(t, 0.f, 1.f);
    const float u = 1.f - t;
    return 1.f - u * u * u;
}

float easeInOutCubic(float t) {
    t = std::clamp(t, 0.f, 1.f);
    // both halves meet at 0.5 with zero slope, like the arcade's own turns
    return t < 0.5f ? 4.f * t * t * t
                    : 1.f - std::pow(-2.f * t + 2.f, 3.f) / 2.f;
}

float approach(float current, float target, float rate, float dt) {
    if (rate <= 0.f || dt <= 0.f) return current;
    const float a = 1.f - std::exp(-rate * dt);
    return current + (target - current) * a;
}

}  // namespace Motion
