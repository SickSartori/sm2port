#include "pc/hero_skins.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <fstream>
#include <iterator>
#include <system_error>

namespace xport::pc {
namespace {

std::string word(std::string text) {
    std::erase_if(text, [](unsigned char c) { return std::isspace(c) != 0; });
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

int costume_of(const std::filesystem::path& folder) {
    std::ifstream in(folder / "skin.ini");
    for (std::string line; std::getline(in, line);) {
        const size_t equals = line.find('=');
        if (equals == std::string::npos || word(line.substr(0, equals)) != "base") continue;
        const auto found = std::find(std::begin(kHeroCostumes), std::end(kHeroCostumes), word(line.substr(equals + 1)));
        if (found != std::end(kHeroCostumes)) return static_cast<int>(found - std::begin(kHeroCostumes));
    }
    return 0;
}

}  // namespace

// shortcut: before Windows 10 1903, where sm2.exe's manifest does not make UTF-8 the code page, a name that Windows' own
// cannot spell (Japanese on an Italian PC) is left out, as xport's renderer_replacement_folder takes it in that code
// page; have it take UTF-8 if a player asks.
std::vector<std::string> hero_skins(const std::vector<std::filesystem::path>& places) {
    std::vector<std::string> names;
    for (const std::filesystem::path& place : places) {
        std::error_code error;
        for (std::filesystem::directory_iterator entry(place, error), end; !error && entry != end; entry.increment(error)) {
            std::error_code unreadable;
            if (!entry->is_directory(unreadable)) continue;
            try {
                const std::filesystem::path name = entry->path().filename();
                (void)name.string();
                const std::u8string text = name.u8string();
                names.emplace_back(text.begin(), text.end());
            } catch (const std::exception&) {
            }
        }
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    std::erase(names, kSkinTemplate);
    return names;
}

std::optional<HeroSkin> hero_skin(const std::vector<std::filesystem::path>& places, const std::string& name) {
    if (name.empty()) return std::nullopt;
    try {
        const std::filesystem::path folder(std::u8string(name.begin(), name.end()));
        for (const std::filesystem::path& place : places) {
            std::error_code error;
            if (std::filesystem::is_directory(place / folder, error)) {
                return HeroSkin{costume_of(place / folder), (std::filesystem::path("skins") / folder).string()};
            }
        }
    } catch (const std::exception&) {  // not UTF-8, or not in Windows' code page
    }
    return std::nullopt;
}

}  // namespace xport::pc
