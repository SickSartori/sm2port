#pragma once

#include <cstdint>

namespace xport::pc {

// Direct3D's software methods: NO_OPERATION with an argument stops the GPU and interrupts the CPU, whose handler
// (0x003C7A90) takes the argument's low 5 bits as the kind of method (1 to 14) and jumps through a table of 14 entries.
// Kinds 2, 3, 4 and 10 point at the handler's error exit (0x003C7C85) and so do 0 and 15 to 31: it prints "GPU generated
// an error!" with the argument as Data and stops at an int3 (0x003C7CBA). The game itself never sends those, so such an
// argument comes from a push buffer read out of step, not from Direct3D (mc3port's issue 47, the same library code).
constexpr uint32_t kSoftwareMethodTable = 0x003C7CC4;
constexpr uint32_t kSoftwareMethodKinds = 14;
constexpr uint32_t kSoftwareMethodError = 0x003C7C85;

// The table of the Direct3D library of the game's disc: kinds 1, 5 to 9 and 11 to 14 have a handler, the same kinds as
// in mc3port's.
constexpr uint32_t kKnownSoftwareMethodTable[kSoftwareMethodKinds] = {
    0x003C7AB8, 0x003C7C85, 0x003C7C85, 0x003C7C85, 0x003C7C13, 0x003C7C2C, 0x003C7C2C,
    0x003C7C46, 0x003C7C6E, 0x003C7C85, 0x003C7BC3, 0x003C7BF5, 0x003C7BCB, 0x003C7BFB};

// Whether the table read from the game is the one above: a different build of the library may know other kinds, and
// then nothing is judged.
inline bool software_method_table_is_known(const uint32_t* table) {
    for (uint32_t i = 0; i < kSoftwareMethodKinds; ++i) {
        if (table[i] != kKnownSoftwareMethodTable[i]) return false;
    }
    return true;
}

// Whether the game's handler has code for the argument's kind (table: its 14 entries, error: where the unknown go).
inline bool software_method_known(uint32_t argument, const uint32_t* table, uint32_t error) {
    const uint32_t kind = argument & 0x1F;
    return kind >= 1 && kind <= kSoftwareMethodKinds && table[kind - 1] != error;
}

}  // namespace xport::pc
