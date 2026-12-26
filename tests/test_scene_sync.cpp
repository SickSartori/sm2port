// A stall right before a scene's sound stays out of the scene, one after it is caught up with; so are the mixer's gaps.

#include <cmath>

#include "pc/scene_sync.h"
#include "test.h"

using namespace xport::pc;

namespace {

bool near_to(float a, float b) { return std::fabs(a - b) < 0.0005f; }

WorldSteps all(float step) {
    WorldSteps steps;
    steps.fill(step);
    return steps;
}

}  // namespace

int main() {
    // 60 fps, 300 ms lost before the sound: nothing of it is left to hand out.
    WorldSteps steps = all(0.016f);
    steps[4] = 0.3f;
    CHECK(near_to(forget_stalls(steps, 0.001f), 0.016f));
    CHECK(near_to(steps[4], 0.016f));

    // The same time lost after the sound started is the scene's; half before and half after, half is.
    steps[5] = 0.3f;
    CHECK(near_to(forget_stalls(steps, 0.31f), (14 * 0.016f + 0.3f) / 15));
    steps[5] = 0.3f;
    CHECK(near_to(forget_stalls(steps, 0.15f), (14 * 0.016f + 0.15f) / 15));

    // Ordinary steps stay: the whole milliseconds of 30 and 120 fps, and a PC at 12 fps.
    steps = all(0.031f);
    steps[2] = 0.047f;
    CHECK(near_to(forget_stalls(steps, 0), (14 * 0.031f + 0.047f) / 15));
    steps = all(0);
    for (size_t i = 0; i < steps.size(); i += 2) steps[i] = 0.016f;
    CHECK(near_to(forget_stalls(steps, 0), 8 * 0.016f / 15));
    steps = all(0.083f);
    CHECK(near_to(forget_stalls(steps, 0), 0.083f));

    CHECK(missed_chunks(-0.02) == 0);  // counted up to the end of the queue, which may still be ahead
    CHECK(missed_chunks(0.009) == 0);
    CHECK(missed_chunks(0.155) == 15);
    CHECK(missed_chunks(10) == 33);
    return test_result();
}
