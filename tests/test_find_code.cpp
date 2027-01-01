// The code a patch looks for by its bytes: found only where it stands alone.

#include "pc/find_code.h"
#include "test.h"

using namespace xport::pc;

int main() {
    const uint8_t text[] = {1, 2, 3, 9, 1, 2, 4, 9, 1, 2};
    const uint8_t* end = text + sizeof(text);
    CHECK(find_only(text, end, {1, 2, 4}) == text + 4);
    CHECK(find_only(text, end, {4, 9, 1, 2}) == text + 6);  // at the very end
    CHECK(!find_only(text, end, {1, 2}));                    // three times
    CHECK(!find_only(text, end, {2, 3, 4}));
    CHECK(!find_only(text, end, {1, 2, 5}));                 // cut by the end
    return test_result();
}
