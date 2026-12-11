#include "simulation/Maze.hpp"
#include <algorithm>
#include <stdexcept>

/// Generate until the selected profile's route-diversity requirement is met.
/// The RNG is seeded once, so a failed attempt produces a new maze on the retry.
/// Spawn monsters only after the topology passes validation.
void Maze::generate(int count) {
    if (count < 0 || count > MAX_MONSTERS)
        throw std::runtime_error("Monster count must be between 0 and 10.");
    rng.seed(seed);
    reset_game();
    int attempts = 0;
    for (;;) {
        ++attempts;
        std::fill(terrain.grid.begin(), terrain.grid.end(), WALL);
        std::vector<int> stack{terrain.id({1, 1})};
        terrain.grid[stack.back()] = PATH;
        while (!stack.empty()) {
            Point p = terrain.point(stack.back());
            std::array<int, 4> order{0, 1, 2, 3};
            std::shuffle(order.begin(), order.end(), rng);
            bool carved = false;
            for (int d : order) {
                Point q{p.r + 2 * terrain.directions[d].r, p.c + 2 * terrain.directions[d].c};
                if (q.r <= 0 || q.r >= terrain.rows - 1 || q.c <= 0 || q.c >= terrain.cols - 1) continue;
                int v = terrain.id(q);
                if (terrain.grid[v] != WALL) continue;
                terrain.grid[v] = PATH;
                terrain.grid[terrain.id({p.r + terrain.directions[d].r, p.c + terrain.directions[d].c})] = PATH;
                stack.push_back(v);
                carved = true;
                break;
            }
            if (!carved) stack.pop_back();
        }
        terrain.grid[terrain.entrance] = PATH;
        terrain.grid[terrain.exit_cell] = EXIT;
        std::vector<int> walls;
        for (int r = 1; r < terrain.rows - 1; ++r) {
            for (int c = 1; c < terrain.cols - 1; ++c) {
                int u = terrain.id({r, c});
                if (terrain.grid[u] != WALL) continue;
                if ((terrain.walkable(u - 1) && terrain.walkable(u + 1)) ||
                    (terrain.walkable(u - terrain.cols) && terrain.walkable(u + terrain.cols))) walls.push_back(u);
            }
        }
        std::shuffle(walls.begin(), walls.end(), rng);
        // Integer percentages allow gradual route-density tuning, with no
        // extra RNG draws and the same count at legacy 100%/200% settings.
        int loop_count = settings.loop_density_percent *
                         std::max(1, terrain.rows * terrain.cols / (std::max(terrain.rows, terrain.cols) > 40 ? 150 : 100)) / 100;
        if (difficulty == Difficulty::Low) {
            // Refresh candidates after each carve: even a 5x5 maze can gain
            // a second connection that was not available in the DFS tree.
            std::vector<unsigned char> queued(terrain.grid.size(), 0);
            for (int u : walls) queued[u] = 1;
            for (int i = 0; i < loop_count; ++i) {
                if (i >= static_cast<int>(walls.size())) break;
                int opened = walls[i]; terrain.grid[opened] = PATH;
                Point p = terrain.point(opened);
                for (Point d : terrain.directions) {
                    Point q{p.r + d.r, p.c + d.c}; int u = terrain.id(q);
                    if (q.r <= 0 || q.r >= terrain.rows - 1 || q.c <= 0 || q.c >= terrain.cols - 1 || terrain.grid[u] != WALL) continue;
                    if (((terrain.walkable(u - 1) && terrain.walkable(u + 1)) ||
                         (terrain.walkable(u - terrain.cols) && terrain.walkable(u + terrain.cols))) &&
                        !queued[u]) { walls.push_back(u); queued[u] = 1; }
                }
            }
        } else {
            for (int i = 0; i < std::min(loop_count, static_cast<int>(walls.size())); ++i)
                terrain.grid[walls[i]] = PATH;
        }
        rebuild_graph();
        if (route_diversity_met()) break;
        if (attempts >= MAX_GENERATION_ATTEMPTS) {
            add_connections_until_diverse();
            break;
        }
        log_event("Maze generation attempt " + std::to_string(attempts) +
                  ": Insufficient entrance-to-exit route diversity; regenerating.");
    }
    log_event("Maze generated after " + std::to_string(attempts) +
              " attempt(s) | At least " + (settings.minimum_solutions == 4 ? "FOUR" : "TWO") +
              " distinct entrance-to-exit paths verified.");
    spawn_monsters(count);
}

/// Apply the selected profile's route-diversity requirement to the current terrain.
bool Maze::route_diversity_met() const {
    return difficulty == Difficulty::Low ? terrain.solution_diversity(true) >= settings.minimum_solutions
                                         : terrain.has_at_least_two_solutions();
}

/// Guarantee termination after repeated unlucky layouts: keep this maze and
/// open extra connections in batches. Every pass opens at least one wall, and a
/// fully opened interior always satisfies every profile, so the loop is finite.
void Maze::add_connections_until_diverse() {
    int passes = 0;
    while (!route_diversity_met()) {
        std::vector<int> candidates;
        for (int r = 1; r < terrain.rows - 1; ++r)
            for (int c = 1; c < terrain.cols - 1; ++c) {
                int u = terrain.id({r, c});
                if (terrain.grid[u] == WALL && ((terrain.walkable(u - 1) && terrain.walkable(u + 1)) ||
                                        (terrain.walkable(u - terrain.cols) && terrain.walkable(u + terrain.cols)))) candidates.push_back(u);
            }
        if (candidates.empty()) {
            for (int r = 1; r < terrain.rows - 1; ++r) for (int c = 1; c < terrain.cols - 1; ++c) terrain.grid[terrain.id({r, c})] = PATH;
            terrain.grid[terrain.exit_cell] = EXIT;
            rebuild_graph();
            break;
        }
        std::shuffle(candidates.begin(), candidates.end(), rng);
        std::size_t batch = std::max<std::size_t>(1, candidates.size() / 8);
        for (std::size_t i = 0; i < batch; ++i) terrain.grid[candidates[i]] = PATH;
        rebuild_graph();
        ++passes;
    }
    log_event("Maze generation fallback: added connections in " + std::to_string(passes) +
              " pass(es) after " + std::to_string(MAX_GENERATION_ATTEMPTS) + " attempts.");
}
