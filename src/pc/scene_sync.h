#pragma once

#include <algorithm>
#include <cstdint>

// What keeps a scene's picture in step with its sound (issue 11).
namespace xport::pc {

// The 10 ms chunks the mixer skips after the device ran out of sound for `silent` seconds: the game went on meanwhile,
// at most 1/3 of a second a pass (its own limit, World 0x47C1B0), so no more than that.
inline uint32_t missed_chunks(double silent) {
    return static_cast<uint32_t>(std::clamp(silent, 0.0, 1.0 / 3) * 100);
}

}  // namespace xport::pc
