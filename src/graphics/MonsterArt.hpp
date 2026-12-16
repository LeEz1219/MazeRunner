#pragma once

#include "graphics/Sprites.hpp"
#include <filesystem>
#include <memory>

namespace monster_art {
inline constexpr std::array<std::string_view, MAX_MONSTERS> names{{
    "goblin", "demon", "wraith", "skeleton", "slime", "bat", "spider",
    "stone-golem", "evil-eye", "mushroom"
}};
constexpr int side = 20;
using Drawing = std::array<std::array<char, side>, side>;
using Collection = std::array<Drawing, names.size() + 2>;
inline constexpr std::size_t knight = names.size(), exit_slot = knight + 1;
inline constexpr std::size_t count = exit_slot + 1;
inline constexpr std::string_view slot_name(std::size_t i) {
    return i < names.size() ? names[i] : i == knight ? "knight" : "exit";
}
static_assert(side == std::tuple_size<PixelSprite>::value);
static_assert(names.size() == MONSTER_APPEARANCES.size());
}

// Shared immutable pixel storage travels with the menu and game renderers.
// A default catalog uses the compiled art, including in builds without import support.
class MonsterArt {
    std::shared_ptr<const monster_art::Collection> drawings;
    PixelSprite view(std::size_t slot) const {
        if (!drawings) {
            if (slot == monster_art::knight) return KNIGHT_SPRITE;
            if (slot == monster_art::exit_slot) return EXIT_SPRITE;
            return MONSTER_APPEARANCES.at(slot).sprite;
        }
        const auto& pixels = drawings->at(slot);
        PixelSprite result{};
        for (std::size_t i = 0; i < pixels.size(); ++i)
            result[i] = {pixels[i].data(), pixels[i].size()};
        return result;
    }
    friend struct ArtLoader;
public:
    static MonsterArt load(const std::filesystem::path& source);
    PixelSprite sprite(int id) const & {
        return view(static_cast<unsigned>(id) % monster_art::names.size());
    }
    PixelSprite knight() const & { return view(monster_art::knight); }
    PixelSprite exit() const & { return view(monster_art::exit_slot); }
    PixelSprite sprite(int) const && = delete;
    PixelSprite knight() const && = delete;
    PixelSprite exit() const && = delete;
};
