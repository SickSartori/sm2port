// What the mixer skips after a gap in the sound.

#include "pc/scene_sync.h"
#include "test.h"

using namespace xport::pc;

int main() {
    CHECK(missed_chunks(-0.02) == 0);  // counted up to the end of the queue, which may still be ahead
    CHECK(missed_chunks(0.009) == 0);
    CHECK(missed_chunks(0.155) == 15);
    CHECK(missed_chunks(10) == 33);
    return test_result();
}
