#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

// What keeps a scene's picture in step with its sound (issue 11).
namespace xport::pc {

// The game's world steps by the average of the last 15 passes, in seconds.
using WorldSteps = std::array<float, 15>;

// A scene's sound started `since` seconds ago. The stalls among the steps (over 50 ms and over twice the median, so that
// a slow PC's ordinary steps are none) were over by then, but the average would still hand them out in the scene: each is
// cut to an ordinary step, or to `since` if that is longer (time gone by with the sound is the scene's). Returns the
// new average.
inline float forget_stalls(WorldSteps& steps, float since) {
    WorldSteps sorted = steps;
    std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
    const float limit = std::max(0.05f, 2 * sorted[sorted.size() / 2]);
    float ordinary = 0, sum = 0;
    uint32_t count = 0;
    for (const float step : steps) {
        if (step <= limit) ordinary += step, ++count;
    }
    ordinary /= count;  // the median is never over the limit
    for (float& step : steps) {
        if (step > limit) step = std::min(step, std::max(ordinary, since));
        sum += step;
    }
    return sum / steps.size();
}

// The 10 ms chunks the mixer skips after the device ran out of sound for `silent` seconds: the game went on meanwhile,
// at most 1/3 of a second a pass (its own limit, World 0x47C1B0), so no more than that.
inline uint32_t missed_chunks(double silent) {
    return static_cast<uint32_t>(std::clamp(silent, 0.0, 1.0 / 3) * 100);
}

}  // namespace xport::pc
