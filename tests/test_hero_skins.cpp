// The skins of the player's own: the folders listed, the costume each paints, and names that cannot be one.
#include "pc/hero_skins.h"

#include "test.h"

using namespace xport::pc;

namespace {
void make_skin(const std::filesystem::path& folder, const std::string& ini) {
    std::filesystem::create_directories(folder);
    if (!ini.empty()) write_file(folder / "skin.ini", ini);
}
}  // namespace

int main() {
    TemporaryFolder folder("sm2port-test-skins");
    const std::vector<std::filesystem::path> places = {folder.path / "data" / "skins", folder.path / "program" / "skins"};

    // No skins folder: none, and it is not made.
    CHECK(hero_skins(places).empty());
    CHECK(!hero_skin(places, "Black Suit"));
    CHECK(!std::filesystem::exists(places[0]));

    make_skin(places[0] / "Black Suit", "# base = spidey_unmasked\r\n Base =  Peter_Parker \r\n");
    make_skin(places[0] / u8"Perch\u00E9 No", "base = spidey_unmasked\n");
    make_skin(places[0] / "skin_template", "base = spiderman\n");
    make_skin(places[1] / "Black Suit", "base = spiderman\n");
    make_skin(places[1] / "No ini", "");
    make_skin(places[1] / "Unknown", "base = venom\n");
    write_file(places[0] / "README.txt", std::string("not a skin"));

    const std::vector<std::string> names = hero_skins(places);
    CHECK((names == std::vector<std::string>{"Black Suit", "No ini", "Perch\xC3\xA9 No", "Unknown"}));

    const auto black = hero_skin(places, "Black Suit");  // the data folder's goes over the one beside the program
    CHECK(black && black->costume == 1 && black->textures == "skins\\Black Suit");
    const auto accented = hero_skin(places, "Perch\xC3\xA9 No");  // its textures' folder in Windows' code page, as xport reads it
    CHECK(accented && accented->costume == 2 && std::filesystem::exists(places[0].parent_path() / accented->textures));
    CHECK(hero_skin(places, "No ini") && hero_skin(places, "No ini")->costume == 0);
    CHECK(hero_skin(places, "Unknown") && hero_skin(places, "Unknown")->costume == 0);

    CHECK(!hero_skin(places, ""));
    CHECK(!hero_skin(places, "Gone"));
    CHECK(!hero_skin(places, "Perch\xE9 No"));  // not UTF-8: no skin, and no exception on the game's thread
    CHECK(!hero_skin(places, "README.txt"));

    return test_result();
}
