#include "app/GameApplication.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <stdexcept>

/// Forget any held direction (pause, focus loss, auto-solve, new game).
void GameApplication::release_hold() {
    held_keys.clear();
    if (maze) maze->cancel_held_move();
}

/// Lift one key. Its direction stays held while an alternate key (W and Up) is still down.
void GameApplication::release_key(int key) {
    auto found=std::find_if(held_keys.begin(),held_keys.end(),[key](const auto& held){return held.first==key;});
    if(found==held_keys.end())return;
    const Point step=found->second;
    held_keys.erase(found);
    const bool still_held=std::any_of(held_keys.begin(),held_keys.end(),[step](const auto& held){return held.second==step;});
    if (!maze) return;
    if (!still_held) {
        maze->release_held_move(step.r,step.c);
        return;
    }
    // An older alias can have lower priority than a different held direction.
    for (const auto& entry : held_keys) maze->prioritize_held_move(entry.second);
}

/// Move immediately and start the hold timer for this key.
void GameApplication::press_move(int key,int dr,int dc) {
    if(!maze||maze->auto_solve||maze->outcome!=Outcome::Playing)return;
    held_keys.erase(std::remove_if(held_keys.begin(),held_keys.end(),[key](const auto& held){return held.first==key;}),held_keys.end());
    held_keys.emplace_back(key,Point{dr,dc});
    maze->begin_held_move(dr, dc);
    if (maze->outcome != Outcome::Playing) finish_run();
}

/// Initialize visible defaults; CLI difficulty only preselects its menu card.
GameApplication::GameApplication(std::uint32_t seed,bool fixed,bool silent,bool detailed,Difficulty difficulty,
                                 const MonsterArt& artwork)
    :art(artwork),menu(art),initial_seed(seed),menu_rng(seed^0x9e3779b9u),fixed_seed(fixed),quiet(silent),verbose(detailed) {
    ui.form.difficulty=difficulty;
}

/// Release the old map once its player explicitly returns to setup.
void GameApplication::discard_game() { renderer.reset();maze.reset();reported=false;last_console=-1000;release_hold(); }

/// Start a generation job from a validated immutable snapshot of the form.
void GameApplication::begin_generation() {
    if(generation.valid()||ui.screen!=Screen::Loading)return;
    int rows=0,cols=0,count=0;
    if(!ui.form.values(rows,cols,count)) {ui.show(Screen::Setup);return;}
    discard_game();
    std::uint32_t seed=first_game||fixed_seed?initial_seed:menu_rng();
    first_game=false;
    Difficulty difficulty=ui.form.difficulty;
    auto* logs=quiet?nullptr:&std::cout;bool detailed=verbose;
    generation=std::async(std::launch::async,[rows,cols,count,seed,difficulty,logs,detailed] {
        auto generated=std::make_unique<Maze>(rows,cols,seed,logs,difficulty);
        generated->verbose_logs=detailed;generated->generate(count);return generated;
    });
}

/// Install a finished map on the GL thread and surface generation errors in UI.
void GameApplication::finish_generation(bool window_focused) {
    if(!generation.valid()||generation.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
    try {
        auto created=generation.get();auto graphics=std::make_unique<Renderer>(*created,art,ui.form.theme);
        maze=std::move(created);renderer=std::move(graphics);
        if(!quiet)std::cout<<maze->configuration_summary()<<'\n';
        ui.show(window_focused?Screen::Playing:Screen::Paused);
    } catch(const std::exception& error) {
        discard_game();ui.show(Screen::Setup);
        ui.message="COULD NOT CREATE MAZE. TRY A SMALLER SIZE.";
        std::cerr<<"Maze setup failed: "<<error.what()<<'\n';
    }
}

/// Publish a completed move before another event in the same poll can pause it.
void GameApplication::finish_run() {
    release_hold();
    if (!reported && !quiet)
        std::cout << '\n' << outcome_name(maze->outcome) << " | Manual steps: " << maze->manual_steps
                  << " | Auto steps: " << maze->automatic_steps << " | Time: "
                  << std::fixed << std::setprecision(2) << maze->elapsed_ms / 1000.0 << " s\n";
    reported = true;
    ui.show(Screen::Result);
}

/// Freeze simulation while menus are open, and report outcomes through both UI and logs.
void GameApplication::tick(Millis delta) {
    if(ui.screen!=Screen::Playing||!maze) {release_hold();return;}
    maze->advance_to(maze->now + std::max<Millis>(0, delta));
    if (maze->outcome != Outcome::Playing) finish_run();
    else if(maze->now-last_console>=1000) {maze->log_status();last_console=maze->now;}
}

/// Keep the map clear of the top controls and bottom keyboard legend.
void GameApplication::draw(int width,int height) {
    if(width<=0||height<=0)return;
    if(maze&&renderer&&ui.screen!=Screen::Setup&&ui.screen!=Screen::Loading) {
        UiTransform t(width,height);
        int bottom=int(t.y+702*t.scale),top=int(t.y+94*t.scale);
        renderer->draw(width,std::max(1,bottom-top),*maze,height-bottom);
    }
    menu.draw(width,height,ui,maze.get());
}
