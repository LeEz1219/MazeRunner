// Browser adapter for the same Maze session used by the native game.
// No independent AI, collision handling, pathfinding or random generator.
#include "simulation/Maze.hpp"
#include "graphics/Renderer.hpp"
#include "ui/UiRenderer.hpp"
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
#include <memory>
#include <vector>

namespace {
std::unique_ptr<Maze> session;
std::vector<int> frame;
std::unique_ptr<Renderer> renderer;
std::unique_ptr<UiRenderer> menu;
UiState ui;

// Index zero represents no button. The rest correspond to the accessible
// browser controls in game.js. UiState owns the labels and positions.
constexpr Control buttons[] = {Control::None, Control::AutoSolve, Control::Pause,
    Control::Resume, Control::Again, Control::Setup, Control::Quit};
Control button(unsigned id) {
    return id < std::size(buttons) ? buttons[id] : Control::None;
}
}

extern "C" {
// Node's simulation tests have no canvas. Only browser sessions create a GPU context.
EMSCRIPTEN_KEEPALIVE int mr_init() {
    if (menu) return 1;
    EmscriptenWebGLContextAttributes a;
    emscripten_webgl_init_context_attributes(&a);
    a.majorVersion = 2;
    a.alpha = a.antialias = false;
    a.depth = a.preserveDrawingBuffer = true;
    auto ctx = emscripten_webgl_create_context("#board", &a);
    if (ctx <= 0 || emscripten_webgl_make_context_current(ctx) != EMSCRIPTEN_RESULT_SUCCESS)
        return 0;
    try {
        menu = std::make_unique<UiRenderer>();
        return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        emscripten_webgl_destroy_context(ctx);
        return 0;
    }
}

EMSCRIPTEN_KEEPALIVE int mr_set_theme(unsigned id) {
    if (id >= static_cast<unsigned>(Theme::Count)) return 0;
    ui.form.theme = static_cast<Theme>(id);
    return 1;
}

EMSCRIPTEN_KEEPALIVE void mr_discard() {
    renderer.reset();
    session.reset();
}

EMSCRIPTEN_KEEPALIVE float mr_zoom(double steps) {
    if (!renderer) return 1;
    if (steps == 0) renderer->reset_view();
    else renderer->change_zoom(steps);
    return renderer->zoom_factor();
}

// Match GameApplication::draw, including its logical HUD margins. On small
// screens the touch controls live outside the viewport and use the full scene.
EMSCRIPTEN_KEEPALIVE void mr_draw(int width, int height, int screen, int compact,
                                  unsigned focus, unsigned hover, unsigned pressed) {
    if (!menu || width <= 0 || height <= 0) return;
    if (ui.screen != static_cast<Screen>(screen)) ui.show(static_cast<Screen>(screen));
    ui.focus = button(focus);
    ui.hover = button(hover);
    ui.pressed = button(pressed);
    if (ui.screen != Screen::Loading && renderer) {
        if (compact) {
            renderer->draw(width, height, *session);
            return;
        }
        UiTransform t(width, height);
        int bottom = int(t.y + 702*t.scale), top = int(t.y + 94*t.scale);
        renderer->draw(width, std::max(1, bottom-top), *session, height-bottom);
    }
    menu->draw(width, height, ui, session.get());
}

// Resolve hit areas from the same native widgets as the last rendered frame.
EMSCRIPTEN_KEEPALIVE const float* mr_box(unsigned id, int width, int height) {
    static float box[4];
    const UiTransform t(width, height);
    for (const auto& w : ui.widgets(session.get())) {
        if (w.id != button(id)) continue;
        box[0] = t.x + w.box.x*t.scale;
        box[1] = t.y + w.box.y*t.scale;
        box[2] = w.box.w*t.scale;
        box[3] = w.box.h*t.scale;
        return box;
    }
    return nullptr;
}

EMSCRIPTEN_KEEPALIVE const char* mr_start(int w, int h, int count, int level, std::uint32_t seed) {
    if (level < 0 || level > 2 || count < 0 || count > MAX_MONSTERS ||
        w < 5 || h < 5 || w > MAX_MAZE_DIMENSION || h > MAX_MAZE_DIMENSION) return nullptr;
    try {
        auto next = std::make_unique<Maze>(h, w, seed, nullptr, static_cast<Difficulty>(level));
        next->generate(count);
        if (menu) renderer = std::make_unique<Renderer>(*next,MonsterArt{},ui.form.theme);
        session = std::move(next);
        return session->terrain.grid.data();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return nullptr;
    }
}

EMSCRIPTEN_KEEPALIVE void mr_tick(int milliseconds) {
    if (session && session->timer_started && milliseconds > 0 && milliseconds <= 250)
        session->advance_to(session->now + milliseconds);
}

EMSCRIPTEN_KEEPALIVE void mr_press(int dr, int dc) {
    if (session && dr >= -1 && dr <= 1 && dc >= -1 && dc <= 1)
        session->begin_held_move(dr, dc);
}

EMSCRIPTEN_KEEPALIVE void mr_release() {
    if (session) session->cancel_held_move();
}

EMSCRIPTEN_KEEPALIVE void mr_lift(int dr, int dc) {
    if (session) session->release_held_move(dr, dc);
}

EMSCRIPTEN_KEEPALIVE void mr_prioritize(int dr, int dc) {
    if (session) session->prioritize_held_move({dr, dc});
}

EMSCRIPTEN_KEEPALIVE void mr_auto() {
    if (session) session->set_auto_solve(!session->auto_solve);
}

// A single transient int32 view. The caller consumes it before the next
// module call. Grid bytes remain valid until the next successful mr_start.
EMSCRIPTEN_KEEPALIVE const int* mr_frame() {
    if (!session) return nullptr;
    const Maze& m = *session;
    frame.clear();
    frame.insert(frame.end(), {
        m.terrain.cols, m.terrain.rows, m.player, m.terrain.exit_cell,
        static_cast<int>(m.outcome), static_cast<int>(m.elapsed_ms),
        m.manual_steps, m.automatic_steps, m.timer_started, m.auto_solve,
        m.menace(), m.route_progress_percent(), m.overlay_avoids_monsters,
        static_cast<int>(m.monsters.size()), static_cast<int>(m.solution_overlay.size())
    });
    for (const auto& monster : m.monsters)
        frame.insert(frame.end(), {monster.id, monster.cell, static_cast<int>(monster.state),
                                  monster.sighted, monster.scan_until > m.now});
    for (auto p : m.solution_overlay) frame.push_back(m.terrain.id(p));
    return frame.data();
}
}
