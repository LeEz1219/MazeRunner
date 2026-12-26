#pragma once

#include "graphics/Renderer.hpp"
#include "simulation/Maze.hpp"
#include "ui/UiRenderer.hpp"
#include <future>

// The window owns a reusable menu renderer and at most one active maze renderer.
// Generation runs on a worker; every OpenGL operation stays on the window thread.
struct GameApplication {
    UiState ui;
    MonsterArt art;
    UiRenderer menu;
    std::unique_ptr<Maze> maze;
    std::unique_ptr<Renderer> renderer;
    std::future<std::unique_ptr<Maze>> generation;
    std::uint32_t initial_seed;
    std::mt19937 menu_rng;
    bool fixed_seed,quiet,verbose,first_game=true,reported=false;
    Millis last_console=-1000;
    // GLFW identifies the physical key. The maze schedules its repeat deadlines.
    std::vector<std::pair<int,Point>> held_keys;

    void release_hold();
    void release_key(int key);
    void press_move(int key,int dr,int dc);

    GameApplication(std::uint32_t seed,bool fixed,bool silent,bool detailed,Difficulty difficulty,
                    const MonsterArt& artwork = {});
    void finish_run();
    void discard_game();
    void begin_generation();
    void finish_generation(bool window_focused);
    void tick(Millis delta);
    void draw(int width,int height);
};
