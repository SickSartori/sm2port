#include "pc/settings.h"

#include <windows.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "pc/log.h"

namespace xport::pc {
namespace {

struct Setting {
    const char* key;
    float value;          // default
    const char* comment;  // written above the key in a new file
};

const Setting kSettings[] = {
    {"hero_skin", 0, "The hero's costume: 0 = Spider-Man, 1 = Peter Parker, 2 = Spider-Man unmasked. Only the look changes: all of Spider-Man's moves stay. Missions that change the costume themselves still do."},
    {"game_language", 0, "Game language: 0 = like Windows, 1 = English, 3 = German, 4 = French, 5 = Spanish, 6 = Italian."},
    {"camera_modern", 1, "Camera with the right stick and the mouse: 1 = like today's games (up looks up, right turns right; the game's Invert options give the old way), 0 = like the Xbox."},
    {"mouse_look", 1, "Mouse look: 1 = the mouse moves the camera (and the left and right buttons are X and the right trigger), 0 = off."},
    {"mouse_sensitivity", 1, "Mouse look speed: 1 is the default, 2 twice as fast, 0.5 half as fast."},
    {"mouse_invert", 0, "Mouse look up and down: 0 = moving the mouse up looks up, 1 = inverted (like a flight stick)."},
    {"mouse_camera_hold", 3, "Mouse look: seconds the camera stays where the mouse left it before the game's own cameras come back (behind Spider-Man while he swings or runs). 0 = at once, like the stick; -1 = never, only the game's button to centre the camera moves it back."},
    {"mouse_deadzone", 0.4f, "Mouse look: how much of the camera stick the game ignores near the centre on each axis (0.4 in Spider-Man 2), skipped so slow mouse movements turn the camera at once. 0 = not skipped."},
    {"widescreen", 1, "Picture shape: 1 = 16:9, the game's own widescreen mode (no black bars); 0 = 4:3 like a classic TV; 2 = your screen's shape when it is wider than 16:9 (21:9, 32:9: films stay 16:9)."},
    {"wide_view", 1, "In 16:9 and wider: 1 = the view widens to the sides (as much above and below as in 4:3, more at the sides), 0 = like the Xbox (as wide as in 4:3, less above and below). Applies at the next start."},
    {"frame_rate", 30, "Frames per second: 30 like the Xbox, 60 (the game's own 59.94 fps mode), or 120 for a fast processor and a 120 Hz screen."},
    {"vsync", 0, "Wait for the screen before showing a frame: 1 = the picture never tears (a slow PC may skip frames), 0 = shown at once."},
    {"time_of_day", -1, "Time of day: -1 = the game's own clock, or a fixed hour from 0 to 23.99 (6.5 dawn, 12 day, 18 sunset, 22.5 night)."},
    {"hud_aspect", 1, "In 16:9, the health ring and the rest of the HUD in the top corners keep their shape: 1 = yes, 0 = stretched like the Xbox."},
    {"field_of_view", 100, "Field of view, in percent of the game's own (which the camera changes as it goes): 100 = like the Xbox, more = wider."},
    {"letterbox", 1, "The black bars above and below the cutscenes made with the game's engine: 1 = like the Xbox, 0 = off (the films keep theirs)."},
    {"motion_blur", 1, "The blur the game puts over the whole picture in fast moves and attacks: 1 = like the Xbox, 0 = off."},
    {"draw_distance", 100, "How far away cars, pedestrians and full-detail buildings are drawn, in percent of the game's own: 100 = like the Xbox, up to 300 (more work for the processor and the graphics card). Applies at the next start."},
    {"sharp_textures", 0, "The textures of the 3D scene (streets, buildings, people) enlarged two times with their edges kept, as sharp_2d does for the HUD: 1 = sharper from close, 0 = as the game's. Needs more graphics memory; they sharpen a few seconds after a place loads."},
    {"sharp_2d", 1,"The HUD's pictures (icons, letters) enlarged with their edges kept: 1 = sharper at high resolutions, 0 = as the game's."},
    {"fullscreen", 0, "Start in full screen, without a border (Alt+Tab is instant): 1 = yes, 0 = in a window (Alt+Enter or F11 switches while playing)."},
    {"window_left", 0, "The window's left edge at the last use, in screen pixels (kept by the game, with the next four)."},
    {"window_top", 0, "The window's top edge at the last use."},
    {"window_width", 0, "The window's width at the last use; 0 = the game's own size, centred. Used if the window still fits a monitor."},
    {"window_height", 0, "The window's height at the last use."},
    {"window_maximized", 0, "1 = the window was maximized at the last use."},
    {"volume", 100, "Overall volume, 0 to 100."},
    {"launcher_music", 70, "Volume of the launcher's background music, 0 to 100 (0 = off)."},
    {"launcher_mute", 0, "1 = the launcher's background music is off (the speaker button in its bottom bar)."},
    {"fps_counter", 0, "Frames per second shown in a corner while playing: 1 = yes, 0 = no."},
    {"rumble", 100, "How strongly the controllers rumble, in percent of what the game asks: 100 = like the Xbox, 0 = never."},
    {"pause_in_background", 1, "Pause the game (in-game menu) when its window goes to the background: 1 = yes, 0 = no."},
    {"check_updates", 1, "Look for a newer sm2port release on GitHub when the launcher opens: 1 = yes, 0 = no."},
    {"render_thread", 1, "Drawing on a thread of its own, beside the one that reads the game's drawing commands: 1 = yes (faster; needs four processor threads or more), 0 = as before, if the picture or the game misbehaves."},
    {"gpu_vertices", 1, "Vertex processing on the graphics card: 1 = yes (faster), 0 = on the processor."},
    {"render_scale", 0, "Internal resolution, times the game's 480 lines: 0 = like the screen, 1 = like the Xbox (480p), 1.5 = 720p, 2.25 = 1080p, 3 = 1440p, 4.5 = 2160p (4K). Higher = smoother edges."},
    {"upscaler", 0, "Upscaling, experimental (only with upscale64.exe beside the game, not in the releases yet): 0 = off (the internal resolution above), 2 = NVIDIA DLSS on an RTX graphics card: the game is drawn at the lines its profile sets (upscaler_quality) and DLSS brings it to the screen's."},
    {"upscaler_quality", 1, "Upscaling profile: 0 = native (DLAA: the screen's lines, the best edges), 1 = Quality, 2 = Balanced, 3 = Performance (the fewest lines, the most frames)."},
    {"anisotropy", 16, "Anisotropic texture filtering: 1 = off, up to 16."},
    {"gamma", 1, "Gamma of the 3D scene (not the HUD, the menus or the films), with the modern effects on or off: 1 = as the game's, more = lighter middle tones (0.8 to 1.4 in the launcher)."},
    {"brightness", 100, "Brightness of the 3D scene, in percent, with the modern effects on or off: 100 = as the game's, more lifts the dark parts, less darkens it (80 to 120 in the launcher)."},
    {"effects", 1, "Modern effects: 1 = on, 0 = original picture (F10 toggles them while playing)."},
    {"sharpen", 0.5f, "Adaptive sharpening: 0 = off, 1 = strongest."},
    {"bloom", 0.35f, "Glow around lights: 0 = off, 1 = strong."},
    {"bloom_threshold", 0.7f, "How bright an area must be to glow: 0 = everything, 1 = pure white only."},
    {"saturation", 1.12f, "Colour saturation: 1 = original, higher = more vivid."},
    {"contrast", 1.06f, "Contrast: 1 = original."},
    {"vignette", 0.15f, "Slight darkening of the picture's edges: 0 = off."},
    {"effects_advanced", 0, "Effects style Custom, with every effect's value in the settings: 1 = yes, 0 = Original or Enhanced."},
    // No ambient_occlusion: the renderer reads 0 and leaves its pass out. The pass runs at the first draw that neither
    // compares nor writes depth, which here comes right after the sky: it darkened the edges of the sky's dome, not the
    // city, drawn later (issue 16).
    {"system_link", 0, "System Link (the game's network menus), experimental: 1 = on, the game sends the Xbox network traffic of its System Link menus over your local network or a tunnel program; 0 = off, nothing is opened on the network. Not tried yet with this game. Windows may ask to allow the game on the private network."},
    {"system_link_transport", 0, "How System Link's traffic travels when it is on: 0 = on your local network (UDP broadcast on port 9376), 1 = to a tunnel program such as XLink Kai at system_link_remote (UDP Tunnel, as in xemu). On the local network the game takes frames only from private addresses, through a tunnel only from the tunnel program's address."},
};

struct TextSetting {
    const char* key;
    const char* comment;
};

const TextSetting kTextSettings[] = {
    {"disc_image", "Your Spider-Man 2 disc image (.iso or .cci; of an image split in parts, any part). Filled in when you choose it; empty = ask."},
    {"keyboard", "Keyboard keys for controller 1 (Windows virtual-key codes); change them in the launcher. Empty = defaults."},
    {"hero_skin_folder", "A skin of your own: the name of a folder in skins, beside this file (skin_template there tells how to make one). Empty = hero_skin."},
    {"controller", "The controllers' buttons moved around (game button:your controller's button); change them in the launcher. Empty = as on the pad."},
    {"system_link_remote", "Where the tunnel program listens when system_link_transport is 1, as address:port (XLink Kai: 127.0.0.1:34523). Empty = that."},
    {"system_link_local", "Where the game listens for the tunnel program when system_link_transport is 1, as address:port. Empty = port 9368 (on this PC only if the tunnel program is on this PC); set it to give two copies on one PC a port each."},
};

std::filesystem::path g_file;
std::map<std::string, float> g_values;
std::map<std::string, float> g_start_values;  // settings_freeze
std::map<std::string, std::string> g_texts;
std::mutex g_texts_mutex;  // the game's thread reads hero_skin_folder while the launcher or the in-game menu writes

std::string environment_name(const char* key) {
    std::string name = "SM2_";
    for (const char* c = key; *c; ++c) name += static_cast<char>(std::toupper(static_cast<unsigned char>(*c)));
    return name;
}

std::string trim(std::string text) {
    text.erase(0, text.find_first_not_of(" \t"));
    text.erase(text.find_last_not_of(" \t\r") + 1);
    return text;
}

// "key = value": the key, or empty for comments and other lines.
std::string line_key(const std::string& line) {
    if (line.empty() || line[0] == '#') return {};
    const size_t equals = line.find('=');
    return equals == std::string::npos ? std::string() : trim(line.substr(0, equals));
}

void write_defaults(const std::filesystem::path& file) {
    std::ofstream out(file);
    if (!out) return;
    out << "# sm2port settings. Change the values, then restart the game.\n"
           "# Any key can also be given as an environment variable SM2_<KEY> (for example SM2_BLOOM=0).\n\n";
    for (const TextSetting& s : kTextSettings) out << "# " << s.comment << "\n" << s.key << " =\n\n";
    for (const Setting& s : kSettings) {
        char value[32];
        std::snprintf(value, sizeof(value), "%g", s.value);
        out << "# " << s.comment << "\n" << s.key << " = " << value << "\n\n";
    }
}

}  // namespace

static bool g_file_new = false;

bool settings_file_new() { return g_file_new; }

void settings_load(const std::filesystem::path& file) {
    g_file = file;
    for (const Setting& s : kSettings) g_values[s.key] = s.value;
    g_file_new = !std::filesystem::exists(file);
    if (g_file_new) {
        write_defaults(file);
        log_line("settings: %s written with the defaults", file.filename().string().c_str());
    }
    std::ifstream in(file);
    std::string line;
    std::lock_guard<std::mutex> lock(g_texts_mutex);
    while (std::getline(in, line)) {
        const std::string key = line_key(line);
        if (key.empty()) continue;
        const std::string value = trim(line.substr(line.find('=') + 1));
        if (g_values.count(key)) {
            g_values[key] = static_cast<float>(std::atof(value.c_str()));  // stops at a trailing # comment
        } else {
            for (const TextSetting& s : kTextSettings) {
                if (key == s.key) g_texts[key] = value;  // whole line: paths may contain '#'
            }
        }
    }
    for (auto& [key, value] : g_values) {
        char text[32] = {};
        if (GetEnvironmentVariableA(environment_name(key.c_str()).c_str(), text, sizeof(text))) {
            value = static_cast<float>(std::atof(text));
        }
        log_line("settings: %s = %g", key.c_str(), value);
    }
}

float setting(const char* key) {
    const auto found = g_values.find(key);
    if (found != g_values.end()) return found->second;
    for (const Setting& s : kSettings) {
        if (std::strcmp(s.key, key) == 0) return s.value;
    }
    return 0;
}

void settings_freeze() { g_start_values = g_values; }

float setting_at_start(const char* key) {
    const auto found = g_start_values.find(key);
    return found != g_start_values.end() ? found->second : setting(key);
}

std::string setting_text(const char* key) {
    std::lock_guard<std::mutex> lock(g_texts_mutex);
    const auto found = g_texts.find(key);
    return found != g_texts.end() ? found->second : std::string();
}

namespace {

// Replaces the key's line in the file, or appends it with the key's comment.
void save_line(const char* key, const std::string& value, const char* comment) {
    static std::mutex saving;  // the window saves its place from its own thread, the launcher from another
    std::lock_guard<std::mutex> lock(saving);
    std::vector<std::string> lines;
    {
        std::ifstream in(g_file);
        if (std::error_code ignored; !in && std::filesystem::exists(g_file, ignored)) {  // in use: not written over with this line alone
            log_line("settings: could not read %s, %s is not saved", g_file.filename().string().c_str(), key);
            return;
        }
        for (std::string line; std::getline(in, line);) lines.push_back(line);
    }
    bool replaced = false;
    for (std::string& line : lines) {
        if (line_key(line) == key) {
            line = std::string(key) + " = " + value;
            replaced = true;
        }
    }
    if (!replaced) {
        if (comment) lines.insert(lines.end(), {"", std::string("# ") + comment});
        lines.push_back(std::string(key) + " = " + value);
    }
    // Written beside the file and renamed over it: a crash in between leaves the old file, not an empty one.
    auto temporary = g_file;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::trunc);
        for (const std::string& line : lines) out << line << "\n";
        out.close();  // the last part reaches the disk here: a full one is seen only after
        if (!out) {
            log_line("settings: could not write %s", temporary.filename().string().c_str());
            return;
        }
    }
    std::error_code error;
    std::filesystem::rename(temporary, g_file, error);
    if (error) log_line("settings: could not replace %s: %s", g_file.filename().string().c_str(), error.message().c_str());
}

}  // namespace

void setting_save_text(const char* key, const std::string& value) {
    {
        std::lock_guard<std::mutex> lock(g_texts_mutex);
        g_texts[key] = value;
    }
    const char* comment = nullptr;
    for (const TextSetting& s : kTextSettings) {
        if (std::strcmp(s.key, key) == 0) comment = s.comment;
    }
    save_line(key, value, comment);
}

float setting_default(const char* key) {
    for (const Setting& s : kSettings) {
        if (std::strcmp(s.key, key) == 0) return s.value;
    }
    return 0;
}

void setting_save(const char* key, float value) {
    g_values[key] = value;
    const char* comment = nullptr;
    for (const Setting& s : kSettings) {
        if (std::strcmp(s.key, key) == 0) comment = s.comment;
    }
    char text[32];
    std::snprintf(text, sizeof(text), "%g", value);
    save_line(key, text, comment);
}

}  // namespace xport::pc
