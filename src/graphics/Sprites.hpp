#pragma once

#include "graphics/Geometry.hpp"

#include "graphics/EmbeddedSprites.hpp"

// Stable spawn IDs select distinct silhouettes; appearance never changes AI rules.
struct MonsterAppearance {
    std::string_view name;
    const PixelSprite& sprite;
    bool hovering;
};
inline constexpr std::array<MonsterAppearance, 10> MONSTER_APPEARANCES{{
    {"Goblin", GOBLIN_SPRITE, false},
    {"Demon", DEMON_SPRITE, false},
    {"Wraith", WRAITH_SPRITE, true},
    {"Skeleton", SKELETON_SPRITE, false},
    {"Slime", SLIME_SPRITE, false},
    {"Bat", BAT_SPRITE, true},
    {"Spider", SPIDER_SPRITE, false},
    {"Stone golem", GOLEM_SPRITE, false},
    {"Evil eye", EVIL_EYE_SPRITE, true},
    {"Mushroom", MUSHROOM_SPRITE, false}
}};
static_assert(MONSTER_APPEARANCES.size() >= MAX_MONSTERS,
              "Every supported monster needs its own appearance.");

/// Resolve a spawn's appearance without consuming any simulation randomness.
inline const MonsterAppearance& monster_appearance(int id) {
    return MONSTER_APPEARANCES[static_cast<unsigned>(id) % MONSTER_APPEARANCES.size()];
}

/// Reject malformed sprite dimensions or unknown palette entries at compile time.
inline constexpr bool valid_sprite(const PixelSprite& sprite) {
    constexpr std::string_view palette = ".KSLWYABRrTGgPpCDE";
    for (auto row : sprite) {
        if (row.size() != sprite.size()) return false;
        for (char pixel : row) if (palette.find(pixel) == std::string_view::npos) return false;
    }
    return true;
}

/// Validate all registered creature art, including future additions.
inline constexpr bool valid_monster_sprites() {
    for (const auto& appearance : MONSTER_APPEARANCES)
        if (!valid_sprite(appearance.sprite)) return false;
    return true;
}
static_assert(valid_sprite(KNIGHT_SPRITE) && valid_sprite(EXIT_SPRITE) &&
              valid_monster_sprites(), "Sprites must use twenty-pixel rows and valid palette entries.");
