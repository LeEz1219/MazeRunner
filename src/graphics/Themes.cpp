#include "graphics/Themes.hpp"
#include <iterator>
#include <stdexcept>

namespace {
constexpr RGB rgb(unsigned value) {
    return {float(value >> 16) / 255, float((value >> 8) & 255) / 255, float(value & 255) / 255};
}

// The table order is shared with the setup form and art/Themes/tilesets.json.
constexpr ThemeInfo themes[] = {
    {"Moonkeep",     rgb(0x11142F), rgb(0x212543), rgb(0xFFF2D4), rgb(0xC3C1DA), rgb(0x555682), rgb(0xFFC05B), rgb(0x68C9FF), rgb(0xFF706D), rgb(0xFFA94A), 260,252},
    {"Neon Eclipse", rgb(0x110B2A), rgb(0x251343), rgb(0xF7EFFF), rgb(0xCCB9ED), rgb(0x7952AC), rgb(0xFF5CBF), rgb(0x55FCFF), rgb(0xFF6E58), rgb(0xFF3DC4), 416,148},
    {"Sakura Moon",  rgb(0x211735), rgb(0x392444), rgb(0xFFE9D5), rgb(0xE7CADF), rgb(0x905E80), rgb(0xFFA6BF), rgb(0xFBDD95), rgb(0xFF7759), rgb(0xFF8241), 256,240},
    {"Frostwatch",   rgb(0x061A30), rgb(0x113957), rgb(0xECFBFF), rgb(0xB0D6EF), rgb(0x397595), rgb(0x84FFDA), rgb(0xFFDA80), rgb(0xFF867A), rgb(0x56FFE6), 432,240},
    {"Ember Crown",  rgb(0x1C0D1A), rgb(0x371925), rgb(0xFFF1CE), rgb(0xE8BCAB), rgb(0x7F4241), rgb(0xFFB646), rgb(0xFFCC5F), rgb(0xFF5657), rgb(0xFF6924), 256,240},
    {"Sunken Keep",  rgb(0x041C2C), rgb(0x0C3147), rgb(0xEEFBFC), rgb(0xB6D5DF), rgb(0x306277), rgb(0xFFDA80), rgb(0x63F9F1), rgb(0xFF736F), rgb(0x4EF4F7), 256,240},
};
static_assert(std::size(themes)==size_t(Theme::Count));

struct PackedImage {
    const unsigned char *colors, *pixels;
    const unsigned short* strips;
    int count, span;
};
#include "graphics/ThemeData.hpp"
static_assert(std::size(atlasImages)==std::size(themes));

std::vector<unsigned char> unpack(const PackedImage& image) {
    std::vector<unsigned char> result;
    result.reserve(image.count*image.span*4);
    for(int i=0;i<image.count;++i) {
        auto strip=image.pixels+image.span*image.strips[i];
        for(int j=0;j<image.span;++j) {
            auto color=image.colors+4*strip[j];
            result.insert(result.end(),color,color+4);
        }
    }
    return result;
}
}

const ThemeInfo& theme_info(Theme theme) {
    if(size_t(theme)>=std::size(themes)) throw std::out_of_range("Unknown maze theme");
    return themes[size_t(theme)];
}

std::vector<unsigned char> theme_tiles(Theme theme) {
    theme_info(theme);
    return unpack(atlasImages[size_t(theme)]);
}

std::vector<unsigned char> theme_menu(Theme theme) {
#ifndef __EMSCRIPTEN__
    static_assert(std::size(menuImages)==std::size(themes));
    const auto& info=theme_info(theme);
    auto pixels=unpack(menuImages[size_t(theme)]);
    if(pixels.size()!=size_t(4*info.width*info.height)) throw std::runtime_error("Menu artwork size mismatch");
    return pixels;
#else
    // Browser setup uses the same PNGs in HTML, outside the game canvas.
    (void)theme;
    return {};
#endif
}
