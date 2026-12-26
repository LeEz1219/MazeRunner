#pragma once

#include "graphics/Geometry.hpp"

// Presentation-only. Theme IDs also define the order of the web menu.
enum class Theme { Moonkeep, NeonEclipse, SakuraMoon, Frostwatch, EmberCrown, SunkenKeep, Count };
struct ThemeInfo {
    const char* name;
    RGB background, panel, text, muted, edge, action, route, hunt, light;
    int width, height;
};

const ThemeInfo& theme_info(Theme theme);
std::vector<unsigned char> theme_tiles(Theme theme);
std::vector<unsigned char> theme_menu(Theme theme);
