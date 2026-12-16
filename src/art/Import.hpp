#pragma once

#include "graphics/MonsterArt.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace monster_art {
using Bytes = std::vector<std::uint8_t>;
using Notes = std::vector<std::string>;
inline constexpr std::string_view symbols = "KSLWYABRrTGgPpCDE";
struct Policy {
    bool strict;
    Notes notes;
    void warn(const std::string& text);
    char material(std::uint32_t rgb, const std::string& where, char layer = 0);
};

char symbol(std::uint32_t rgb, const std::string& where);
std::string lower(std::string text);
Drawing read_png(const Bytes& bytes, Policy& policy);
Drawing read_svg(const std::string& text, Policy& policy);
Bytes read_canvas(const std::filesystem::path& file);
void decode_frames(const Bytes& canvas, Collection& result);
}
