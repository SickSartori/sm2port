// The logo laid over the title picture: covered where it is solid, mixed where it is half there, the game's elsewhere.
#include "pc/title_logo.h"

#include <cstdio>
#include <cstdlib>

using namespace xport::pc;

#define CHECK(condition)                                                    \
    do {                                                                    \
        if (!(condition)) {                                                 \
            std::printf("line %d: %s\n", __LINE__, #condition);             \
            std::exit(1);                                                   \
        }                                                                   \
    } while (0)

int main() {
    TextureImage picture;  // 2x1, black then grey (200), with room at the end of the row
    picture.width = 2, picture.height = 1, picture.layout = TextureLayout::Bgra8, picture.row_pitch = 12;
    picture.data = {0, 0, 0, 255, 200, 200, 200, 255, 9, 9, 9, 9};
    std::vector<uint8_t> over(8 * 4, 0);  // 8 across, 1 down: solid, half there, the rest nothing
    over[0] = 10, over[1] = 20, over[2] = 30, over[3] = 255;
    over[4] = 100, over[5] = 100, over[6] = 100, over[7] = 128;
    lay_over(picture, over, 8, 1);
    CHECK(picture.width == 8 && picture.height == 4 && picture.row_pitch == 32 && picture.data.size() == 128);
    const auto at = [&](int x, int y, int c) { return picture.data[y * 32 + x * 4 + c]; };
    CHECK(at(0, 0, 0) == 10 && at(0, 0, 1) == 20 && at(0, 0, 2) == 30 && at(0, 0, 3) == 255);
    CHECK(at(1, 0, 0) == 50);                       // half of 100 over black
    CHECK(at(0, 1, 0) == 0 && at(7, 0, 0) == 200);  // below the logo and beside it: the game's
    CHECK(at(3, 2, 0) > 50 && at(3, 2, 0) < at(4, 2, 0) && at(4, 2, 0) < 150);  // smooth between its two pixels
    std::puts("ok");
}
