#include "graphics/Renderer.hpp"
#include "graphics/Shaders.hpp"
#include "graphics/Sprites.hpp"
#include "simulation/Maze.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

/// Release partially initialized handles as well as a complete renderer.
void Renderer::release() {
    glDeleteVertexArrays(2,vaos.data()); glDeleteBuffers(2,buffers.data());
    if (program) glDeleteProgram(program);
    vaos={}; buffers={}; program=0;
}

/// Upload immutable wall geometry once; reserve the second batch for sprites
/// and the complete route. No image loading libraries or asset paths are used.
Renderer::Renderer(const Maze& maze) {
    auto terrain=build_wall_mesh(maze);
    dynamic_vertices.reserve((MAX_MONSTERS+2)*20*20*6);
    try {
        program=create_shader_program();
        projection_location=glGetUniformLocation(program,"viewProjection");
        if (projection_location<0) throw std::runtime_error("Renderer projection uniform is unavailable.");
        glGenVertexArrays(2,vaos.data()); glGenBuffers(2,buffers.data());
        for (int i=0;i<2;++i) {
            glBindVertexArray(vaos[i]); glBindBuffer(GL_ARRAY_BUFFER,buffers[i]);
            glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,r)));
            glEnableVertexAttribArray(1);
        }
        glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);
        glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(terrain.size()*sizeof(Vertex)),terrain.data(),GL_STATIC_DRAW);
        terrain_vertices=static_cast<GLsizei>(terrain.size()); glBindVertexArray(0);
        if (glGetError()!=GL_NO_ERROR) throw std::runtime_error("Unable to allocate maze graphics buffers.");
    } catch (...) { release(); throw; }
}

/// Delete graphics resources before the window's context is destroyed.
Renderer::~Renderer() { release(); }

/// Adjust only the camera; zoom follows the knight and never pauses gameplay.
void Renderer::change_zoom(double wheel_steps) {
    zoom=std::clamp(zoom*std::pow(1.25f,float(std::clamp(wheel_steps,-4.0,4.0))),1.0f,64.0f);
}

/// Return to the complete-maze view, including entrance and exit.
void Renderer::reset_view() { zoom=1.0f; }

/// Expose the current visual zoom for rendering regression tests.
float Renderer::zoom_factor() const { return zoom; }

/// Draw a depth-tested scene into any current OpenGL framebuffer. Keeping
/// window access outside this function also permits real offscreen rendering.
void Renderer::draw(int width, int height, const Maze& maze, int viewport_y) {
    if (width<=0 || height<=0) return;
    auto projection=scene_projection(maze,width,height,zoom);
    glViewport(0,viewport_y,width,height);
    glClearColor(0,0,0,1); glClearDepth(1.0);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE);
    glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_MULTISAMPLE); glDisable(GL_DITHER);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(program); glUniformMatrix4fv(projection_location,1,GL_FALSE,projection.data());
    glBindVertexArray(vaos[0]); glDrawArrays(GL_TRIANGLES,0,terrain_vertices);

    dynamic_vertices.clear(); append_route(dynamic_vertices,maze);
    append_sprite(dynamic_vertices,maze.terrain.point(maze.terrain.exit_cell),EXIT_SPRITE);
    if (previous_monsters.size()!=maze.monsters.size()) {
        previous_monsters.assign(maze.monsters.size(),-1);
        monster_mirrored.assign(maze.monsters.size(),0);
    }
    for (std::size_t i=0;i<maze.monsters.size();++i) {
        const auto& monster=maze.monsters[i]; Point p=maze.terrain.point(monster.cell);
        if (previous_monsters[i]>=0 && previous_monsters[i]!=monster.cell) {
            int dc=p.c-maze.terrain.point(previous_monsters[i]).c;
            if (dc) monster_mirrored[i]=dc<0;
        }
        previous_monsters[i]=monster.cell;
        const auto& appearance=monster_appearance(monster.id);
        const PixelSprite& sprite=appearance.sprite;
        float lift=appearance.hovering ? 0.014f*(1.0f+std::sin(float(maze.now%100000)/300.0f+float(monster.id))) : 0.0f;
        bool scanning = maze.now < monster.scan_until && monster.state == MonsterState::Searching;
        if (scanning && monster.gaze >= 2) monster_mirrored[i] = monster.gaze == 2;
        append_sprite(dynamic_vertices,p,sprite,monster_mirrored[i]!=0,monster.state==MonsterState::Hunting,lift,
                      monster.state==MonsterState::Searching);
        if (scanning) {
            float x = p.c + 0.5f + (monster.gaze == 2 ? -0.45f : monster.gaze == 3 ? 0.45f : 0);
            float y = p.r + 0.5f + (monster.gaze == 0 ? -0.45f : monster.gaze == 1 ? 0.45f : 0);
            append_quad(dynamic_vertices,{x-.06f,y,0.12f},{x,y+.06f,0.12f},
                        {x+.06f,y,0.12f},{x,y-.06f,0.12f},{1.0f,0.68f,0.19f});
        }
    }
    Point player=maze.terrain.point(maze.player);
    if (previous_player>=0 && previous_player!=maze.player) {
        int dc=player.c-maze.terrain.point(previous_player).c;
        if (dc) player_mirrored=dc<0;
        player_moved_at=maze.now;
    }
    previous_player=maze.player;
    append_actor_ring(dynamic_vertices,player,{0.31f,0.53f,0.95f});
    float step_lift=maze.now-player_moved_at<160 && (maze.now/80)%2 ? 0.015f : 0.0f;
    append_sprite(dynamic_vertices,player,KNIGHT_SPRITE,player_mirrored,false,step_lift);

    glBindVertexArray(vaos[1]); glBindBuffer(GL_ARRAY_BUFFER,buffers[1]);
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(dynamic_vertices.size()*sizeof(Vertex)),dynamic_vertices.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(dynamic_vertices.size()));
    glBindVertexArray(0);
}
