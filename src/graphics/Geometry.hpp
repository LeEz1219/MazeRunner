#pragma once

#include "core/Types.hpp"
#include <array>
#include <string_view>
#include <vector>

class Maze;
using PixelSprite = std::array<std::string_view, 20>;

// Presentation geometry uses world coordinates (column, row, height). It never
// consumes the simulation RNG or changes gameplay state.
struct Vertex { float x, y, z, r, g, b; };
struct RGB { float r, g, b; };
struct Vec3 { float x, y, z; };
constexpr float WALL_HEIGHT = 0.38f;
constexpr float VIEW_COS = 0.906307787f, VIEW_SIN = 0.422618262f;

RGB shade(RGB color, float amount);
void append_quad(std::vector<Vertex>& vertices, Vec3 a, Vec3 b, Vec3 c, Vec3 d, RGB color);
void append_floor_rect(std::vector<Vertex>& vertices, float x0, float y0, float x1, float y1, float height, RGB color);
std::vector<unsigned char> build_tile_map(const Maze& maze, bool themed_gate=true);
RGB sprite_color(char pixel, bool hunting, bool searching = false);
void append_sprite(std::vector<Vertex>& vertices, Point cell, const PixelSprite& sprite,
                   bool mirror = false, bool hunting = false, float lift = 0.0f, bool searching = false);
void append_actor_ring(std::vector<Vertex>& vertices, Point cell, RGB color);
std::array<float,16> scene_projection(const Maze& maze, int width, int height, float zoom=1.0f);
void append_route(std::vector<Vertex>& vertices, const Maze& maze, RGB color, float pitch);
