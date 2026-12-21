#pragma once

// Small easing helpers for the UI motion layer: button hover/focus easing,
// the focus highlight gliding between buttons, panel slide-in/fade and the
// score popups. Pure math on purpose - no SFML here, so the numbers can be
// unit-tested headless (scripts/motion_check.cpp).
//
// Everything is frame-rate independent: the same wall-clock time always
// produces the same visual progress, whether the game runs at 30 or 240 fps.
namespace Motion {

// t is clamped to 0..1. easeOutCubic: fast start, soft landing (appearances).
float easeOutCubic(float t);
// Smooth both ends (the focus highlight gliding across the menu).
float easeInOutCubic(float t);

// Exponential approach: moves `current` toward `target`, covering the same
// fraction of the remaining distance per second regardless of frame rate.
// `rate` is the speed in 1/s (about 6 = relaxed, 14 = snappy). dt <= 0 (a
// frozen game) or rate <= 0 keeps the current value.
float approach(float current, float target, float rate, float dt);

}  // namespace Motion
