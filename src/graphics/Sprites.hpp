#pragma once

#include "graphics/Geometry.hpp"

// Original twenty-pixel silhouettes are embedded so no texture files are needed.
inline constexpr PixelSprite KNIGHT_SPRITE{{
    "........RRRR........", ".......RRrrRR.......",
    "........SSSS........", ".......SLLLLS.......",
    "......SLLLLLLS......", "......SLKKKKLS......",
    "......SLKYYKLS......", ".......SLLLLS.......",
    "...A....SSSS....L...", "..AABBBSLLLS....L...",
    "..ABBAASLLLS...LLL..", "..ABBBASTTTS....L...",
    "..ABBAASBBBS...AAA..", "...AA..SBBBS....S...",
    ".......SBBBS........", ".......SSSSS........",
    ".......SL.SL........", ".......SL.SL........",
    "......SSS.SSS.......", "......KKK.KKK......."
}};
inline constexpr PixelSprite GOBLIN_SPRITE{{
    "....................", "...G............G...",
    "...GG..........GG...", "...gGG..GGGG..GGg...",
    "....gGGGGGGGGGGg....", ".....GGGGGGGGGG.....",
    ".....GEEGGGGEEG.....", ".....GKKGGGGKKG.....",
    "......GGWWWWGG......", "......gGKKKKGg......",
    "....GGggGGGGggGG....", "...GGGTTTTTTTTGGG...",
    "...gGGTTTTTTTTGGg...", "....ggTTAAAATTgg....",
    "......TTTTTTTT......", "......gggggggg......",
    "......GGG..GGG......", "......gGG..GGg......",
    ".....WWWW..WWWW.....", "...................."
}};
inline constexpr PixelSprite DEMON_SPRITE{{
    "....W..........W....", "...WW..........WW...",
    "...WPP........PPW...", "...pPPPPPPPPPPPPp...",
    "....PPPPPPPPPPPP....", ".....PEEPPPPEEP.....",
    ".....PKKPPPPKKP.....", "......PPWWWWPP......",
    "......PPKRRKPP......", "....PPppWWWWppPP....",
    "...PPPppPPPPppPPP...", "..pPPPppPPPPppPPPp..",
    "..pPP.ppPPPPpp.PPp..", "...WW.ppPPPPpp.WW...",
    "......pppppppp......", "......PPP..PPP......",
    "......pPP..PPp......", ".....WWW....WWW.....",
    "....................", "...................."
}};
inline constexpr PixelSprite WRAITH_SPRITE{{
    "....................", "........CCCC........",
    ".......CCCCCC.......", "......CCLLLLCC......",
    ".....CCLLLLLLCC.....", ".....CCEECCEECC.....",
    ".....CCKKCCKKCC.....", "......CCCCCCCC......",
    "......CCCKKCCC......", "....CCCCCKKCCCCC....",
    "...CCCDCCCCCCDCCC...", "...CCDCCCCCCCCDCC...",
    "....CDCCCCCCCCDC....", ".....DCCCCCCCCD.....",
    ".....DCCCCCCCCD.....", ".....DCCC..CCCD.....",
    "......CC....CC......", "......C......C......",
    "....................", "...................."
}};
inline constexpr PixelSprite SKELETON_SPRITE{{
    "....................", ".......WWWWWW.......",
    "......WLLLLLLW......", ".....WLLLLLLLLW.....",
    "....WLKEELLEEKLW....", "....WLKKKLLKKKLW....",
    ".....WLLLLLLLLW.....", ".....WWLKLLKLWW.....",
    "......WLWLWLW.......", ".........WW.........",
    "....WW..LWWL..WW....", "...WW..WWWWWW..WW...",
    "....W...LWWL...W....", "...WW..WWWWWW..WW...",
    "....W...LWWL...W....", ".......WWWWWW.......",
    ".......WL..LW.......", ".......WL..LW.......",
    ".......WL..LW.......", ".....WWWW..WWWW....."
}};
inline constexpr PixelSprite SLIME_SPRITE{{
    "....................", "....................",
    "....................", "....................",
    "....................", "....................",
    ".......GGGGGG.......", ".....GGLLLGGGGG.....",
    "....GLLLLGGGGGGG....", "...GGLLGGGGGGGGGG...",
    "...GGGGGGGGGGGGGG...", "..GGGEEGGGGEEGGGGG..",
    "..GGGKKGGGGKKGGGGG..", ".GGGGGGGGGGGGGGGGGG.",
    ".GGGGGGGKKGGGGGGGGG.", ".gGGGGGGGGGGGGGGGGg.",
    ".ggGGGGGGGGGGGGGGgg.", ".gggGGGGGGGGGGGGggg.",
    "..gggggggggggggggg..", ".gggggggggggggggggg."
}};
inline constexpr PixelSprite BAT_SPRITE{{
    "....................", "....................",
    "...P............P...", "...PP..........PP...",
    "P.PP..PP....PP..PP.P", "PP.PPPPP....PPPPP.PP",
    "PPP.PPPPPPPPPPPP.PPP", "PPPPPppPEEPPppPPPPP.",
    "PPPPpppPKKPPpppPPPP.", "PPPppppPPWWPppppPPP.",
    "PPpppppPPPPppppppPP.", "PppppppPPPPpppppppP.",
    "Ppp.PppPPPPppP.pppP.", ".P....PpPPPPpP....P.",
    ".....P..pppp..P.....", "........pppp........",
    "........pppp........", "........W..W........",
    "....................", "...................."
}};
inline constexpr PixelSprite SPIDER_SPRITE{{
    "....................", "...A............A...",
    "...AA..........AA...", "....AA..rrrr..AA....",
    ".....AArrrrrrAA.....", ".A....rrRRRRrr....A.",
    ".AA...rRRRRRRr...AA.", "..AAA.rRRRRRRr.AAA..",
    "....AArrRRRRrrAA....", "......rrrrrrrr......",
    "...AAAArREErRAAAA...", "..AA..rREEEEr..AA...",
    "..AA...rRKKRr...AA..", "..A....rrrrrr....A..",
    "....AAT..TT..TAA....", "....AA...TT...AA....",
    "....AA........AA....", "....A..........A....",
    "....................", "...................."
}};
inline constexpr PixelSprite GOLEM_SPRITE{{
    "....................", "......SSSSSSSS......",
    "......SLLLLLLS......", "......SSESSESS......",
    "......SSESSESS......", "......SSSSSSSS......",
    "......SSSLLSSS......", "..SSSSSSSSSSSSSSSS..",
    "..SLLLSSLLLLSSLLLS..", "..SLLLSSSCCSSSLLLS..",
    "..SLLLSSCCCCSSLLLS..", "..SSSSSSSCCSSSSSSS..",
    "..SSSSSSLLLLSSSSSS..", "..SSSSSSSSSSSSSSSS..",
    ".SSSS..SSSSSS..SSSS.", ".....SSSSSSSSSS.....",
    ".....SLLS..SLLS.....", ".....SLLS..SLLS.....",
    ".....SSSS..SSSS.....", "...SSSSSS..SSSSSS..."
}};
inline constexpr PixelSprite EVIL_EYE_SPRITE{{
    "....................", "......pppppppp......",
    ".....ppWWWWWWpp.....", "....pWWRWWWWRWp.....",
    "....pWWWWWWWWWWp....", "...pWRWWEEEEWWRWp...",
    "...pWWWEEEEEEWWWp...", "...pWWWEEKKKKWWWp...",
    "...pWWWEEKKKKWWWp...", "...pWRWWEEEEWWRWp...",
    "....pWWWWWWWWWWp....", "....pWWRWWWWRWp.....",
    ".....ppWWWWWWpp.....", "......pppppppp......",
    ".....P..P..P..P.....", ".....P..P..P..P.....",
    "....P...P..P...P....", "...P....P..P....P...",
    "...PP...P..P...PP...", ".......PP..PP......."
}};
inline constexpr PixelSprite MUSHROOM_SPRITE{{
    "....................", ".......RRRRRR.......",
    ".....RRRWWRRRRR.....", "....RRRWWRRRRRRR....",
    "...RRRRRRRRRWWRRR...", "..RRRWWRRRRWWRRRRR..",
    "..RRRWWRRRRRRRRRRR..", ".rRRRRRRRWWRRRRRRRr.",
    ".rrRRRRRRWWRRRRRRrr.", ".rrrrrrrrrrrrrrrrrr.",
    ".....TTWWWWWWTT.....", "......WWWWWWWW......",
    "......WEEWWEEW......", "......WKKWWKKW......",
    "......WWWWWWWW......", "......WWKWWKWW......",
    ".......WWWWWW.......", "......TWWWWWWT......",
    ".....TTWWWWWWTT.....", "....TTTTTTTTTTTT...."
}};
inline constexpr PixelSprite EXIT_SPRITE{{
    ".......AAAAAA.......", ".....AAGGGGGGAA.....",
    "....AGggggggggGA....", "...AGgg......ggGA...",
    "...AGg........gGA...", "..AGg..........gGA..",
    "..AGg..........gGA..", "..AGg..........gGA..",
    "..AGg....GG....gGA..", "..AGg...GggG...gGA..",
    "..AGg....GG....gGA..", "..AGg..........gGA..",
    "..AGg..........gGA..", "..AGg..........gGA..",
    "..AGg..........gGA..", "..AGg..........gGA..",
    "..AGg..........gGA..", "..AGGGGGGGGGGGGGGA..",
    "..AAAAAAAAAAAAAAAA..", "...................."
}};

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
