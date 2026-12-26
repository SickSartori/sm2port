// DirectSound 3D: the level by distance and the side a sound is heard from.

#include <cmath>

#include "pc/audio_3d.h"
#include "test.h"

using namespace xport::pc;

namespace {

bool near_to(float a, float b) { return std::fabs(a - b) < 1e-3f; }

Source3d at(float x, float y, float z) {
    Source3d source;
    source.position = {x, y, z};
    source.min_distance = 10;
    source.max_distance = 60;
    source.curve = {1.0f, 0.5f, 0.25f, 0.125f, 0.0f};  // the game's
    source.curve_points = 5;
    return source;
}

}  // namespace

int main() {
    // The game's curve: whole for the first fifth of the way, then down to nothing at the maximum distance.
    const Source3d source = at(0, 0, 0);
    CHECK(near_to(distance_gain(source, 0), 1));
    CHECK(near_to(distance_gain(source, 10), 1));
    CHECK(near_to(distance_gain(source, 20), 1));
    CHECK(near_to(distance_gain(source, 25), 0.75f));
    CHECK(near_to(distance_gain(source, 30), 0.5f));
    CHECK(near_to(distance_gain(source, 50), 0.125f));
    CHECK(near_to(distance_gain(source, 60), 0));
    CHECK(near_to(distance_gain(source, 1000), 0));

    // Without a curve: half at twice the minimum distance, and no further down after the maximum.
    Source3d plain = source;
    plain.curve_points = 0;
    CHECK(near_to(distance_gain(plain, 20), 0.5f));
    CHECK(near_to(distance_gain(plain, 60), distance_gain(plain, 1000)));
    plain.rolloff = 0;
    CHECK(near_to(distance_gain(plain, 60), 1));

    // Ahead the same in both ears, at the right louder in the right one, at the left the mirror of it.
    const Listener3d listener;
    const Heard3d ahead = hear(at(0, 0, 5), listener), right = hear(at(5, 0, 0), listener);
    const Heard3d left = hear(at(-5, 0, 0), listener), behind = hear(at(0, 0, -5), listener);
    CHECK(near_to(ahead.left, ahead.right) && ahead.left > 0.8f && ahead.left < 0.9f);
    CHECK(right.right > 3 * right.left && right.left > 0.2f);
    CHECK(near_to(left.left, right.right) && near_to(left.right, right.left));
    CHECK(near_to(behind.left, behind.right) && behind.left < ahead.left);

    // On the listener: no side and no jump when it passes by. The height does not count, as in the library.
    const Heard3d here = hear(at(0, 0, 0), listener), beside = hear(at(0.01f, 0, 0), listener);
    CHECK(near_to(here.left, here.right));
    CHECK(std::fabs(beside.left - here.left) < 0.02f && std::fabs(beside.right - here.right) < 0.02f);
    CHECK(near_to(hear(at(5, 100, 0), listener).right, right.right));

    // The listener turned to the right and moved: what was at the right is ahead.
    Listener3d turned;
    turned.position = {100, 0, 0};
    turned.front = {1, 0, 0};
    const Heard3d faced = hear(at(105, 0, 0), turned);
    CHECK(near_to(faced.left, ahead.left) && near_to(faced.right, ahead.right));
    CHECK(hear(at(100, 0, 5), turned).left > hear(at(100, 0, 5), turned).right);

    // Looking down at the ground, the side is still the side.
    Listener3d down;
    down.front = {0, -0.8f, 0.6f};
    down.top = {0, 0.6f, 0.8f};
    CHECK(near_to(hear(at(5, 0, 0), down).right, right.right));

    // Doppler: coming nearer higher, going away lower, still nothing.
    Source3d moving = at(0, 0, 50);
    CHECK(hear(moving, listener).pitch == 0);
    moving.velocity = {0, 0, -34.2f};
    CHECK(hear(moving, listener).pitch == 563);
    moving.velocity = {0, 0, 34.2f};
    CHECK(hear(moving, listener).pitch == -623);

    // Turned off (DS3DMODE_DISABLE): as if ahead, wherever it is.
    Source3d off = at(1000, 0, 0);
    off.disabled = true;
    CHECK(near_to(hear(off, listener).left, ahead.left) && near_to(hear(off, listener).right, ahead.right));
    return test_result();
}
