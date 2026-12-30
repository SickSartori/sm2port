#pragma once

#include <cstdint>

#include "core/xbe.h"

namespace xport::pc {

// Where an address of the Italian build is in this build's XBE: the Europe (Fr,De,Es) build has its .data and
// the code from 0x34E92C at least 0x40 lower (some of the code and constants before are elsewhere: players' logs show
// their patches skipped), the World one has the game's code 0x300 higher, the XDK libraries 0x2E0 and .data 0x2A0. 0 for an unknown build.
uint32_t build_address(const Xbe& xbe, uint32_t italy_address);

// Replaces XDK library functions that drive hardware the port does not emulate (the USB host controller behind
// the controllers and memory units) with host implementations. Addresses are the Italian build's, moved with
// build_address; every patch checks the original bytes first and is skipped, with a log line, if they differ.
void apply_hle_patches(const Xbe& xbe);

// Once a frame, from the game's controller reads: settings that write the game's variables (the fixed time of day,
// the field of view).
void hle_frame();

// While the mouse turned the camera lately: the game keeps the camera where it is, as with the stick held.
void hle_mouse_holds_camera(bool holds);

// Setting frame_rate 120: whether the game takes its step from 120 blanks a second now. If not (a disc not known, a film),
// they are 60, or it would play at double speed.
bool hle_blanks_at_120();

// Setting widescreen 2: whether the game's camera took the screen's shape. If not, 3D frames stay 16:9.
bool hle_wide_shape();

// A pack of AMALGA_XB.PAK is being read (kernel_io.cpp): SPIDERMAN, not asked for by the port, means the hero is in
// the suit again (a level, a save or a mission loaded), so setting hero_skin gives the chosen costume once more.
void hle_pack_loaded(const char* name);

// A scene's sound starts now (dsound_hle.cpp): what the world still has to catch up with stays out of the scene.
void hle_scene_sound_starts();

}  // namespace xport::pc
