#pragma once

// sm2port's logo over the game's own, which is painted in the title picture (renderer_game.cpp).

#include <algorithm>
#include <cstdint>
#include <vector>

#include "pc/nv2a_texture.h"

namespace xport::pc {

// `picture` (BGRA8) enlarged to `width`, its shape kept, with `over` laid over its top rows: BGRA with its own
// transparency, `width` across and `over_height` down.
inline void lay_over(TextureImage& picture, const std::vector<uint8_t>& over, uint32_t width, uint32_t over_height) {
    struct Step {
        uint32_t first, second, part;  // two neighbours and how much of the second, of 256
    };
    const auto steps = [](uint32_t from, uint32_t to) {
        std::vector<Step> all(to);
        for (uint32_t i = 0; i < to; ++i) {
            const float at = std::clamp((i + 0.5f) * from / to - 0.5f, 0.0f, from - 1.0f);
            const uint32_t first = static_cast<uint32_t>(at);
            all[i] = {first, std::min(first + 1, from - 1), static_cast<uint32_t>((at - first) * 256)};
        }
        return all;
    };
    TextureImage out;
    out.width = width;
    out.height = picture.height * width / picture.width;
    out.layout = TextureLayout::Bgra8;
    out.row_pitch = width * 4;
    out.data.resize(static_cast<size_t>(out.row_pitch) * out.height);
    const std::vector<Step> across = steps(picture.width, out.width), down = steps(picture.height, out.height);
    for (uint32_t y = 0; y < out.height; ++y) {
        const uint8_t* upper = picture.data.data() + static_cast<size_t>(down[y].first) * picture.row_pitch;
        const uint8_t* lower = picture.data.data() + static_cast<size_t>(down[y].second) * picture.row_pitch;
        uint8_t* to = out.data.data() + static_cast<size_t>(y) * out.row_pitch;
        const uint8_t* logo = y < over_height ? over.data() + static_cast<size_t>(y) * width * 4 : nullptr;
        for (uint32_t x = 0; x < width; ++x, to += 4) {
            const Step& s = across[x];
            const uint32_t alpha = logo ? logo[x * 4 + 3] : 0;
            for (uint32_t c = 0; c < 4; ++c) {
                const uint32_t top = upper[s.first * 4 + c] * (256 - s.part) + upper[s.second * 4 + c] * s.part;
                const uint32_t bottom = lower[s.first * 4 + c] * (256 - s.part) + lower[s.second * 4 + c] * s.part;
                const uint32_t game = (top * (256 - down[y].part) + bottom * down[y].part) >> 16;
                to[c] = static_cast<uint8_t>(alpha && c < 3 ? (game * (255 - alpha) + logo[x * 4 + c] * alpha + 127) / 255 : game);
            }
        }
    }
    picture = std::move(out);
}

}  // namespace xport::pc
