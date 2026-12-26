#pragma once

#include "graphics/Geometry.hpp"
#include "graphics/MonsterArt.hpp"
#include "graphics/Themes.hpp"
#include <GL/glew.h>

// Own GPU resources only while their OpenGL context remains current. All camera,
// facing and animation state belongs to the renderer, independent of Maze.
class Renderer {
    MonsterArt art;
    Theme theme;
    bool custom_gate;
    GLuint program = 0;
    GLint projection_location = -1, mode_location = -1;
    std::array<GLuint,2> vaos{}, buffers{}, textures{};
    std::vector<Vertex> dynamic_vertices;
    std::vector<Vertex> state_vertices;
    float zoom = 1.0f;
    int previous_player = -1;
    bool player_mirrored = false;
    Millis player_moved_at = -NEVER;
    std::vector<int> previous_monsters;
    std::vector<unsigned char> monster_mirrored;

    void release();

public:
    explicit Renderer(const Maze& maze, const MonsterArt& artwork = {}, Theme theme = Theme::Moonkeep);
    /// GPU object ownership cannot be copied.
    Renderer(const Renderer&)=delete;
    /// GPU object ownership cannot be assigned.
    Renderer& operator=(const Renderer&)=delete;
    ~Renderer();

    void change_zoom(double wheel_steps);
    void reset_view();
    float zoom_factor() const;

    void draw(int width, int height, const Maze& maze, int viewport_y = 0);
};
