#include "pc/hle_patches.h"

#include <windows.h>
#include <intrin.h>

#include <cstdint>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "pc/exec_memory.h"
#include "pc/find_code.h"
#include "pc/game_pause.h"
#include "pc/hero_skins.h"
#include "pc/log.h"
#include "pc/nv2a.h"
#include "pc/renderer_d3d11.h"
#include "pc/scene_sync.h"
#include "pc/settings.h"

namespace xport::pc {
namespace {

// --- time stamp counter ---
//
// The game turns the CPU time stamp counter into time assuming the Xbox's 733 MHz: its clock
// divides rdtsc by 733333 and XAPI's QueryPerformanceFrequency returns 733333333. The PC's counter runs at several
// GHz, so everything timed that way went 5-6 times too fast (menu key repeat made the controller "too sensitive").
// These rdtsc sites read a 733 MHz counter made from the game's performance counter instead (game_ticks: from the
// game's start, without the time it spent paused in the in-game menu).

constexpr uint64_t kXboxCpuHz = 733333333;

uint64_t xbox_time_stamp() {
    static const uint64_t frequency = [] {
        LARGE_INTEGER value;
        QueryPerformanceFrequency(&value);
        return static_cast<uint64_t>(value.QuadPart);
    }();
    const auto counter = static_cast<uint64_t>(game_ticks());
    return counter / frequency * kXboxCpuHz + counter % frequency * kXboxCpuHz / frequency;
}

// Replaces "rdtsc; ret": the result in edx:eax, every other register kept.
__declspec(naked) void rdtsc_function() {
    __asm {
        push ecx
        call xbox_time_stamp
        pop ecx
        ret
    }
}

// Replaces "push edx; rdtsc; pop edx; ret": the low half in eax, edx kept.
__declspec(naked) void rdtsc_low_function() {
    __asm {
        push ecx
        push edx
        call xbox_time_stamp
        pop edx
        pop ecx
        ret
    }
}

// XAPI QueryPerformanceCounter: rdtsc into the LARGE_INTEGER, returns TRUE.
uint32_t __stdcall query_performance_counter(uint64_t* counter) {
    *counter = xbox_time_stamp();
    return 1;
}

// The game's own clock (0x34E96A): where it has no fixed frame rate it reads the time stamp counter and divides by the
// Xbox's 733 MHz. It is patched to read the same 733 MHz counter as the rest (the frame rates it runs at, 29.97 or
// 59.94, need none of this). Replaces "rdtsc; mov [esp+0Ch],eax" (6 bytes) by a call to this and a nop.
__declspec(naked) void game_clock_read() {
    __asm {
        push ecx
        call xbox_time_stamp
        pop ecx
        mov dword ptr [esp + 10h], eax  // the return address is on the stack: [esp+0Ch] of the patched code
        ret
    }
}

// --- GPU channel ---
//
// Direct3D's kick-off flushes the write-back cache and writes PUT, and a helper reads GET, thousands of times a second,
// each a register trap. The flush does nothing on a PC (caches are coherent), so it goes, and PUT and GET are reached
// by a call. [device+0x1C20] can also point at a channel in memory: that one is accessed as before.

// Where the two replacements below go back to, in this build (apply_hle_patches sets them).
uint32_t g_kick_off_return = 0, g_read_get_return = 0;

// Replaces the flush and the write of PUT (0x3C4217-0x3C424A): PUT in edx, device in esi; ecx and edx are left as the
// original left them.
__declspec(naked) void kick_off_without_trap() {
    __asm {
        mov ecx, dword ptr [esi + 0x1C20]
        and edx, 0x0FFFFFFF
        cmp ecx, kNv2aUserChannel
        jne in_memory
        push ecx
        push edx
        push edx
        call nv2a_kick_off
        add esp, 4
        pop edx
        pop ecx
        jmp done
    in_memory:
        mov dword ptr [ecx + 0x40], edx
    done:
        jmp dword ptr [g_kick_off_return]
    }
}

// Replaces the read of GET (0x3C4090-0x3C4098): device in ecx, GET wanted in eax; edx is not live.
__declspec(naked) void read_get_without_trap() {
    __asm {
        mov eax, dword ptr [ecx + 0x1C20]
        cmp eax, kNv2aUserChannel
        jne in_memory
        push ecx
        call nv2a_dma_get
        pop ecx
        jmp done
    in_memory:
        mov eax, dword ptr [eax + 0x44]
    done:
        jmp dword ptr [g_read_get_return]
    }
}

struct JumpPatch {
    const char* name;
    uint32_t address;
    std::vector<uint8_t> original;  // checked before patching
    const void* target;
};

// Addresses of the Italian build (build_address moves them to the others; the bytes are checked either way).
// D3D's fence wait (Italy 0x3C43D0), when the GPU is still far from the fence (8 KB of commands or more), turns the NOPs
// reserved at the fence into a software method that sets an event (device+0x1DCC) and sleeps on it (0x3C4518). Far is
// measured from GET, which here follows the drawing; with the render thread the GPU thread has read well past it, so
// the NOPs could already be read as NOPs: the event never came and the game froze (mc3port: switching cars in the
// garage at 120 fps, report 159174; the same D3D here). The wait now also ends when the fence is passed, as the spin for a near fence does (signed,
// like the patched loop at 0x3C450D).
// The game's own KeWaitForSingleObject (in edi at the hook) waits on the event as before, so its set wakes the game
// at once; a timeout of 1 ms looks at the fence. (Polling with Sleep(1) cost frames: up to 15 ms a wait.)
void __stdcall wait_near_fence(uint32_t device, uint32_t fence);
using KeWaitForSingleObjectFunction = int32_t(__stdcall*)(uint32_t object, uint32_t reason, uint32_t mode,
                                                          uint32_t alertable, int64_t* timeout);
void __cdecl wait_fence_or_event(uint32_t device, uint32_t fence, uint32_t wait_function) {
    const auto wait = reinterpret_cast<KeWaitForSingleObjectFunction>(static_cast<uintptr_t>(wait_function));
    const auto issued = reinterpret_cast<volatile uint32_t*>(device + 0x2C);
    const auto* done = reinterpret_cast<volatile uint32_t*>(*reinterpret_cast<volatile uint32_t*>(device + 0x30));
    for (;;) {
        int64_t timeout = -10000;  // 1 ms, relative, in 100 ns
        if (wait(device + 0x1DCC, 6, 1, 0, &timeout) == 0) {  // Executive, UserMode, as the game's own call
            // The event can be one left set by an earlier wait that ended on its fence, and it comes when the GPU
            // thread reads the method, before that fence is drawn: either way the fence may not be passed yet, and
            // the caller (D3D's MakeSpace) then hands out the space behind it without reading GET again.
            wait_near_fence(device, fence);
            return;
        }
        // Most waits outlast 1 ms with the event still to come (the GPU is simply far from the fence): sleep on it
        // again. Spinning here instead (4 ms of SwitchToThread after each timeout) kept the game's core busy most of
        // the time (mc3port: 650 ms a second in a drive, 28 Nov 2026).
        if (static_cast<int32_t>(*issued - fence) >= static_cast<int32_t>(*issued - *done)) return;
    }
}

// Replaces "add esi,1DCCh" at 0x3C451E (esi = device, edi = KeWaitForSingleObject just loaded, ebp = the fence's record, whose first word the spin at 0x3C44FD
// waits for when it comes from the same place) and returns for the function, as its own epilogue at 0x3C4533 does: pop
// ebx, ebp, edi, esi; ret 8.
__declspec(naked) void d3d_fence_event_wait() {
    __asm {
        push edi
        push dword ptr [ebp]
        push esi
        call wait_fence_or_event
        add esp, 12
        pop ebx
        pop ebp
        pop edi
        pop esi
        ret 8
    }
}

// D3D's wait for a near fence (Italy 0x3C44FD) spins on the fence word until the GPU passes it. On the Xbox the GPU
// passes it in microseconds; here the render thread writes it once it has drawn that far (mc3port, the same D3D: half
// of the game's core in that loop at 60 fps, 1 Dec 2026). The wait now spins for 200 us, then sleeps on the word,
// which the render thread wakes when it writes a fence (nv2a.cpp, kBackEndWriteSemaphoreRelease); 1 ms at most per
// sleep, should a wake be missed.
uint32_t g_near_fence_return = 0;  // the loop's epilogue in this build (Italy 0x3C4511): pop ebx, ebp, edi, esi; ret 8

void __stdcall wait_near_fence(uint32_t device, uint32_t fence) {
    const uint32_t issued = *reinterpret_cast<volatile uint32_t*>(device + 0x2C);
    auto* done = reinterpret_cast<volatile uint32_t*>(*reinterpret_cast<volatile uint32_t*>(device + 0x30));
    const auto passed = [&](uint32_t value) {
        return static_cast<int32_t>(issued - fence) >= static_cast<int32_t>(issued - value);
    };
    static const LONGLONG spin_ticks = [] {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        return frequency.QuadPart / 5000;  // 200 us
    }();
    LARGE_INTEGER start, now;
    QueryPerformanceCounter(&start);
    for (;;) {
        const uint32_t value = *done;
        if (passed(value)) return;
        QueryPerformanceCounter(&now);
        if (now.QuadPart - start.QuadPart < spin_ticks) {
            _mm_pause();
            continue;
        }
        uint32_t seen = value;
        WaitOnAddress(const_cast<uint32_t*>(done), &seen, sizeof(seen), 1);
    }
}

// Replaces "mov edx,[esi+30h]; mov esi,[esi+2Ch]" at 0x3C44FD (esi = device, edi = fence) and the loop after it.
__declspec(naked) void d3d_near_fence_wait() {
    __asm {
        push edi
        push esi
        call wait_near_fence
        jmp dword ptr [g_near_fence_return]
    }
}

const JumpPatch kJumpPatches[] = {
    {"D3D fence wait, near: sleeps", 0x003C44FD, {0x8B, 0x56, 0x30, 0x8B, 0x76, 0x2C},
     reinterpret_cast<const void*>(&d3d_near_fence_wait)},
    {"D3D fence wait, the event", 0x003C451E, {0x81, 0xC6, 0xCC, 0x1D, 0x00, 0x00},
     reinterpret_cast<const void*>(&d3d_fence_event_wait)},
    {"D3D kick-off", 0x003C4217, {0x8B, 0x88, 0x10, 0x04, 0x10}, reinterpret_cast<const void*>(&kick_off_without_trap)},
    {"D3D read of GET", 0x003C4090, {0x8B, 0x81, 0x20, 0x1C, 0x00}, reinterpret_cast<const void*>(&read_get_without_trap)},
    {"XAPI QueryPerformanceCounter", 0x003907CC, {0x8B, 0x4C, 0x24, 0x04, 0x0F},
     reinterpret_cast<const void*>(&query_performance_counter)},
    {"D3D rdtsc", 0x003C72A0, {0x0F, 0x31, 0xC3, 0xCC, 0xCC}, reinterpret_cast<const void*>(&rdtsc_function)},
};

// --- camera ---
//
// The camera's update (World 0x16A9F0, sick-xport INDIRIZZI-XBE.md) keeps the camera the player turned while the camera
// stick is out of its dead zone; once it is back, the game's own cameras take over again (behind Spider-Man while he
// swings or runs). With the mouse the stick is back at rest between two movements, so the camera kept swinging back
// against the hand. While the mouse turned the camera lately (input_hle.cpp) the choice of the camera sees the stick as
// moved. Only the choice: the flag itself [C+0xA5C] stays the stick's, because the free camera brings its distance
// back to the usual one (World 0x161131) only while the stick is at rest; a held flag left it close to Spider-Man.
uint8_t g_mouse_holds_camera = 0;

// Replaces "mov al,[esi+0A5Ch]" (6 bytes; read for the choice, followed by "test al,al; je <the game's cameras>") by a
// call to this and a nop.
__declspec(naked) void camera_stick_moved() {
    __asm {
        mov al, byte ptr [esi + 0A5Ch]
        or al, g_mouse_holds_camera
        ret
    }
}

const JumpPatch kCallPatches[] = {
    {"game clock", 0x0034E96C, {0x0F, 0x31, 0x89, 0x44, 0x24, 0x0C}, reinterpret_cast<const void*>(&game_clock_read)},
    {"camera stick moved", 0x0016AAF6, {0x8A, 0x86, 0x5C, 0x0A, 0x00, 0x00},
     reinterpret_cast<const void*>(&camera_stick_moved)},
};

struct Patch {
    const char* name;
    uint32_t address;
    std::vector<uint8_t> original;  // checked before patching
    std::vector<uint8_t> replacement;
};

constexpr uint32_t kLoaderSleep = 0x0038DC79;

// XAPI input functions (XPP library, XDK 5849), found from the game's call sequence:
//   XInitDevices(0, 0); while (XGetDeviceEnumerationStatus() == BUSY); XGetDevices(XDEVICE_TYPE_GAMEPAD); ...
// XInitDevices would start the USB host controller driver; instead nothing is enumerated here, and the controllers
// come from the host through the redirected XGetDevices/XInputOpen/XInputGetState (input_hle.cpp).
const Patch kPatches[] = {
    {"XInitDevices", 0x00444657, {0x55, 0x8D, 0x6C, 0x24, 0x90}, {0xC2, 0x08, 0x00}},       // ret 8
    // D3D's LockRect with D3DLOCK_TILED returns the surface through the 0xF0000000 alias of RAM (the tiled view). The port
    // has no such alias, and the pointer it gives for the same surface at 0x80000000 holds the same bytes.
    {"D3D LockRect tiled alias", 0x003C5338, {0x81, 0xC9, 0x00, 0x00, 0x00, 0xF0}, {0x90, 0x90, 0x90, 0x90, 0x90, 0x90}},
    // D3D's wait for a fence compares "handed to the GPU minus fence" with "handed minus done" unsigned, the first
    // read once. When another thread hands more work and the GPU passes the first reading meanwhile, "done" is past
    // "handed", the difference wraps and the last loop spins forever: on the Xbox the window is microseconds, with fast
    // frames it froze Midnight Club 3 (same library). Signed: jge and jl instead of jae and jb.
    {"D3D fence wait, first check", 0x003C43EC, {0x3B, 0xCA, 0x0F, 0x83, 0x1F, 0x01, 0x00, 0x00}, {0x3B, 0xCA, 0x0F, 0x8D}},
    {"D3D fence wait, loop", 0x003C450D, {0x3B, 0xC7, 0x72, 0xF6}, {0x3B, 0xC7, 0x7C}},
    // D3D's vertical blank work retires a queued flip only when its count of blanks equals the flip's target (cmp
    // count, target; jne). The count moves on the game's own poll of the interrupt registers as well as on the
    // interrupt, two threads here where the Xbox had one, so a blank can be counted twice and skip the target: the flip
    // then waits for the count to come round. Retire at or past the target (jl: not yet while count < target).
    {"D3D flip retirement at or past the target", 0x003C7414, {0x75, 0x7F, 0xC7, 0x01, 0x00, 0x00}, {0x7C, 0x7F}},
    // The game's loader thread (0x38DC30) sleeps 30 ms after every piece of work it does: one 128 KB read of
    // AMALGA_XB.PAK at start (151 of them, black screen meanwhile) and the city's streaming later. With the game on
    // one core it also waits for the main thread every round, so the start took 7 to 11 s. Sleep(1) instead:
    // "push 1Eh; call Sleep" becomes "push 1".
    {"loader thread sleep", kLoaderSleep, {0x6A, 0x1E, 0xE8}, {0x6A, 0x01}},
    // The objects near the camera each frame go into one of two lists (World 0x4F6F0C and 0x4F6F10, swapped every frame)
    // allocated for 750 entries {object, value}, filled with no check of that size (World 0x234355 and 0x241348) and then
    // sorted. With setting draw_distance above 200% more objects fade in than that: at 250% 796 were counted on entering
    // the city, and the entries past the end overwrote the next block of the game's heap, which crashed it soon after
    // (sm2port issue 9). Both lists hold 4096 entries: the size allocated, the count each is cleared to, and the count
    // the game compares the two lists over.
    {"near objects list size, first", 0x00233DDE, {0x68, 0x74, 0x17, 0x00, 0x00}, {0x68, 0x04, 0x80, 0x00, 0x00}},
    {"near objects list clear, first", 0x00233DF2, {0xBA, 0xEE, 0x02, 0x00, 0x00}, {0xBA, 0x00, 0x10, 0x00, 0x00}},
    {"near objects list size, second", 0x00233E15, {0x68, 0x74, 0x17, 0x00, 0x00}, {0x68, 0x04, 0x80, 0x00, 0x00}},
    {"near objects list clear, second", 0x00233E29, {0xBA, 0xEE, 0x02, 0x00, 0x00}, {0xBA, 0x00, 0x10, 0x00, 0x00}},
    {"near objects lists compared", 0x0023410D, {0x81, 0xFF, 0xEE, 0x02, 0x00, 0x00}, {0x81, 0xFF, 0x00, 0x10, 0x00, 0x00}},
};

// Setting camera_modern. With the game's options as a new game sets them, the right stick turns the camera the way of
// its time: up looks down, right turns the view to the left (screenshots, 1 Dec 2026). The camera's turn from the stick
// (World 0x16AE89 and 0x16AEE3) flips each axis when its option is on ([C+0x92C] left-right, [C+0x92D] up-down, copied
// from the save's OPT_INVERT_CAMERA_LR and _UD): "test al,al" becomes "cmp al,1", so the axes flip when the option is
// off. Today's way by default, and the game's two Invert options in its menu now give the old one. The mouse moves
// the stick, so it follows. Nothing is written to the save.
const Patch kModernCamera[] = {
    {"camera left-right the modern way", 0x0016AB89, {0x8A, 0x86, 0x2C, 0x09, 0x00, 0x00, 0x84, 0xC0},
     {0x8A, 0x86, 0x2C, 0x09, 0x00, 0x00, 0x3C, 0x01}},
    {"camera up-down the modern way", 0x0016ABE3, {0x8A, 0x86, 0x2D, 0x09, 0x00, 0x00, 0x84, 0xC0},
     {0x8A, 0x86, 0x2D, 0x09, 0x00, 0x00, 0x3C, 0x01}},
};

// The address where the patch's original bytes are in this build; 0 if they are not there.
uint32_t find_address(const Xbe& xbe, uint32_t address, const std::vector<uint8_t>& original) {
    const uint32_t candidate = build_address(xbe, address);
    if (candidate && std::memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(candidate)), original.data(),
                                 original.size()) == 0)
        return candidate;
    return 0;
}

// Code with no address in it, wherever this build has it: the Europe (Fr,De,Es) one has much of its code elsewhere
// (build_address). 0 if it is not in .text, or there more than once.
uint32_t find_in_text(const Xbe& xbe, const std::vector<uint8_t>& code) {
    for (const XbeSection& section : xbe.sections()) {
        if (section.name != ".text") continue;
        const auto* begin = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(section.virtual_address));
        const uint8_t* found = find_only(begin, begin + std::min(section.raw_size, section.virtual_size), code);
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(found));
    }
    return 0;
}

// The game's clock: seconds of the day, an int the sky and the scripts' game_clock_timer follow. Its address (in the
// uninitialised data, so there are no bytes to check there) comes from the tick that advances it:
//   mov eax,[clock]; inc eax; xor edx,edx; mov ecx,60; mov [clock],eax
volatile uint32_t* g_clock = nullptr;

// Setting time_of_day writes the fixed hour into the clock every frame. The clock is also the scripts'
// game_clock_timer, which missions time themselves on: when a mission set its own hour (the scripts' two "set the
// time" functions) and the port wrote the fixed hour back, its timer ran out at once, and the final fight with Doc
// Ock went back to the flight to the warehouse (reported on 0.1.6). So once a script sets the time, the clock is the
// game's until a save is loaded (the load puts the clock back from the save: the fixed hour is taken again there) or
// the setting changes. Both script functions are done here, as the game does them, with that mark.
std::atomic<bool> g_clock_left_to_game{false};
// The game's time when the fixed hour took the clock: put back when the setting goes back to the game's clock, so the
// game goes on from its own hour instead of the fixed one.
std::atomic<bool> g_clock_held{false};
uint32_t g_clock_before = 0;
float g_clock_setting = -1;

void leave_clock_to_game(const char* how) {
    if (!g_clock_left_to_game.exchange(true)) {
        log_line("HLE: a script %s the time (%02u:%02u): the clock is the game's until a save is loaded", how,
                 *g_clock / 3600 % 24, *g_clock / 60 % 60);
    }
}

void __cdecl script_set_time(int hour, int minute) {  // World 0x2A8180
    *g_clock = static_cast<uint32_t>((hour * 60 + minute) * 60);
    leave_clock_to_game("set");
}

void __cdecl script_advance_time(int hour, int minute) {  // World 0x2A81C0: forward to hour:minute, within a day
    const uint32_t clock = *g_clock;
    int minutes = hour * 60 - static_cast<int>(clock / 60) % 1440 + minute;
    if (minutes < 0) minutes += 1440;
    *g_clock = clock + static_cast<uint32_t>(minutes * 60);
    leave_clock_to_game("moved");
}

void __cdecl save_loaded_clock(uint32_t value) {
    *g_clock = value;
    g_clock_left_to_game = false;
    g_clock_held = false;  // the save's time is the game's own: taken again from here
}

// World 0x2B8129, in the load of a save: "mov [clock],eax" (5 bytes) becomes a call here.
__declspec(naked) void save_loads_clock() {
    __asm {
        push eax
        push ecx
        push edx
        push eax
        call save_loaded_clock
        add esp, 4
        pop edx
        pop ecx
        pop eax
        ret
    }
}

void patch_clock_writers(const Xbe& xbe) {
    const auto clock = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_clock));
    const auto with_clock = [&](std::vector<uint8_t> bytes, size_t at) {
        std::memcpy(&bytes[at], &clock, 4);
        return bytes;
    };
    struct Site {
        const char* name;
        uint32_t address;  // Italy
        std::vector<uint8_t> original;
        const void* target;
        uint8_t opcode;  // E9 jmp (a whole function) or E8 call (one instruction)
    };
    const Site sites[] = {
        {"scripts' set time", 0x002A7E80,
         with_clock({0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x08, 0x6B, 0xC0, 0x3C, 0x03, 0xC1, 0x6B, 0xC0, 0x3C, 0xA3,
                     0, 0, 0, 0, 0xC3}, 17),
         reinterpret_cast<const void*>(&script_set_time), 0xE9},
        {"scripts' move time", 0x002A7EC0,
         with_clock({0xB8, 0x89, 0x88, 0x88, 0x88, 0xF7, 0x25, 0, 0, 0, 0, 0x8B, 0xC2, 0xC1, 0xE8, 0x05, 0x99, 0xB9, 0xA0,
                     0x05, 0x00, 0x00}, 7),
         reinterpret_cast<const void*>(&script_advance_time), 0xE9},
        {"save's clock", 0x002B7E29, with_clock({0xA3, 0, 0, 0, 0, 0x5E}, 1), reinterpret_cast<const void*>(&save_loads_clock),
         0xE8},
    };
    for (const Site& site : sites) {
        const uint32_t address = find_address(xbe, site.address, site.original);
        if (!address) {
            log_line("HLE: %s at %08X does not match this XBE, not redirected", site.name, site.address);
            continue;
        }
        auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
        code[0] = site.opcode;
        const uint32_t relative = address_of(site.target) - (address + 5);
        std::memcpy(code + 1, &relative, sizeof(relative));
        log_line("HLE: %s at %08X redirected", site.name, address);
    }
}

volatile uint32_t* find_clock(const Xbe& xbe) {
    const uint32_t address = build_address(xbe, 0x002CE4F8);
    if (!address) return nullptr;
    const auto* code = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(address));
    static const uint8_t kMiddle[] = {0x40, 0x33, 0xD2, 0xB9, 0x3C, 0x00, 0x00, 0x00, 0xA3};
    uint32_t read = 0, written = 0;
    std::memcpy(&read, code + 1, 4);
    std::memcpy(&written, code + 14, 4);
    if (code[0] != 0xA1 || std::memcmp(code + 5, kMiddle, sizeof(kMiddle)) != 0 || read != written) return nullptr;
    return reinterpret_cast<volatile uint32_t*>(static_cast<uintptr_t>(read));
}

// The world steps by the average of the last 15 passes, so what a stall took is handed out over the 15 after it. One just
// before a scene's sound started (its first read from a slow disc, shaders being made) was handed out in the scene: the
// picture ran ahead of the sound by as much until the end (300 ms put there: 320 ms measured on the frames). So the call
// that steps the world first drops what is left of it when a scene's sound starts.
constexpr uint32_t kWorldStepCall = 0x0027D396;
constexpr uint32_t kWorldSteps = 0x004B2878;     // 15 floats, 0.033 each at first
WorldSteps* g_world_steps = nullptr;
using StepWorld = void(__fastcall*)(void* world, void* edx, float seconds);
StepWorld g_step_world = nullptr;
std::chrono::steady_clock::time_point g_scene_sound;
uint32_t g_scene_sound_passes = 0;  // still to look at: the pass under way (timed before the sound) and the next (partly)

void __fastcall step_world(void* world, void* edx, float seconds) {
    if (g_scene_sound_passes) {
        --g_scene_sound_passes;
        seconds = forget_stalls(*g_world_steps, std::chrono::duration<float>(std::chrono::steady_clock::now() - g_scene_sound).count());
    }
    g_step_world(world, edx, seconds);
}

void patch_world_step(const Xbe& xbe) {
    const uint32_t call = find_address(xbe, kWorldStepCall, {0xE8, 0x95, 0xB6, 0xFF, 0xFF});
    std::vector<uint8_t> first;
    for (int i = 0; i < 15; ++i) first.insert(first.end(), {0x02, 0x2B, 0x07, 0x3D});  // 0.033
    const uint32_t steps = find_address(xbe, kWorldSteps, first);
    if (!call || !steps) {
        log_line("HLE: the world's step does not match this XBE, a scene's picture may run ahead of its sound");
        return;
    }
    g_world_steps = reinterpret_cast<WorldSteps*>(static_cast<uintptr_t>(steps));
    g_step_world = reinterpret_cast<StepWorld>(static_cast<uintptr_t>(call + 5 + 0xFFFFB695));
    const uint32_t relative = address_of(reinterpret_cast<const void*>(&step_world)) - (call + 5);
    std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(call + 1)), &relative, sizeof(relative));
    log_line("HLE: the world's step at %08X redirected", call);
}

// The 3D view's field of view: the game turns its value (1 = 90 degrees, changed by the camera as it goes) into degrees
// with a constant (89.9999) right before setting the perspective, in two places: mulss xmm0,[constant]. Both read this
// copy instead, scaled by setting field_of_view (percent; 100 = like the game).
constexpr uint32_t kFieldOfViewSites[] = {0x00261AAE, 0x0026BEA0};
float g_fov_constant = 0;
volatile float g_fov_degrees = 0;

void update_view_culling();

void scale_field_of_view() {
    if (g_fov_constant) g_fov_degrees = g_fov_constant * std::clamp(setting("field_of_view"), 50.0f, 150.0f) / 100;
    update_view_culling();
}

// Setting motion_blur 0: the game's full-screen motion blur (World 0x25BD10, its strength set by the scripts and by
// Spider-Man's moves, attacks among them) starts by asking its developer option DISABLE_FULLSCREEN_BLUR (flag 86 of the
// options read from game.ini, never set on a retail disc) and leaves when it is on. The jump taken then, jnz, becomes
// an unconditional jmp while the setting is 0: "0F 85 rel32" and "90 E9 rel32" end at the same place, and the two bytes
// changed are aligned, so the game's thread sees one or the other. Found in WebBug2's notes (the flag and the function).
constexpr uint32_t kMotionBlurOption = 0x0025BA1F;  // push 56h; call option; test al,al; jnz the end
uint8_t* g_motion_blur_jump = nullptr;

void apply_motion_blur() {
    if (!g_motion_blur_jump) return;
    const bool off = setting("motion_blur") == 0;
    if ((g_motion_blur_jump[0] == 0x90) == off) return;
    *reinterpret_cast<volatile uint16_t*>(g_motion_blur_jump) = off ? 0xE990 : 0x850F;
    log_line("HLE: the game's full-screen motion blur %s", off ? "off" : "on, as the game's");
}

void patch_motion_blur(const Xbe& xbe) {
    if (const uint32_t address = find_address(xbe, kMotionBlurOption, {0x6A, 0x56, 0xE8, 0x2A, 0x8F, 0x04, 0x00, 0x84, 0xC0, 0x0F, 0x85})) {
        g_motion_blur_jump = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address) + 9);
        apply_motion_blur();
    } else {
        log_line("HLE: motion blur option at %08X does not match this XBE, the blur stays on", kMotionBlurOption);
    }
}

void patch_field_of_view(const Xbe& xbe) {
    for (const uint32_t site : kFieldOfViewSites) {
        const uint32_t address = build_address(xbe, site);
        auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
        static const uint8_t kMulss[] = {0xF3, 0x0F, 0x59, 0x05};
        uint32_t constant = 0;
        if (address) std::memcpy(&constant, code + 4, 4);
        const auto* value = reinterpret_cast<const float*>(static_cast<uintptr_t>(constant));
        if (!address || std::memcmp(code, kMulss, sizeof(kMulss)) != 0 || !constant || *value < 89 || *value > 91) {
            log_line("HLE: field of view at %08X does not match this XBE, not patched", site);
            continue;
        }
        g_fov_constant = *value;
        const uint32_t ours = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_fov_degrees));
        std::memcpy(code + 4, &ours, 4);
        log_line("HLE: field of view at %08X reads the port's copy", address);
    }
    scale_field_of_view();
}

// The game registers its video modes by a mask of bits (World 0x34EFB0): 1 = NTSC 4:3, 2 = PAL 4:3, 4 = NTSC 16:9,
// 8 = PAL 16:9, 10h = 480p... and asks for 13h, no 16:9 one (World 0x28E0D3). On a PAL console, as the port says it is,
// it takes the last PAL mode of the list (World 0x34F6C0), so its camera stayed 4:3 and the port showed that picture
// stretched to 16:9 (issue 13). With widescreen on the PAL 16:9 mode is registered too: the same 640x576 picture, with
// the camera's shape 16/9 (World 0x344A1C).
constexpr uint32_t kVideoModesMask = 0x0028DDD3;  // World 0x28E0D3: push 13h; call 34EFB0h

void patch_video_modes(const Xbe& xbe) {
    if (setting_at_start("widescreen") == 0) return;
    const uint32_t address = find_address(xbe, kVideoModesMask, {0x6A, 0x13, 0xE8, 0xD6, 0x0E, 0x0C, 0x00});
    if (!address) {
        log_line("HLE: video modes at %08X do not match this XBE, the game's camera stays 4:3", kVideoModesMask);
        return;
    }
    reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address))[1] = 0x1B;
    log_line("HLE: video modes at %08X: PAL 16:9 registered too", address);
}

// Setting widescreen 2: the camera's shape in the game's widescreen mode, 16/9, read once (World 0x344A20) into the
// camera; its perspective keeps the vertical angle, so the screen's wider shape (renderer_aspect) widens the view to
// the sides.
constexpr uint32_t kWideShape = 0x0048D970;  // 16/9: 39 8E E3 3F
bool g_wide_shape = false;

void patch_wide_shape(const Xbe& xbe) {
    const float shape = renderer_aspect();
    if (shape <= 16.0f / 9.0f + 0.01f) return;
    const uint32_t address = find_address(xbe, kWideShape, {0x39, 0x8E, 0xE3, 0x3F});
    if (!address) {
        log_line("HLE: widescreen shape at %08X does not match this XBE, not changed", kWideShape);
        return;
    }
    std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(address)), &shape, sizeof(shape));
    g_wide_shape = true;
    log_line("HLE: widescreen shape at %08X set to %.3f", address, shape);
}

// --- the view's shape and what the game culls ---
//
// The game's field of view (World 0x4B2B64, 1 = 90 degrees, changed by the camera as it goes) is the HORIZONTAL angle
// of a 4:3 picture. The perspective (World 0x343A85) keeps it and takes the vertical angle from the camera's shape
// ([render state + 0x20C], 4/3, or 16/9 in the widescreen mode, World 0x344A1C):
//   vertical = 2 atan(tan(horizontal / 2) / shape)
// so the game's 16:9 shows the width of its 4:3 picture with less above and below ("Vert-"), which looks like a 4:3
// picture stretched. Setting wide_view: the vertical angle of 4:3 instead (fdiv [shape] reads 4/3), and the shape
// widens the view to the sides, as games made for 16:9 do.
//
// What the game draws is chosen against planes made from the same variable, also for 90 degrees across and the shape
// of 4:3, whatever the screen and the port's field of view (World 0x261940 and 0x26BF20): with field_of_view above
// 100 or a wider view, objects near the sides were left out of a picture that shows them. Those planes read the
// port's values, updated every frame from the game's angle of the moment:
// - the angle that makes the side planes, fov times pi/4 in the game (World 0x261952, 0x26C010): the real half angle
//   across, from the field of view and the shape, over fov;
// - the one for the top and bottom planes (World 0x26C0EA, with 0.75 for 4:3 after it): pi/4 times field_of_view;
// - the 4:3 shape of the corners (World 0x261940: x sin, y 0.75 sin, z cos; 0x2619EB and 0x261A58): vertical over
//   horizontal of the real view.
// A little wider than the picture (kCullMargin), as the angle can change between this frame's update and the planes.
// The renderer then leaves out each mesh past six planes of its own (World 0x343AC0, tested at 0x347DC0), made for half
// the horizontal angle of 4:3: with the view widened to the sides, what stood whole between 45 and 53 degrees was
// missing from a 16:9 picture (sm2port issue 13). They take the angle from the perspective made just before instead.
constexpr uint32_t kProjectionShapeDivide = 0x003437A6;  // World 0x343AA6: fdiv dword ptr [eax+1CCh]
constexpr uint32_t kRendererPlanes = 0x003437C0;         // World 0x343AC0: the half angle, fov times pi/360
constexpr uint32_t kHalfDegree = 0x004778C8;             // World 0x477BA8: pi/360
constexpr uint32_t kCullSidesFirst = 0x00261652;         // World 0x261952: fmul dword ptr [pi/4]
constexpr uint32_t kCullSidesSecond = 0x0026BD10;        // World 0x26C010: fmul dword ptr [pi/4]
constexpr uint32_t kCullTopBottom = 0x0026BDEA;          // World 0x26C0EA: fmul dword ptr [pi/4]
constexpr uint32_t kCullCornerUp = 0x002616EB;           // World 0x2619EB: mulss xmm2, dword ptr [0.75]
constexpr uint32_t kCullCornerDown = 0x00261758;         // World 0x261A58: mulss xmm2, dword ptr [-0.75]
constexpr uint32_t kQuarterPi = 0x004778C4;              // World 0x477BA4
constexpr uint32_t kThreeQuarters = 0x00475988;          // World 0x475C68
constexpr uint32_t kMinusThreeQuarters = 0x00453888;     // World 0x453B68
constexpr uint32_t kGameFieldOfView = 0x004B28C4;        // World 0x4B2B64
constexpr uint32_t kCameraShape = 0x00344707;            // World 0x344A07: mov eax,[video mode]; mov cl,[eax+0Dh]
constexpr float kCullMargin = 1.03f;
constexpr float kQuarterPiValue = 0.78539753f;           // the game's own

const float g_four_thirds = 4.0f / 3.0f;
bool g_wide_view = false;
bool g_culling_patched = false;
volatile float g_cull_sides = kQuarterPiValue;
volatile float g_cull_top_bottom = kQuarterPiValue;
volatile float g_cull_corner_up = 0.75f;
volatile float g_cull_corner_down = -0.75f;
const volatile float* g_game_fov = nullptr;
const uint8_t* const volatile* g_video_mode = nullptr;

// The missions' markers and the other pieces placed over the world are projected apart, by a lens the game makes for
// 90 degrees and 4:3 whatever the picture is (World 0x26BFE0: angle = fov times pi/2, then 0.75 pushed as height over
// width, for World 0x2861E0): with a wider view, or field_of_view above 100, they were drawn away from their place.
// One out of the picture stays, with an arrow, at 37.8 degrees from the middle, 0.776 of the way to the side of a 4:3
// picture: the same share of the real one. While the scene is drawn the angle is half the perspective's degrees times
// 0.84 in radians (World 0x1FE228), otherwise a constant (World 0x1FE232).
constexpr uint32_t kMarkerLens = 0x0026BCE0;  // World 0x26BFE0: mulss xmm0,[pi/2]; push edx; push eax; push 0.75
constexpr uint32_t kMarkerEdge = 0x001FDF32;  // World 0x1FE232: movss xmm0,[0.65973 radians]
constexpr uint32_t kMarkerEdgePerDegree = 0x001FDF28;  // World 0x1FE228: mulss xmm0,[0.0146608]
constexpr float kMarkerEdgeValue = 0.65973389f;
constexpr float kMarkerEdgePerDegreeValue = 0.014660765f;
volatile float g_marker_angle = 2 * kQuarterPiValue;
volatile float g_marker_edge = kMarkerEdgeValue;
volatile float g_marker_edge_per_degree = kMarkerEdgePerDegreeValue;
float* g_marker_shape = nullptr;  // the 0.75 in the game's code

void update_view_culling() {
    if (!g_culling_patched) return;
    const float scale = std::clamp(setting("field_of_view"), 50.0f, 150.0f) / 100;
    // The camera's shape as the game sets it (World 0x344A07): from the chosen video mode's wide flag. Not from the
    // camera's own copy ([World 0x50BDF0] + 0x20C): that pointer is null while the game reads the controllers, when this
    // runs, and the planes stayed those of 4:3 whatever the picture was.
    const bool wide = g_video_mode && *g_video_mode && (*g_video_mode)[0x0D];
    const float shape = !wide ? 4.0f / 3.0f : g_wide_shape ? renderer_aspect() : 16.0f / 9.0f;
    float fov = g_game_fov ? *g_game_fov : 1.0f;
    if (!(fov > 0.05f && fov < 3)) fov = 1;
    // tan of the half angles of the picture: across from the game's angle (with the port's field of view), and the
    // shape. With wide_view the height is the 4:3 one and the width the shape's; without, the width is the 4:3 one.
    const float half = std::min(fov * scale * kQuarterPiValue, 1.5f);
    const float across = g_wide_view ? std::tan(half) * 0.75f * shape : std::tan(half);
    const float up = across / shape;
    const float side_angle = std::min(std::atan(across) * kCullMargin, 1.55f);
    g_cull_sides = side_angle / fov;
    g_cull_top_bottom = std::min(std::atan(up / 0.75f) * kCullMargin, 1.55f) / fov;
    g_cull_corner_up = up / across;
    g_cull_corner_down = -up / across;
    if (g_marker_shape) {
        g_marker_angle = 2 * std::atan(across) / fov;
        const float edge = std::atan(std::tan(kMarkerEdgeValue) * across);
        g_marker_edge = edge;
        g_marker_edge_per_degree = edge / (45 * fov * scale);
        const float height = up / across;
        if (*g_marker_shape != height) *g_marker_shape = height;
    }
}

void patch_marker_lens(const Xbe& xbe) {
    // An instruction on xmm0 that reads the game's constant, whose value is checked: reads the port's copy instead.
    const auto redirect = [&](uint32_t site, uint8_t operation, float value, const volatile float* ours) {
        const uint32_t address = build_address(xbe, site);
        auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
        const uint8_t start[] = {0xF3, 0x0F, operation, 0x05};
        uint32_t constant = 0;
        if (address && std::memcmp(code, start, sizeof(start)) == 0) std::memcpy(&constant, code + 4, 4);
        if (!constant || std::abs(*reinterpret_cast<const float*>(static_cast<uintptr_t>(constant)) - value) > 0.001f) {
            log_line("HLE: markers at %08X do not match this XBE, not changed", site);
            return static_cast<uint8_t*>(nullptr);
        }
        const uint32_t copy = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ours));
        std::memcpy(code + 4, &copy, 4);
        return code;
    };
    static const uint8_t kPush[] = {0x52, 0x50, 0x68, 0x00, 0x00, 0x40, 0x3F};
    const uint32_t shape = find_address(xbe, kMarkerLens + 8, std::vector<uint8_t>(std::begin(kPush), std::end(kPush)));
    if (!shape || !redirect(kMarkerLens, 0x59, 2 * kQuarterPiValue, &g_marker_angle)) return;
    g_marker_shape = reinterpret_cast<float*>(static_cast<uintptr_t>(shape) + 3);
    redirect(kMarkerEdge, 0x10, kMarkerEdgeValue, &g_marker_edge);
    redirect(kMarkerEdgePerDegree, 0x59, kMarkerEdgePerDegreeValue, &g_marker_edge_per_degree);
    log_line("HLE: the markers over the world follow the view");
}

// movss xmm0,[eax+210h]; mulss xmm0,[pi/360]; movss [esp+0Ch],xmm0; fld [esp+0Ch], where eax is the render state and its
// perspective, at +40h, has just been made: the half angle is atan(1 / perspective[0][0]), the same as the game's when
// the view is not widened.
void patch_renderer_planes(const Xbe& xbe) {
    std::vector<uint8_t> original = {0xF3, 0x0F, 0x10, 0x80, 0x10, 0x02, 0x00, 0x00, 0xF3, 0x0F, 0x59, 0x05, 0,
                                     0,    0,    0,    0xF3, 0x0F, 0x11, 0x44, 0x24, 0x0C, 0xD9, 0x44, 0x24, 0x0C};
    const uint32_t constant = build_address(xbe, kHalfDegree);
    std::memcpy(&original[12], &constant, 4);
    const uint32_t address = find_address(xbe, kRendererPlanes, original);
    if (!address) {
        log_line("HLE: renderer's planes at %08X do not match this XBE, objects near the sides may be left out",
                 kRendererPlanes);
        return;
    }
    // fld1; fld dword ptr [eax+40h]; fpatan; fst dword ptr [esp+0Ch]
    static const uint8_t kFromPerspective[] = {0xD9, 0xE8, 0xD9, 0x40, 0x40, 0xD9, 0xF3, 0xD9, 0x54, 0x24, 0x0C};
    auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
    std::memset(code, 0x90, original.size());
    std::memcpy(code, kFromPerspective, sizeof(kFromPerspective));
    log_line("HLE: renderer's planes at %08X follow the perspective", address);
}

void patch_view(const Xbe& xbe) {
    const auto operand = [](const volatile float* value) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(value));
    };
    const auto with_address = [](std::vector<uint8_t> bytes, uint32_t address) {
        std::memcpy(&bytes[bytes.size() - 4], &address, 4);
        return bytes;
    };
    // The operand (the last 4 bytes of the instruction) of each site, once its bytes are checked.
    const auto redirect = [&](const char* name, uint32_t site, const std::vector<uint8_t>& original, uint32_t value) {
        const uint32_t address = find_address(xbe, site, original);
        if (!address) {
            log_line("HLE: %s at %08X does not match this XBE, not changed", name, site);
            return false;
        }
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(address) + original.size() - 4), &value, 4);
        return true;
    };

    g_wide_view = setting_at_start("widescreen") != 0 && setting_at_start("wide_view") != 0;
    if (g_wide_view) {
        // fdiv dword ptr [eax+1CCh] (D8 B0) becomes fdiv dword ptr [4/3] (D8 35), the same 6 bytes.
        const uint32_t address = find_address(xbe, kProjectionShapeDivide, {0xD8, 0xB0, 0xCC, 0x01, 0x00, 0x00});
        if (address) {
            auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
            const uint32_t value = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_four_thirds));
            code[1] = 0x35;
            std::memcpy(code + 2, &value, 4);
            log_line("HLE: perspective at %08X keeps the 4:3 height, the screen's shape widens the view", address);
            patch_renderer_planes(xbe);
        } else {
            g_wide_view = false;
            log_line("HLE: perspective at %08X does not match this XBE, the view stays the game's", kProjectionShapeDivide);
        }
    }

    const uint32_t quarter_pi = build_address(xbe, kQuarterPi);
    const uint32_t three_quarters = build_address(xbe, kThreeQuarters);
    const uint32_t minus_three_quarters = build_address(xbe, kMinusThreeQuarters);
    const std::vector<uint8_t> fmul = with_address({0xD8, 0x0D, 0, 0, 0, 0}, quarter_pi);
    // All or none: planes of two different shapes would leave holes.
    struct Site { const char* name; uint32_t site; std::vector<uint8_t> original; const volatile float* value; };
    const Site sites[] = {
        {"view culling, sides", kCullSidesFirst, fmul, &g_cull_sides},
        {"view culling, sides (second camera)", kCullSidesSecond, fmul, &g_cull_sides},
        {"view culling, top and bottom (second camera)", kCullTopBottom, fmul, &g_cull_top_bottom},
        {"view culling, upper corners", kCullCornerUp, with_address({0xF3, 0x0F, 0x59, 0x15, 0, 0, 0, 0}, three_quarters),
         &g_cull_corner_up},
        {"view culling, lower corners", kCullCornerDown,
         with_address({0xF3, 0x0F, 0x59, 0x15, 0, 0, 0, 0}, minus_three_quarters), &g_cull_corner_down},
    };
    for (const Site& site : sites) {
        if (!quarter_pi || !find_address(xbe, site.site, site.original)) {
            log_line("HLE: %s at %08X does not match this XBE, culling stays the game's", site.name, site.site);
            return;
        }
    }
    for (const Site& site : sites) redirect(site.name, site.site, site.original, operand(site.value));
    g_game_fov = reinterpret_cast<const volatile float*>(static_cast<uintptr_t>(build_address(xbe, kGameFieldOfView)));
    if (const uint32_t address = build_address(xbe, kCameraShape)) {
        const auto* code = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(address));
        static const uint8_t kFlag[] = {0x8A, 0x48, 0x0D};
        uint32_t mode = 0;
        std::memcpy(&mode, code + 1, 4);
        if (code[0] == 0xA1 && std::memcmp(code + 5, kFlag, sizeof(kFlag)) == 0) {
            g_video_mode = reinterpret_cast<const uint8_t* const volatile*>(static_cast<uintptr_t>(mode));
        } else {
            log_line("HLE: camera's shape at %08X does not match this XBE, culling stays that of 4:3", kCameraShape);
        }
    }
    g_culling_patched = true;
    patch_marker_lens(xbe);
    update_view_culling();
    log_line("HLE: view culling follows the field of view and the picture's shape");
}

// The game leaves out what is hidden behind a building, by up to 14 quads a frame (World 0x25BFE0). A building's upright
// quads are the two diagonals of its plan, not its walls: with the camera on its roof below the top of a parapet or of a
// higher part, or in its courtyard, a diagonal stands in the open air and hid what is in plain sight past it: water towers,
// lamps, trees, cars (sm2port issue 13); so did the flat quad of a higher roof, from a lower one. It came and went as the
// view turned, since the 14 are chosen by the view. The corners of a plan are on the circle around its diagonal, however
// the building is turned: from inside the circle these hide nothing. The game's own mistake, not the wide view's.
constexpr uint32_t kHidingQuadFirst = 0x0025BDDF;   // World 0x25C0DF: call 0x2827B0, the quad's five planes
constexpr uint32_t kHidingQuadSecond = 0x0025BE14;  // World 0x25C114
struct HidingQuad {
    float corner[4][3];
    float plane[5][4];  // hidden = behind all five
};
using HidingPlanes = void(__fastcall*)(HidingQuad* quad, void* edx, const float* camera);
HidingPlanes g_hiding_planes = nullptr;

void __fastcall hiding_planes(HidingQuad* quad, void* edx, const float* camera) {
    g_hiding_planes(quad, edx, camera);
    const auto& a = quad->corner[0];
    const auto& b = quad->corner[2];
    const bool roof_below = a[1] == b[1] && camera[1] >= a[1];  // seen from above, a flat one does hide what is under it
    if (!roof_below && (camera[0] - a[0]) * (camera[0] - b[0]) + (camera[2] - a[2]) * (camera[2] - b[2]) < 0)
        quad->plane[4][3] = 1e9f;  // nothing is behind this one
}

void patch_hiding_quads(const Xbe& xbe) {
    const uint32_t first = find_address(xbe, kHidingQuadFirst, {0xE8, 0xCC, 0x66, 0x02, 0x00});
    const uint32_t second = find_address(xbe, kHidingQuadSecond, {0xE8, 0x97, 0x66, 0x02, 0x00});
    if (!first || !second) {
        log_line("HLE: the buildings that hide do not match this XBE, objects may vanish from a roof");
        return;
    }
    g_hiding_planes = reinterpret_cast<HidingPlanes>(static_cast<uintptr_t>(first + 5 + 0x000266CC));
    for (const uint32_t call : {first, second}) {
        const uint32_t relative = address_of(reinterpret_cast<const void*>(&hiding_planes)) - (call + 5);
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(call + 1)), &relative, sizeof(relative));
    }
    log_line("HLE: a building hides nothing from its own roof");
}

// A building is drawn in full detail up to 220 m from the camera, if it also touches an area on the ground (World
// 0x2216F0): the hull of the camera and of the rays of the picture's corners and middle, each to where it meets the
// ground, at most at a distance (250 m and more, see patch_draw_distance). Between two corners at that distance the hull
// runs straight, and the middle's ray meets the ground early when the view looks down: ahead, the area ended at 71% of the
// distance in 4:3 and at 60% in 16:9. A building across a park was plain in the middle of the picture and got its windows
// and lights back at a side (sm2port issue 13). Points on the arc between those corners are added. The area chooses the
// city's regions, then the buildings in them. In 4:3 the same place shows nothing wrong: the wide view brought it out.
constexpr uint32_t kRegionArea = 0x00236E8A;    // World 0x23718A: add eax, 20h; push ecx; call 0x2216F0
constexpr uint32_t kBuildingArea = 0x00229E45;  // World 0x22A145: add eax, 20h; push edx; call 0x2216F0
struct GroundArea {
    uint32_t count;
    float point[14][2];  // as many as fit in the callers'
};
uint32_t g_ground_area = 0;
void(__cdecl* g_ground_hull)(GroundArea* area) = nullptr;
const float* const* g_view_points = nullptr;  // +0x178: how many, then the camera and the picture's corners

void __cdecl ground_area_round(GroundArea* area, float distance, const float* forward) {
    const float* eye = *g_view_points + 0x17C / 4;
    const float length = std::hypot(forward[0], forward[2]);
    if (length < 0.01f) return;  // straight up or down
    const float ahead[2] = {forward[0] / length, forward[2] / length};
    const auto add = [&](float x, float z) {
        const float size = std::hypot(x, z);
        auto& point = area->point[area->count++];
        point[0] = eye[0] + x / size * distance, point[1] = eye[2] + z / size * distance;
    };
    const uint32_t count = area->count;  // six at most
    for (uint32_t i = 0; i < count; ++i) {
        const float side[2] = {(area->point[i][0] - eye[0]) / distance, (area->point[i][1] - eye[2]) / distance};
        const float along = side[0] * ahead[0] + side[1] * ahead[1];
        if (std::abs(std::hypot(side[0], side[1]) - 1) < 0.001f && std::abs(along) < 0.999f)
            add(side[0] + ahead[0], side[1] + ahead[1]);
    }
    if (area->count == count) return;  // the whole picture meets the ground nearer
    add(ahead[0], ahead[1]);
    g_ground_hull(area);
}

// The game's function takes the forward direction in eax and the ground's height in xmm3.
__declspec(naked) void round_ground_area() {
    __asm {
        push eax
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        mov eax, dword ptr [esp + 8]
        call g_ground_area
        mov eax, dword ptr [esp + 16]  // the game's function has used its first argument as its own
        mov dword ptr [esp], eax
        call ground_area_round
        add esp, 12
        ret
    }
}

void patch_ground_area(const Xbe& xbe) {
    const uint32_t regions = find_address(xbe, kRegionArea, {0x83, 0xC0, 0x20, 0x51, 0xE8, 0x5D, 0xA5, 0xFE, 0xFF});
    const uint32_t buildings = find_address(xbe, kBuildingArea, {0x83, 0xC0, 0x20, 0x52, 0xE8, 0xA2, 0x75, 0xFF, 0xFF});
    const uint32_t area = regions + 9 - 0x00015AA3;
    const auto* code = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(area));
    // mov esi, [view]; add esi, 178h ... push ebx; call hull
    if (!regions || !buildings || code[0x25] != 0x8B || code[0x26] != 0x35 || code[0x2D6] != 0x53 || code[0x2D7] != 0xE8) {
        log_line("HLE: the area in full detail at %08X does not match this XBE, buildings may lose it ahead", kRegionArea);
        return;
    }
    uint32_t view = 0, hull = 0;
    std::memcpy(&view, code + 0x27, 4);
    std::memcpy(&hull, code + 0x2D8, 4);
    g_view_points = reinterpret_cast<const float* const*>(static_cast<uintptr_t>(view));
    g_ground_hull = reinterpret_cast<void(__cdecl*)(GroundArea*)>(static_cast<uintptr_t>(area + 0x2DC + hull));
    g_ground_area = area;
    for (const uint32_t site : {regions, buildings}) {
        const uint32_t relative = address_of(reinterpret_cast<const void*>(&round_ground_area)) - (site + 9);
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(site + 5)), &relative, sizeof(relative));
    }
    log_line("HLE: buildings keep their detail as the view turns");
}

// Setting hero_skin: the hero's costume, by the game's own costume change, the one its missions use (World 0x2F4390:
// the scripts' spidey_change_costume(str), which has the world (World 0x23FBE0) load the costume's pack, PETER_PARKER
// or SPIDEY_UNMASKED in AMALGA_XB.PAK, and give its model to the hero; "spiderman" brings the suit back). Only the
// model changes: the scripts' Peter scenes also take away swinging, crawling and the rest (PUNY_HUMAN and others),
// which is not done here. Called as a script calls it, from hle_frame: a fake script context whose stack holds the
// name. Two seconds of play after a new hero appears, or after the game reads the suit's pack again (a level, a save
// or the end of a mission that changed the costume: the hero is in the suit again, maybe at the same address), and
// at once when the setting changes. A mission that changes the costume itself keeps its own meanwhile.
constexpr uint32_t kChangeCostume = 0x002F4090;  // World 0x2F4390
constexpr uint32_t kReadsHero = 0x0007B41B;      // World 0x7B71B: takes the hero, at +0x1AC of the world
constexpr ULONGLONG kCostumeSettleMs = 2000;
using ScriptCommand = uint8_t(__stdcall*)(void* context, uint32_t unused);
ScriptCommand g_change_costume = nullptr;
const volatile uint32_t* g_hero_world = nullptr;
const volatile uint32_t* g_costume_world = nullptr;
std::atomic<bool> g_changing_costume{false};  // the port's own change runs: its reads of SPIDERMAN are not the game's
std::atomic<bool> g_suit_again{false};

void patch_hero_skin(const Xbe& xbe) {
    static const std::vector<uint8_t> kStart = {0x6A, 0xFF, 0x68};
    // sub esp,0Ch; mov eax,[esp+1Ch]; mov ecx,[eax+104h]; add ecx,-4: the name taken from the script's stack
    static const std::vector<uint8_t> kPop = {0x83, 0xEC, 0x0C, 0x8B, 0x44, 0x24, 0x1C, 0x8B, 0x88,
                                              0x04, 0x01, 0x00, 0x00, 0x83, 0xC1, 0xFC};
    const uint32_t address = find_address(xbe, kChangeCostume, kStart);
    if (!address || !find_address(xbe, kChangeCostume + 0x15, kPop)) {
        log_line("HLE: costume change at %08X does not match this XBE, setting hero_skin does nothing", kChangeCostume);
        return;
    }
    // The two pointers are in the uninitialised data, with no bytes to check there: taken from code that reads them.
    const auto pointer_read = [&](uint32_t site, const std::vector<uint8_t>& before, const std::vector<uint8_t>& after) {
        uint32_t pointer = 0;
        const uint32_t code = find_address(xbe, site, before);
        const auto operand = static_cast<uint32_t>(before.size());
        if (code && find_address(xbe, site + operand + 4, after)) {
            std::memcpy(&pointer, reinterpret_cast<const void*>(static_cast<uintptr_t>(code + operand)), 4);
        }
        return reinterpret_cast<const volatile uint32_t*>(static_cast<uintptr_t>(pointer));
    };
    // mov eax,[world]; mov ecx,[eax+1ACh]; mov edx,[ecx]; call [edx+104h]
    g_hero_world = pointer_read(kReadsHero, {0xA1}, {0x8B, 0x88, 0xAC, 0x01, 0x00, 0x00, 0x8B, 0x11, 0xFF, 0x92, 0x04, 0x01});
    // In the costume change, what it runs on: mov ecx,[pointer]; mov dword ptr [esp+18h],0
    g_costume_world = pointer_read(kChangeCostume + 0x3F, {0x8B, 0x0D}, {0xC7, 0x44, 0x24, 0x18, 0x00, 0x00, 0x00, 0x00});
    if (!g_hero_world || !g_costume_world) {
        log_line("HLE: the hero or the costume change's world not found in this XBE, setting hero_skin does nothing");
        return;
    }
    g_change_costume = reinterpret_cast<ScriptCommand>(static_cast<uintptr_t>(address));
    log_line("HLE: costume change at %08X", address);
}

void apply_hero_skin() {
    // The costume change runs the game's frames while its pack loads, and they come back here.
    static bool changing = false;
    if (!g_change_costume || changing) return;
    // A skin of the player's own (the launcher changes it while the game runs): its textures at once, whatever the hero
    // is doing; its costume below, with the built-in choices.
    static std::string skin_shown;
    static int skin_costume = -1;
    if (const std::string name = setting_text("hero_skin_folder"); name != skin_shown) {
        skin_shown = name;
        const std::optional<HeroSkin> skin = hero_skin(hero_skin_places(), name);
        skin_costume = skin ? skin->costume : -1;
        renderer_replacement_folder(skin ? skin->textures.c_str() : "");
        if (skin) log_line("HLE: hero skin %s on %s", name.c_str(), kHeroCostumes[skin->costume]);
        else log_line("HLE: hero skin %s%s", name.empty() ? "none" : name.c_str(), name.empty() ? "" : " not found");
    }
    static uint32_t hero_seen = 0;
    static ULONGLONG last = 0, played = 0;  // ms; how long the game has run with this hero
    static int worn = 0;  // what the port last gave this hero; a new one starts in the suit
    const uint32_t world = *g_hero_world;
    const uint32_t hero = world ? *reinterpret_cast<const volatile uint32_t*>(static_cast<uintptr_t>(world) + 0x1AC) : 0;
    if (hero != hero_seen || g_suit_again.exchange(false)) hero_seen = hero, played = 0, worn = 0;
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG passed = std::min<ULONGLONG>(now - last, 100);  // a load or a pause between two frames is not play
    last = now;
    if (!hero || !*g_costume_world || game_paused()) return;
    if (played < kCostumeSettleMs) {
        played += passed;
        return;
    }
    const int costume = skin_costume >= 0 ? skin_costume : std::clamp(static_cast<int>(setting("hero_skin")), 0, 2);
    if (costume == worn) return;
    worn = costume;
    // The script context's stack pointer (+0x104) is just past the name, as the script interpreter leaves it.
    alignas(16) static uint8_t context[0x200];
    static uint32_t stack[2];
    stack[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(kHeroCostumes[costume]));
    const auto top = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&stack[1]));
    std::memcpy(context + 0x104, &top, sizeof(top));
    log_line("HLE: hero costume %s", kHeroCostumes[costume]);
    changing = true;
    g_changing_costume = true;
    g_change_costume(context, 0);
    g_changing_costume = false;
    changing = false;
    g_suit_again = false;  // the port's own reads of the suit's pack, if any
    log_line("HLE: hero costume %s done", kHeroCostumes[costume]);
}

// Setting draw_distance (percent; 100 = like the game), applied at start. Two read-only tables of the game, scaled:
// - Objects (cars, pedestrians, props) fade out by a table of 21 entries {radius, start, end, start², end²,
//   1 / (end² - start²)} (World 0x4BF308): five by the object's size (20 m for the smallest to 280 m), then one for
//   each object class (15 to 500 m, the last "never"). It also sets where traffic and pedestrians appear (World
//   0x19B680, called by the spawners), so they come into view further away rather than popping up closer. The game
//   still shortens small objects' distances when many are around (World 0x226B10), as on the Xbox.
// - City regions are drawn in full detail within sqrt(height² + 250²) m of the camera, at most 800 m (World 0x23711E:
//   250² at 0x474F14, read only by this formula in three places, and 800 at 0x4758C8), the district's lower-detail
//   meshes beyond.
constexpr uint32_t kFadeTable = 0x004BF068;          // World 0x4BF308
constexpr uint32_t kRegionBaseSquare = 0x00474C34;   // World 0x474F14: 250 m, squared
constexpr uint32_t kRegionMaximum = 0x004755E8;      // World 0x4758C8: 800 m

std::vector<uint8_t> float_bytes(std::initializer_list<float> values) {
    std::vector<uint8_t> bytes(values.size() * sizeof(float));
    std::memcpy(bytes.data(), values.begin(), bytes.size());
    return bytes;
}

// Whether every "near objects" patch fits this build: with any of them missing the lists keep the game's 750 entries.
bool near_objects_lists_grow(const Xbe& xbe) {
    return std::all_of(std::begin(kPatches), std::end(kPatches), [&](const Patch& patch) {
        return std::strncmp(patch.name, "near objects", 12) != 0 || find_address(xbe, patch.address, patch.original);
    });
}

void patch_draw_distance(const Xbe& xbe) {
    float s = std::clamp(setting_at_start("draw_distance"), 50.0f, 300.0f) / 100;  // 300: the most tried
    if (s > 2 && !near_objects_lists_grow(xbe)) {
        log_line("HLE: draw distance kept at 200%%: the near objects lists cannot grow on this XBE");
        s = 2;
    }
    if (s == 1) return;
    if (const uint32_t table = find_address(xbe, kFadeTable, float_bytes({1, 20, 20, 400, 400, 1}))) {
        auto* e = reinterpret_cast<float*>(static_cast<uintptr_t>(table));
        for (int i = 0; i < 21; ++i, e += 6) {
            if (e[2] > 100000) continue;  // "never fades"
            e[1] *= s, e[2] *= s, e[3] *= s * s, e[4] *= s * s;
            if (e[4] > e[3]) e[5] = 1 / (e[4] - e[3]);
        }
        log_line("HLE: object fade distances at %08X times %.2f", table, s);
    } else {
        log_line("HLE: object fade distances at %08X do not match this XBE, not changed", kFadeTable);
    }
    const uint32_t base_square = find_address(xbe, kRegionBaseSquare, float_bytes({250 * 250}));
    const uint32_t maximum = find_address(xbe, kRegionMaximum, float_bytes({800}));
    if (base_square && maximum) {
        *reinterpret_cast<float*>(static_cast<uintptr_t>(base_square)) *= s * s;
        *reinterpret_cast<float*>(static_cast<uintptr_t>(maximum)) *= s;
        log_line("HLE: full-detail region distance at %08X, %08X times %.2f", base_square, maximum, s);
    } else {
        log_line("HLE: full-detail region distance at %08X does not match this XBE, not changed", kRegionBaseSquare);
    }
}

}  // namespace

// Set once the game's step is made for 120 fps, before the GPU's thread starts.
static bool g_blanks_at_120 = false;
// The blanks the game waits for each picture: 1 in its 59.94 fps mode, 2 in the 29.97 one, which it takes for its films.
static const volatile uint32_t* g_blanks_a_picture = nullptr;

bool hle_wide_shape() { return g_wide_shape; }

void hle_pack_loaded(const char* name) {
    if (!g_changing_costume && std::strcmp(name, "SPIDERMAN") == 0) g_suit_again = true;
}

void hle_frame() {
    const float hour = setting("time_of_day");
    if (hour != g_clock_setting) g_clock_setting = hour, g_clock_left_to_game = false;  // a new choice takes it again
    // Whole minutes: the tick makes it hh:mm:01, so the game's "new minute" work does not run on every tick.
    if (g_clock && hour >= 0 && hour < 24 && !g_clock_left_to_game) {
        if (!g_clock_held.exchange(true)) g_clock_before = *g_clock;
        *g_clock = static_cast<uint32_t>(hour * 60) * 60;
    } else if (g_clock_held.exchange(false) && hour < 0) {  // not when a script set the time: that hour stays
        *g_clock = g_clock_before;
    }
    scale_field_of_view();
    apply_motion_blur();
    apply_hero_skin();
}

uint32_t build_address(const Xbe& xbe, uint32_t italy_address) {
    switch (xbe.entry_point()) {
        case 0x00390610: return italy_address;         // Italy
        case 0x003905D0: return italy_address - 0x40;  // Europe (Fr,De,Es)
        case 0x00390910:  // World: .text (to 0x3BE59C), then the XDK libraries and .rdata, then .data (from 0x4AF200)
            return italy_address + (italy_address < 0x003BE5C0 ? 0x300 : italy_address < 0x004AF200 ? 0x2E0 : 0x2A0);
        default: return 0;
    }
}

bool hle_blanks_at_120() { return g_blanks_at_120 && !(g_blanks_a_picture && *g_blanks_a_picture == 2); }

void hle_scene_sound_starts() {
    g_scene_sound = std::chrono::steady_clock::now();
    g_scene_sound_passes = 2;
}

void apply_hle_patches(const Xbe& xbe) {
    // The game's frame rate mode (0x4BF698, never written: 1 = 29.97 fps, a frame every second blank; 0 = 59.94 fps,
    // one every blank). The blanks stay at 60 Hz, so at 0 the game draws and steps 60 times a second; when a frame
    // misses blanks, the game's swap callback counts them and the step grows, as on the Xbox.
    if (setting_at_start("frame_rate") >= 60) {
        if (const uint32_t address = find_address(xbe, 0x004BF698, {1, 0, 0, 0})) {
            *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(address)) = 0;
            log_line("HLE: frame rate mode at %08X set to 59.94 fps", address);
            // 120 fps: the blanks come at 120 Hz (nv2a_vblank_hz) and the mode's rate, from which the game takes its
            // step (blanks since the last frame over the rate), is 119.88: the constant the mode's setter (0x34EA50)
            // reads for mode 0, its only reader.
            const float rate = 59.94f;
            std::vector<uint8_t> original(sizeof(rate));
            std::memcpy(original.data(), &rate, sizeof(rate));
            if (const uint32_t constant = setting_at_start("frame_rate") >= 120 ? find_address(xbe, 0x0048F158, original) : 0) {
                *reinterpret_cast<float*>(static_cast<uintptr_t>(constant)) = rate * 2;
                g_blanks_at_120 = true;
                // The films wait 2 blanks a picture: at 120 Hz they played at double speed, ahead of their sound. D3D takes
                // 3 blanks at most (0x3C3CDA), so the blanks go back to 60 Hz while a film plays. The count's address
                // comes from the mode's setter: mov eax,1; mov [count],eax.
                if (const uint32_t setter = find_address(xbe, 0x0034EA6A, {0xB8, 0x01, 0x00, 0x00, 0x00, 0xA3})) {
                    const uint32_t count = *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(setter) + 6);
                    g_blanks_a_picture = reinterpret_cast<const volatile uint32_t*>(static_cast<uintptr_t>(count));
                    log_line("HLE: 60 blanks a second in the films, by the count at %08X", count);
                } else {
                    log_line("HLE: the films' frame rate does not match this XBE, they play at double speed");
                }
                log_line("HLE: frame rate at %08X set to 119.88 fps", constant);
                // Two places take seconds from the blank of the last swap times 1/60 (0x46689C), not from the step:
                // the renderer's time (0x344290) and a repeating one, of which 0x307C9A keeps the fraction. At 120 Hz
                // blanks they ran twice as fast (measured: x2.00 of the wall clock, x1.00 at 60 fps); their fmul
                // reads 1/120 instead.
                static const float kBlankSeconds = 1.0f / 120;
                const uint32_t sixtieth = build_address(xbe, 0x0046689C);
                for (const uint32_t site : {0x00307CAFu, 0x003442C1u}) {
                    std::vector<uint8_t> fmul = {0xD8, 0x0D, 0, 0, 0, 0};  // fmul dword ptr [sixtieth]
                    std::memcpy(fmul.data() + 2, &sixtieth, sizeof(sixtieth));
                    if (const uint32_t address = find_address(xbe, site, fmul)) {
                        const auto seconds = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&kBlankSeconds));
                        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(address) + 2), &seconds, 4);
                        log_line("HLE: blank time at %08X in 1/120 s", address);
                    } else {
                        log_line("HLE: blank time at %08X does not match this XBE, it runs at double speed", site);
                    }
                }
            } else if (setting_at_start("frame_rate") >= 120) {
                log_line("HLE: frame rate constant not found, the game stays at 60 fps");
            }
        } else {
            log_line("HLE: frame rate mode not found, the game stays at 29.97 fps");
        }
    }
    // The scripts' "wait until the streaming is done" (World 0x2F4260) returns after 4 frames in a row with both of its
    // loading queues empty. With the loader thread's shorter sleep (kPatches) the first queue empties at once, before
    // the second one fills: on entering the arena of the final fight with Doc Ock the script went on 0.26 s after the
    // move, did not find the first control panels, and the game restarted the mission (issue 17; up to 6 empty frames
    // counted before the panels' packs). A second of empty queues instead, at any frame rate. Without this the loader
    // thread keeps its own sleep.
    const uint32_t wait = find_in_text(xbe, {0x84, 0xC0, 0x74, 0x12, 0x8B, 0x0E, 0x41, 0x8B, 0xC1, 0x83, 0xF8, 0x03,
                                             0x89, 0x0E, 0x7E, 0x0C, 0xB0, 0x01, 0x5E, 0xC2, 0x08, 0x00});
    if (wait) {
        const auto frames = static_cast<uint8_t>(std::clamp(setting_at_start("frame_rate"), 30.0f, 120.0f));
        *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(wait) + 11) = frames;
        log_line("HLE: scripts wait for %u frames without streaming at %08X", frames, wait);
    } else {
        log_line("HLE: the scripts' wait for the streaming is not in this XBE, the loader thread keeps its sleep");
    }
    g_clock = find_clock(xbe);
    if (g_clock) {
        log_line("HLE: game clock at %08X", static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_clock)));
        patch_clock_writers(xbe);
    } else {
        log_line("HLE: game clock not found, no fixed time of day");
    }
    patch_world_step(xbe);
    patch_motion_blur(xbe);
    patch_video_modes(xbe);
    patch_wide_shape(xbe);
    patch_view(xbe);
    patch_hiding_quads(xbe);
    patch_ground_area(xbe);
    patch_field_of_view(xbe);
    patch_draw_distance(xbe);
    patch_hero_skin(xbe);
    g_kick_off_return = build_address(xbe, 0x003C424B);
    g_read_get_return = build_address(xbe, 0x003C4099);
    g_near_fence_return = build_address(xbe, 0x003C4511);
    std::vector<Patch> patches(std::begin(kPatches), std::end(kPatches));
    if (setting_at_start("camera_modern") != 0) patches.insert(patches.end(), std::begin(kModernCamera), std::end(kModernCamera));
    for (const Patch& patch : patches) {
        if (patch.address == kLoaderSleep && !wait) continue;
        const uint32_t address = find_address(xbe, patch.address, patch.original);
        if (!address) {
            log_line("HLE: %s at %08X does not match this XBE, not patched", patch.name, patch.address);
            continue;
        }
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(address)), patch.replacement.data(),
                    patch.replacement.size());
        log_line("HLE: %s at %08X replaced", patch.name, address);
    }
    for (const JumpPatch& patch : kCallPatches) {
        const uint32_t address = find_address(xbe, patch.address, patch.original);
        if (!address) {
            log_line("HLE: %s at %08X does not match this XBE, not patched", patch.name, patch.address);
            continue;
        }
        auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
        code[0] = 0xE8;  // call rel32
        const uint32_t relative = address_of(patch.target) - (address + 5);
        std::memcpy(code + 1, &relative, sizeof(relative));
        code[5] = 0x90;
        log_line("HLE: %s at %08X called", patch.name, address);
    }
    for (const JumpPatch& patch : kJumpPatches) {
        const uint32_t address = find_address(xbe, patch.address, patch.original);
        if (!address) {
            log_line("HLE: %s at %08X does not match this XBE, not patched", patch.name, patch.address);
            continue;
        }
        auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
        code[0] = 0xE9;  // jmp rel32
        const uint32_t relative = address_of(patch.target) - (address + 5);
        std::memcpy(code + 1, &relative, sizeof(relative));
        log_line("HLE: %s at %08X redirected", patch.name, address);
    }
}

void hle_mouse_holds_camera(bool holds) { g_mouse_holds_camera = holds ? 1 : 0; }

}  // namespace xport::pc
