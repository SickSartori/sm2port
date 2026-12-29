// Spider-Man 2's part of the shared renderer (sick-xport's renderer_d3d11.cpp calls these): the health ring kept round
// in 16:9 (setting hud_aspect), the HUD hidden with F7 and the cutscenes' black bars left out (setting letterbox).
#include "pc/renderer_game.h"

#include <windows.h>
#include <wincodec.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <unordered_set>
#include <vector>

#include "launcher_resources.h"
#include "pc/hle_patches.h"
#include "pc/launcher_ui.h"
#include "pc/log.h"
#include "pc/nv2a.h"
#include "pc/renderer_d3d11.h"
#include "pc/settings.h"
#include "pc/texture_upscale.h"
#include "pc/title_logo.h"

namespace xport::pc {
namespace {

std::atomic<bool> g_hud_hidden{false};
std::atomic<uint64_t> g_frames{0};               // the game's frames shown
std::atomic<uint64_t> g_ring_frame{~0ull >> 1};  // the last one with the health ring
std::atomic<uint64_t> g_wide_top_frame{~0ull >> 1};  // the last one with a HUD piece across the top right's edge
std::atomic<int> g_debug_hud{0};                 // SM2_DEBUG_HUD=<n>: the next n flat draws in the log, from each F7

struct Box {
    float left = 1, right = 0, top = 0, bottom = 0;
};

bool ring_on_screen() { return g_frames.load() - g_ring_frame.load() <= 3; }

// Where in the atlas the ring's pieces lie (u0, u1, v0, v1), all those seen in play and in the first tutorial; the
// meters' fills are cut out of theirs as they empty. The markers over the streets come from the same atlas: a piece
// elsewhere in it is one of them, or something else, and is left as the game draws it.
constexpr float kRingRegions[][4] = {
    {0.531f, 1, 0, 0.219f}, {0.79f, 1, 0.25f, 0.641f}, {0.531f, 1, 0.805f, 1},
    {0, 0.469f, 0.57f, 1},  {0.469f, 0.719f, 0.375f, 0.625f}, {0, 0.234f, 0.375f, 0.41f},
};

// A flat piece of the ring's atlas (its texture rectangle in the extent fields, nv2a_kelvin.cpp), and whether it is
// one of the ring's.
bool atlas_piece(const DrawState& s) {
    return s.screen_left <= s.screen_right && s.textures[0].enabled && s.textures[0].descriptor.format == kRingAtlasFormat &&
           s.extent_left <= s.extent_right;
}
bool ring_piece(const DrawState& s) {
    if (!atlas_piece(s)) return false;
    constexpr float e = 0.004f;  // a texel is 0.0039
    for (const auto& r : kRingRegions) {
        if (s.extent_left >= r[0] - e && s.extent_right <= r[1] + e && s.extent_top >= r[2] - e &&
            s.extent_bottom <= r[3] + e) {
            return true;
        }
    }
    return false;
}

// Where the ring's pieces were drawn: this frame's so far, and the whole of the last frame's (surface pixels). GPU
// thread only.
Box g_ring_now, g_ring_last;
// And the missions' markers' circles (the quads of the atlas narrowed around their own middle).
std::vector<Box> g_markers_now, g_markers_last;
uint64_t g_now_frame = 0;

// A new frame: what this one drew becomes the last one's.
void roll_frame() {
    if (g_now_frame == g_frames.load()) return;
    g_now_frame = g_frames.load();
    g_ring_last = g_ring_now, g_ring_now = Box{};
    g_markers_last.swap(g_markers_now), g_markers_now.clear();
}

// The minimap, a bit smaller: its map is a 128x128 render target that the game clears with
// a depth buffer (renderer_game_clear), drawn as a tilted disc; the disc's border, its "N", the player's arrow and the
// objectives' markers are drawn around it, before and after. Whatever is centred on the map's ellipse (from the frame
// before, as its border comes first) is scaled with it, around its centre. GPU thread only.
constexpr float kMinimapScale = 0.85f;
std::atomic<uint32_t> g_minimap_target{0};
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
    // Not narrowed in 16:9 or wider too: the tilted disc is 3D, drawn with the wide projection, which already has the
    // screen's shape.
    n.factor = kMinimapScale;
    n.anchor = cx;
    n.factor_y = kMinimapScale;
    n.anchor_y = cy;
}

// The last frame's marker circle a small draw lies on or beside (its arrows reach out by about the circle's size).
const Box* marker_under(float left, float right, float top, float bottom, float width, float height) {
    if (right - left >= 0.12f * width || bottom - top >= 0.15f * height) return nullptr;
    const float cx = (left + right) / 2, cy = (top + bottom) / 2;
    for (const Box& b : g_markers_last) {
        const float rx = b.right - b.left, ry = b.bottom - b.top;
        if (std::abs(cx - (b.left + b.right) / 2) <= rx && std::abs(cy - (b.top + b.bottom) / 2) <= ry) return &b;
    }
    return nullptr;
}

// Flat draws over the 3D scene on a shown frame (nv2a_kelvin.cpp measures them). Narrowed to nothing (factor 0 at
// column 0: no pixel is covered and the scissor rectangle is empty) when they are to go; towards a side for the HUD.
RendererNarrowing narrowing(const SurfaceState& surface, float left, float right, float top, float bottom,
                             const DrawState& state, bool& marker) {
    marker = false;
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
    // third too wide. While the ring is up, the ring is narrowed back (below), and what lies wholly in the top right
    // corner towards its side; not the lower left one, as the pieces of one box must share a column and the tutorials'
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
    // Not the lower right: the minimap's map and border start at 0.63 of the width, left of where the tutorials' box
    // ends (0.66), so they stayed wide while the markers right of 0.67 were narrowed, off the map (the player's arrow
    // away from the centre, the objectives elsewhere; seen 16 November 2026). Left as the game draws it, it is right.
    //
    // The ring: its pieces, told by where they lie in its atlas, are narrowed as one towards its left edge (the last
    // frame's), wherever it is: the first tutorial enlarges it and moves it towards the middle. What else lies in its
    // box goes with it: its grey tab and its dark lower half (other textures), the special ability's blue bar (from
    // the atlas), a marker passing over it.
    // The missions' markers elsewhere (green, purple) are narrowed each around the middle of its circle (a quad of the
    // atlas, the last frame's): round, where the game put them, with what is drawn on and around the circle (its "?",
    // its arrows) in place. Narrowed with the corners towards their sides, they slid off what they mark and the "?"
    // out of its circle; left wide, they were ovals. Other small pieces of the atlas, and what else lies in the top left
    // corner while the ring sits there, are narrowed around their own middle.
    const Box& ring_box = g_ring_last;
    const bool ring_known = ring_box.left <= ring_box.right;
    const float pad = 0.1f * (ring_box.right - ring_box.left);
    const bool in_ring = ring_known && left >= ring_box.left - pad && right <= ring_box.right + pad &&
                         top >= ring_box.top - pad && bottom <= ring_box.bottom + pad;
    if (ring_piece(state)) {
        n.factor = narrow;
        n.anchor = ring_known ? ring_box.left : left;
    } else if (in_ring) {
        n.factor = narrow;
        n.anchor = ring_box.left;
    } else if (wide_top && bottom <= 0.45f * height) {
        // While Black Cat's chase meter is up, the top of the screen but the ring is left as the game draws it: its
        // track is pieces of the atlas, and those beside the two faces moving along it (circles of the atlas, taken for
        // markers) were narrowed around the faces or their own middle, with gaps in the track either side of them.
    } else if (const Box* circle = marker_under(left, right, top, bottom, width, height)) {
        n.factor = narrow;
        n.anchor = (circle->left + circle->right) / 2;
        marker = true;
    } else if ((state.textures[0].enabled && state.textures[0].descriptor.format == kRingAtlasFormat &&
                ((atlas_piece(state) && !full_width && !full_height) ||
                 (right - left < 0.12f * width && bottom - top < 0.15f * height))) ||
               (ring_known && ring_box.right <= 0.35f * width && bottom <= 0.45f * height && right <= 0.35f * width)) {
        n.factor = narrow;
        n.anchor = (left + right) / 2;
        marker = true;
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
    roll_frame();
    if (ring_piece(state)) {  // where the ring is, for the next frame
        Box& b = g_ring_now;
        if (b.left > b.right) b = Box{left, right, top, bottom};
        b.left = std::min(b.left, left), b.right = std::max(b.right, right);
        b.top = std::min(b.top, top), b.bottom = std::max(b.bottom, bottom);
    }
    bool marker = false;
    const RendererNarrowing hud = narrowing(surface, left, right, top, bottom, state, marker);
    // The minimap's markers (the objectives' dots, the red pin, the "N") are small pieces of the ring's atlas too: on
    // the map they go with it, not each around its own middle (they slid off it).
    RendererNarrowing n = marker ? RendererNarrowing{} : hud;
    minimap(n, surface, left <= right ? Box{left, right, top, bottom}
                                      : Box{state.extent_left, state.extent_right, state.extent_top, state.extent_bottom},
            texture, left > right && state.extent_left <= state.extent_right);
    if (marker && n.factor == 1) {
        n = hud;
        // a marker's circle, for what the next frame draws on it (not the minimap's: those go with the map)
        if (atlas_piece(state) && g_markers_now.size() < 32) g_markers_now.push_back(Box{left, right, top, bottom});
    }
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

// The game's name is painted in its title picture (512x256), in colour on the title screen and in blue behind the menus
// before the game. sm2port's logo goes over it, the same letters sharp with "PC PORT" under them (tools/make_logo.py). A
// picture of the player's own in textures_replace wins, and one these names do not match (another disc's) is left alone.
bool renderer_game_texture(const TextureDescriptor&, const uint8_t* memory, uint32_t bytes, TextureImage& image) {
    if (image.width != 512 || image.height != 256) return false;
    const uint64_t hash = renderer_texture_hash(memory, bytes);
    if (hash != 0x915D240637D50939 && hash != 0x5023B9FABCBF7705) return false;
    const auto start = std::chrono::steady_clock::now();
    uint32_t width = 0, height = 0;
    const std::vector<uint8_t> logo = resource_picture(IDR_TITLE_LOGO, GUID_WICPixelFormat32bppBGRA, width, height);
    static const bool sharp = setting_at_start("sharp_2d") != 0;  // as the renderer enlarges the other flat pictures
    std::vector<TextureImage> larger;
    if (sharp) larger = upscale_2d_texture(image);
    TextureImage picture = larger.empty() ? texture_bgra(image) : std::move(larger.front());
    if (logo.empty() || picture.layout != TextureLayout::Bgra8) return false;
    lay_over(picture, logo, width, height);
    image = std::move(picture);
    log_line("renderer: sm2port's logo on the title picture %016llX (%lld ms)", static_cast<unsigned long long>(hash),
             static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count()));
    return true;
}

// Called on the GPU thread only, as renderer_game_narrowing.
void renderer_game_draw(const SurfaceState& surface, const DrawState& state, float alpha_reference[4]) {
    const TextureStage& texture = state.textures[0];
    if (!texture.enabled || !renderer_surface_shown(surface.color_address)) return;
    const bool flat = state.screen_left <= state.screen_right;
    if (ring_piece(state)) g_ring_frame = g_frames.load();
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

// Only the game's own frames count, not its last picture presented again: every blank under the in-game menu (F1), where the
// ring and the map seemed gone on resuming, and ten times a second while a frame takes longer than that, which cut the
// frame in two: the ring's pieces were narrowed apart from each other.
void renderer_game_frame_shown() { g_frames = nv2a_frames_shown(); }

}  // namespace xport::pc
