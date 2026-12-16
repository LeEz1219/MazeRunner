#include "art/Import.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace monster_art {
namespace {
std::uint32_t packed(RGB color) {
    auto channel=[](float x){ return std::uint32_t(std::lround(x * 255)); };
    return (channel(color.r) << 16) | (channel(color.g) << 8) | channel(color.b);
}
const auto& palette() {
    static const auto values = [] {
        std::array<std::uint32_t, symbols.size()> table{};
        for (std::size_t i = 0; i < table.size(); ++i)
            table[i] = packed(sprite_color(symbols[i],false));
        return table;
    }();
    return values;
}
std::string hex(std::uint32_t rgb) {
    std::ostringstream s;
    s << "#" << std::uppercase << std::hex << std::setfill('0') << std::setw(6) << rgb;
    return s.str();
}
char match(std::uint32_t rgb, int tolerance) {
    const auto& colors=palette();
    for (std::size_t i=0; i<colors.size(); ++i) {
        bool matches=true;
        for (auto shift : {0,8,16})
            matches &= std::abs(int((colors[i]>>shift)&255)-int((rgb>>shift)&255)) <= tolerance;
        if (matches) return symbols[i];
    }
    return 0;
}
}
std::string lower(std::string s) {
    for (auto& c : s) c=char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
void Policy::warn(const std::string& text) {
    if (strict) throw std::runtime_error(text);
    if (notes.size()<10 && std::find(notes.begin(),notes.end(),text)==notes.end()) notes.push_back(text);
}
char Policy::material(std::uint32_t rgb,const std::string& where,char layer) {
    const auto exact=match(rgb,0);
    if (layer && layer!=exact) {
        warn(where+" uses "+hex(rgb)+" but its layer specifies "+layer+
             ". Preview follows the layer. Change the fill or rename the layer.");
        return layer;
    }
    if (exact) return exact;
    if (rgb==packed(sprite_color('E',true)) || rgb==packed(sprite_color('E',false,true))) {
        warn("State preview eyes converted to E. Export gold #FFD43B eyes.");
        return 'E';
    }
    if (auto nearest=match(rgb,2)) {
        warn(where+" rounded "+hex(rgb)+" to material "+nearest+". Use the exact sRGB swatch.");
        return nearest;
    }
    throw std::runtime_error(where+" has an unsupported color "+hex(rgb)+".");
}
char symbol(std::uint32_t rgb,const std::string& where) {
    return Policy{true,{}}.material(rgb,where);
}
}
