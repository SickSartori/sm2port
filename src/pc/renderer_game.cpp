// Spider-Man 2's part of the shared renderer (sick-xport's renderer_d3d11.cpp calls these): the health ring kept round
// in 16:9 (setting hud_aspect), the HUD hidden with F7 and the cutscenes' black bars left out (setting letterbox).
#include "pc/renderer_game.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <unordered_set>

#include "pc/hle_patches.h"
#include "pc/log.h"
#include "pc/renderer_d3d11.h"
#include "pc/settings.h"

namespace xport::pc {
namespace {

std::atomic<bool> g_hud_hidden{false};
std::atomic<uint64_t> g_frames{0};               // frames shown
std::atomic<uint64_t> g_ring_frame{~0ull >> 1};  // the last one with the health ring
std::atomic<uint64_t> g_wide_top_frame{~0ull >> 1};  // the last one with a HUD piece across the top right's edge
std::atomic<uint64_t> g_wide_left_frame{~0ull >> 1};  // and across the top left's
std::atomic<int> g_debug_hud{0};                 // SM2_DEBUG_HUD=<n>: the next n flat draws in the log, from each F7

// The health ring (top left, with the spider-sense meter): pieces of a 256x256 atlas, the only HUD texture of that
// format seen there. The game draws it only while playing, not under its menus nor in its cutscenes.
constexpr uint32_t kRingAtlasFormat = 0x08810E29;

bool ring_on_screen() { return g_frames.load() - g_ring_frame.load() <= 3; }

// The minimap, a bit smaller: its map is a 128x128 render target that the game clears with
// a depth buffer (renderer_game_clear), drawn as a tilted disc; the disc's border, its "N", the player's arrow and the
// objectives' markers are drawn around it, before and after. Whatever is centred on the map's ellipse (from the frame
// before, as its border comes first) is scaled with it, around its centre. GPU thread only.
constexpr float kMinimapScale = 0.85f;
std::atomic<uint32_t> g_minimap_target{0};
struct Box {
    float left = 1, right = 0, top = 0, bottom = 0;
};
Box g_map;                   // where the map was last drawn
uint64_t g_map_frame = ~0ull >> 1;

void minimap(RendererNarrowing& n, const SurfaceState& surface, Box b, uint32_t texture, bool tilted) {
    if (b.left > b.right || !g_minimap_target || !renderer_surface_shown(surface.color_address)) return;
    if (texture == g_minimap_target) g_map = b, g_map_frame = g_frames.load();
    if (g_frames.load() - g_map_frame > 3 || n.factor != 1 || !ring_on_screen()) return;
    constexpr float kMargin = 16;  // the border and the markers on it lie just outside the map
    const float cx = (g_map.left + g_map.right) / 2, cy = (g_map.top + g_map.bottom) / 2;
    const float rx = (g_map.right - g_map.left) / 2 + kMargin, ry = (g_map.bottom - g_map.top) / 2 + kMargin;
    const float dx = ((b.left + b.right) / 2 - cx) / rx, dy = ((b.top + b.bottom) / 2 - cy) / ry;
    // The "N" goes round the tilted disc with the camera, further out on its near side (the perspective): there it
    // was past the margin, left at full size off the scaled map, and jumped between the two as the camera turned
    // (issue 10, 28 Nov 2026: up to 1.8 of the margin's ellipse). Up to 2 of it, then.
    if (dx * dx + dy * dy > 4) return;
    // shortcut: a flat piece ending left of the map is taken for the tutorials' box (which ends there) and left as drawn,
    // also an objective's marker on the map's west edge; tell them apart if the box ever turns out to reach further.
    if (texture != g_minimap_target && b.right <= g_map.left && !tilted) return;
    // Not narrowed in 16:9 too: the tilted disc is 3D, drawn with the wide projection. Wider than 16:9 the game still
    // lays the minimap out for 16:9, so it is narrowed by what the screen adds.
    n.factor = kMinimapScale * (hle_wide_shape() ? (16.0f / 9.0f) / renderer_aspect() : 1.0f);
    n.anchor = cx;
    n.factor_y = kMinimapScale;
    n.anchor_y = cy;
}

// Flat draws over the 3D scene on a shown frame (nv2a_kelvin.cpp measures them). Narrowed to nothing (factor 0 at
// column 0: no pixel is covered and the scissor rectangle is empty) when they are to go; towards a side for the HUD.
RendererNarrowing narrowing(const SurfaceState& surface, float left, float right, float top, float bottom,
                             bool ring_atlas) {
    RendererNarrowing n;
    if (left > right || !surface.width || !surface.height) return n;
    const float width = static_cast<float>(surface.width), height = static_cast<float>(surface.height);
    const bool full_width = right - left >= 0.9f * width, full_height = bottom - top >= 0.9f * height;
    // F7: everything flat over the scene but what covers the whole picture (fades, the motion blur, the black bars).
    if (g_hud_hidden && !full_width && !full_height) {
        n.factor = 0;
        return n;
    }
    const bool ring = ring_on_screen();
    // Setting letterbox 0: the cutscenes' bars, full-width strips along the top and bottom edges, are not drawn; the
    // scene is drawn in full behind them. Never while the HUD is up.
    if (setting("letterbox") == 0 && !ring && full_width && !full_height &&
        ((top <= 1 && bottom <= 0.25f * height) || (bottom >= height - 1 && top >= 0.75f * height))) {
        n.factor = 0;
        return n;
    }
    // Setting hud_aspect. In 16:9 the game draws its HUD with the pixels of 4:3, so the ring and the minimap come out a
    // third too wide. While the ring is up, what lies wholly in a top corner is narrowed back towards its side (the
    // ring, with its grey tab); not the lower left one, as the pieces of one box must share a column and the tutorials'
    // box there reaches past the middle (narrowing its pieces each towards its own side would tear it apart), nor the
    // lower right one (below). What counts is the part inside the scissor rectangle.
    const float shown = hle_wide_shape() ? renderer_aspect() : std::min(renderer_aspect(), 16.0f / 9.0f);
    const float narrow = (4.0f / 3.0f) / shown;
    if (setting("hud_aspect") == 0 || !ring || narrow >= 0.99f) return n;
    left = std::max(left, static_cast<float>(surface.clip_x));
    right = std::min(right, static_cast<float>(surface.clip_x + surface.clip_width));
    top = std::max(top, static_cast<float>(surface.clip_y));
    bottom = std::min(bottom, static_cast<float>(surface.clip_y + surface.clip_height));
    if (left > right || top > bottom) return n;
    // A bar across the top right's edge (Black Cat's chase meter, issue 8): its pieces right of the edge would be
    // narrowed away from the rest, with a gap in the middle; while one is up (from the frame before), none is.
    if (bottom <= 0.45f * height && left < 0.65f * width && right > 0.65f * width && !full_width) {
        g_wide_top_frame = g_frames.load();
    }
    const bool wide_top = g_frames.load() - g_wide_top_frame.load() <= 3;
    // The same at the top left: the first tutorial enlarges the ring and moves it towards the middle, past the corner,
    // and its red arcs, still wholly in the corner, were narrowed away from it (the ring torn apart while it moved).
    // Only the ring's own pieces count: a fight's markers cross that edge too, and left the ring wide all the while.
    if (ring_atlas && bottom <= 0.45f * height && left < 0.35f * width && right > 0.35f * width && !full_width) {
        g_wide_left_frame = g_frames.load();
    }
    const bool wide_left = g_frames.load() - g_wide_left_frame.load() <= 3;
    // Not the lower right: the minimap's map and border start at 0.63 of the width, left of where the tutorials' box
    // ends (0.66), so they stayed wide while the markers right of 0.67 were narrowed, off the map (the player's arrow
    // away from the centre, the objectives elsewhere; seen 16 November 2026). Left as the game draws it, it is right.
    if (bottom <= 0.45f * height && right <= 0.35f * width && !wide_left) {
        n.factor = narrow;
    } else if (bottom <= 0.45f * height && left >= 0.65f * width && !wide_top) {
        n.factor = narrow;
        n.anchor = width;
    }
    return n;
}

}  // namespace

void renderer_game_toggle_hud() {
    const bool hidden = !g_hud_hidden.load();
    g_hud_hidden = hidden;
    log_line("renderer: HUD %s (F7)", hidden ? "hidden" : "shown");
    char value[16] = {};
    if (GetEnvironmentVariableA("SM2_DEBUG_HUD", value, sizeof(value))) g_debug_hud = std::atoi(value);
}

bool renderer_game_hud_up() { return ring_on_screen(); }

RendererNarrowing renderer_game_narrowing(const SurfaceState& surface, const DrawState& state) {
    const float left = state.screen_left, right = state.screen_right, top = state.screen_top, bottom = state.screen_bottom;
    const uint32_t texture = state.textures[0].enabled ? state.textures[0].descriptor.address : 0;
    RendererNarrowing n = narrowing(surface, left, right, top, bottom,
                                    state.textures[0].enabled && state.textures[0].descriptor.format == kRingAtlasFormat);
    minimap(n, surface, left <= right ? Box{left, right, top, bottom}
                                      : Box{state.extent_left, state.extent_right, state.extent_top, state.extent_bottom},
            texture, left > right && state.extent_left <= state.extent_right);
    if (g_debug_hud > 0 && left <= right) {
        --g_debug_hud;
        log_line("hud: %.0f..%.0f x %.0f..%.0f on %08X, texture %08X -> %.3f towards %.0f", left, right, top, bottom,
                 surface.color_address, texture, n.factor, n.anchor);
    }
    return n;
}

void renderer_game_clear(const SurfaceState& surface, uint32_t channels, int&, int&, int&, int&) {
    if (!channels && surface.width == 128 && surface.height == 128 && surface.zeta_address) {
        g_minimap_target = surface.color_address;
    }
}

bool renderer_game_enlarge(const TextureDescriptor&) { return false; }

bool renderer_game_texture(const TextureDescriptor&, const uint8_t*, uint32_t, TextureImage&) { return false; }

// Called on the GPU thread only, as renderer_game_narrowing.
void renderer_game_draw(const SurfaceState& surface, const DrawState& state, float alpha_reference[4]) {
    const TextureStage& texture = state.textures[0];
    if (!texture.enabled || !renderer_surface_shown(surface.color_address)) return;
    const bool flat = state.screen_left <= state.screen_right;
    if (flat && texture.descriptor.format == kRingAtlasFormat && state.screen_right <= 0.35f * surface.width &&
        state.screen_bottom <= 0.45f * surface.height) {
        g_ring_frame = g_frames.load();
    }
    // F7 and what the measure misses: the tutorials' box's dark fill is not measured flat, but it is drawn in screen
    // space by its alpha (SRC_ALPHA, INV_SRC_ALPHA) with the texture of the box's flat edges. Such draws fade out with the
    // rest. Only in screen space (or with no depth buffer): that texture is the game's stand-in for untextured draws, the
    // 3D ones included.
    static std::unordered_set<uint32_t> hud_textures;  // of flat draws smaller than the picture
    if (flat && state.screen_right - state.screen_left < 0.9f * surface.width &&
        state.screen_bottom - state.screen_top < 0.9f * surface.height) {
        if (hud_textures.size() > 512) hud_textures.clear();
        hud_textures.insert(texture.descriptor.address);
    } else if (g_hud_hidden && !flat && (state.screen_space || !surface.zeta_address) && state.blend_enable &&
               state.blend_source == 0x302 &&
               state.blend_destination == 0x303 && hud_textures.count(texture.descriptor.address)) {
        alpha_reference[2] = 1;
    }
}

void renderer_game_frame_shown() { ++g_frames; }

}  // namespace xport::pc
