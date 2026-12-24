#pragma once

// The hero's costumes, and the skins of the player's own over them (setting hero_skin_folder): each folder in `skins`,
// beside sm2.exe or in the data folder, with repainted textures of the game and a skin.ini that names the costume they
// paint ("base = spiderman", "peter_parker" or "spidey_unmasked"; Spider-Man without one).

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "pc/paths.h"

namespace xport::pc {

// As the game's scripts call them, in the order of setting hero_skin.
inline constexpr const char* kHeroCostumes[] = {"spiderman", "peter_parker", "spidey_unmasked"};

// The template to copy (skin_template, which comes with sm2port): not a skin.
inline constexpr const char* kSkinTemplate = "skin_template";

struct HeroSkin {
    int costume = 0;             // of kHeroCostumes
    std::string textures;        // for renderer_replacement_folder
};

// Where the skins are; one in the data folder goes over one of the same name beside sm2.exe.
inline std::vector<std::filesystem::path> hero_skin_places() {
    return {data_directory() / "skins", program_directory() / "skins"};
}

// The skins' names, in UTF-8 as the launcher and sm2port.ini write them, sorted.
std::vector<std::string> hero_skins(const std::vector<std::filesystem::path>& places);

// The skin of that name; nothing if no such folder is there or the name cannot be one.
std::optional<HeroSkin> hero_skin(const std::vector<std::filesystem::path>& places, const std::string& name);

}  // namespace xport::pc
