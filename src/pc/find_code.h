#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace xport::pc {

// The only place in [begin, end) with these bytes; nullptr if there is none, or more than one.
inline const uint8_t* find_only(const uint8_t* begin, const uint8_t* end, const std::vector<uint8_t>& bytes) {
    const uint8_t* found = std::search(begin, end, bytes.begin(), bytes.end());
    if (found == end || std::search(found + 1, end, bytes.begin(), bytes.end()) != end) return nullptr;
    return found;
}

}  // namespace xport::pc
