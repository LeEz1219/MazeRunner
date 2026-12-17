// Browser adapter for the same Maze session used by the native game.
// No independent AI, collision handling, pathfinding or random generator.
#include "simulation/Maze.hpp"
#include <emscripten/emscripten.h>
#include <memory>
#include <vector>

namespace {
std::unique_ptr<Maze> session;
std::vector<int> frame;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* mr_start(int w, int h, int count, int level, std::uint32_t seed) {
    if (level < 0 || level > 2 || count < 0 || count > MAX_MONSTERS ||
        w < 5 || h < 5 || w > MAX_MAZE_DIMENSION || h > MAX_MAZE_DIMENSION) return nullptr;
    try {
        auto next = std::make_unique<Maze>(h, w, seed, nullptr, static_cast<Difficulty>(level));
        next->generate(count);
        session = std::move(next);
        return session->terrain.grid.data();
    } catch (const std::exception&) {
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
