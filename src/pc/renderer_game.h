#pragma once

#include <cstdint>

namespace xport::pc {

// The health ring (top left, with the spider-sense meter): pieces of a 256x256 atlas, the only HUD texture of that
// format; the markers over the streets are pieces of it too. The game draws it only while playing, not under its
// menus nor in its cutscenes.
constexpr uint32_t kRingAtlasFormat = 0x08810E29;

// F7: the HUD hidden or shown again (renderer_game.cpp).
void renderer_game_toggle_hud();

// Whether the game's HUD is on screen (its health ring was drawn in the last few frames).
bool renderer_game_hud_up();

}  // namespace xport::pc
