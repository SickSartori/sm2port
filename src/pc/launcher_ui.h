#pragma once

// The launcher: the game window's first screen, before the game starts. Disc check and first-run guide, settings,
// keyboard keys, version and updates; in the game's colours, with sm2port's logo and pictures.
// The same pages come back during the game as the in-game menu.

#include <windows.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

#include "pc/game_disc.h"

namespace xport::pc {

// Runs until the player starts the game (returns the verified disc) or quits (returns nothing). With `questions_only`
// (a start that would skip the launcher) it shows only what the player must answer first, the saves found in another
// folder, and then starts the game by itself if the disc is good.
std::optional<GameDisc> run_launcher(HWND window, const std::filesystem::path& exe_directory, bool questions_only = false);

// The in-game menu: the launcher's settings and controls over the paused game, opened with F1 or a controller's
// Back+Start, and when the window goes to the background (setting pause_in_background). Also draws the frame
// counter (setting fps_counter). Call once the window and the renderer exist; `disc_path` gives the logo.
void start_game_menu(HWND window, const std::filesystem::path& disc_path);
// Opens the menu (a controller's Back+Start).
void game_menu_open();

// A picture in the DLL's resources (launcher_resources.h), 4 bytes a pixel in the WIC `format`; empty if it cannot be read.
std::vector<uint8_t> resource_picture(int id, const GUID& format, uint32_t& width, uint32_t& height);

}  // namespace xport::pc
