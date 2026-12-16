#include "graphics/MonsterArt.hpp"
#include "art/ArtLoader.hpp"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

template<class F> void reject(F fn, const char* name) {
    try { fn(); }
    catch (const std::runtime_error&) { return; }
    throw std::runtime_error(std::string("Should reject ") + name);
}

void check_state(const PixelSprite& sprite, bool hunting, bool searching) {
    std::vector<Vertex> roaming, other;
    append_sprite(roaming, {1, 1}, sprite);
    append_sprite(other, {1, 1}, sprite, false, hunting, 0, searching);
    require(other.size() == roaming.size(), "State changed the silhouette.");
    std::size_t i = 0;
    for (auto row : sprite) for (char pixel : row) {
        if (pixel == '.') continue;
        for (int v = 0; v < 6; ++v, ++i) {
            const auto& a = roaming.at(i);
            const auto& b = other.at(i);
            const bool changed = a.r != b.r || a.g != b.g || a.b != b.b;
            require(changed == (pixel == 'E'), "Only the reserved Eyes pixels may change.");
            require(a.x == b.x && a.y == b.y && a.z == b.z, "State moved a vertex.");
        }
    }
    require(i == other.size(), "Expected a quad per painted pixel.");
}
} // namespace

int main(int argc, char** argv) {
    try {
        const std::filesystem::path art = argc > 1 ? argv[1] : "art";
        const MonsterArt fallback;
        const auto png = MonsterArt::load(art / "PNG");
        const auto svg = MonsterArt::load(art.parent_path() / "design/masters");
        require(valid_sprite(png.knight()) && valid_sprite(png.exit()),"Invalid PNG props");
        require(svg.knight()==fallback.knight() && svg.exit()==fallback.exit(),"Embedded props differ");
        for(int id=0;id<MAX_MONSTERS;++id) {
            auto sprite=svg.sprite(id);
            require(sprite==fallback.sprite(id),"Master SVG and built-in sprites diverge");
            check_state(sprite,false,true);
            check_state(sprite,true,false);
        }
        auto one=ArtLoader::read(art/"Alternate/PNG/goblin.png",false);
        require(one.ok() && one.loaded()==1 && one.art.sprite(0)!=png.sprite(0),"Partial override");
        require(one.art.sprite(1)==fallback.sprite(1),"Unrelated sprite changed");
        auto copyOfOne=one.art;
        one.art=png;
        require(copyOfOne.sprite(0)!=one.art.sprite(0),"Catalog ownership");
        reject([&] { MonsterArt::load(art / "PNG/goblin.png"); }, "partial release");
        reject([] { monster_art::symbol(0xFFD43C, "test"); }, "off-palette");
        std::cout<<"PASS: PNG, SVG, generated defaults, independent catalogs and state colors.\n";
#ifdef MAZERUNNER_FIGMA
        const auto file=art/"MazeRunner-Monsters.fig";
        const auto original=MonsterArt::load(file);
        const auto blue=MonsterArt::load(art/"Examples/Blue-Goblin.fig");
        int changed = 0;
        for (int id = 0; id < MAX_MONSTERS; ++id) {
            auto a = original.sprite(id), b = blue.sprite(id);
            require(a == png.sprite(id), "Artwork differs at spawn " + std::to_string(id));
            require(valid_sprite(a) && valid_sprite(b), "Invalid dimensions or palette.");
            for (int y = 0; y < 20; ++y) for (int x = 0; x < 20; ++x) {
                const bool recolor = id == 0 && a[y][x] == 'G';
                require(b[y][x] == (recolor ? 'B' : a[y][x]), "Unexpected edit.");
                changed += recolor;
            }
            check_state(a, false, true);
            check_state(a, true, false);
        }
        require(changed > 0, "Example did not change the goblin.");
        auto copy = blue;
        require(copy.sprite(0) != original.sprite(0), "Independent catalogs interfered.");
        require(copy.sprite(MAX_MONSTERS) == copy.sprite(0), "Spawn IDs must wrap as before.");

        auto bytes = monster_art::read_canvas(file);
        monster_art::Collection candidate{};
        bytes.pop_back();
        reject([&] { monster_art::decode_frames(bytes, candidate); }, "a truncated canvas");
        bytes[0] = 0;
        reject([&] { monster_art::decode_frames(bytes, candidate); }, "a corrupt signature");
        reject([] { monster_art::symbol(0xFFD43C, "test"); }, "an off-palette color");
        require(blue.sprite(0) == copy.sprite(0), "A rejected file mutated an active catalog.");
        std::cout << "PASS: 4,000 pixels, 10 named monsters, 3 states, " << changed
                  << " edited goblin pixels, invalid inputs and independent catalogs.\n";
#endif
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
