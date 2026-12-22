#pragma once
#include <SFML/Graphics.hpp>
#include <string>

// Builds the three extra mazes at runtime from the ASCII layouts in
// map_layouts.h — no new asset files. The walls are drawn in the classic
// arcade outline style (1px face lines, chamfered corners, double-line
// border), each maze in its own wall color like the Pac-Man family mazes;
// dots and pellets use the same peach color and sizes as the classic
// overlays, and the ghost house is copied pixel-for-pixel from the classic
// maze image, so the whole image-driven pipeline (MapBox collision, Map
// textures + white flash, EatSystem dot discovery, ghost house logic)
// consumes generated maps exactly like the classic one.
namespace MapGen {

// Reads "map/map_full_.png" once — the only asset access, and only to stamp
// the classic ghost house into every generated maze. Returns false if the
// classic maze file is missing (the game cannot run without it anyway).
bool loadClassic(const std::string& assetDir);

// Renders layout `id` (0..count()-1) into the three images the game's
// loaders parse: the maze bitmap (black background, outline walls in the
// maze's color, pink door) and two transparent overlays (food dots, power
// pellets). Returns false on an out-of-range id.
bool render(int id, sf::Image& maze, sf::Image& food, sf::Image& power);

int         count();
const char* name(int id);            // "MS. PAC", "CRAZY OTTO", "COOKIE MAN"
sf::Color   wallColor(int id);       // each maze's own wall color (family style)

// The map a level plays on: level 1 is the classic file, then the rotation
// repeats every COUNT levels. Returns -1 for the classic file (no generation
// needed), else the layout id. nameForLevel() names it ("CLASSIC" for -1).
int         layoutForLevel(int level);
const char* nameForLevel(int level);

} // namespace MapGen
