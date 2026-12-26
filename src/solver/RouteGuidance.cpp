#include "simulation/Maze.hpp"
#include <algorithm>
#include <queue>

/// Guide the short temporal search around occupied bottlenecks. A monster is a
/// wall only if the player could reach it before it is likely to move (near, or
/// parked); a distant moving monster adds a soft detour cost instead, so it
/// cannot freeze the whole plan from across the map.
const std::vector<int>& Maze::route_guidance() {
    auto from_player = terrain.local_field(player);
    std::vector<int> hard, soft;
    for (const auto& m : monsters) {
        bool parked = now - m.last_moved_at >= AUTO_STATIONARY_MS;
        if (from_player->at(m.cell) <= AUTO_NEAR_THREAT_CELLS || parked) hard.push_back(m.cell);
        else soft.push_back(m.cell);
    }
    std::sort(hard.begin(), hard.end()); std::sort(soft.begin(), soft.end());
    std::vector<int> key = hard;
    key.push_back(-1);
    key.insert(key.end(), soft.begin(), soft.end());
    if (guide_distances.empty() || key != guide_occupancy) {
        overlay_dirty = true;
        guide_occupancy = std::move(key);
        const int n = static_cast<int>(terrain.grid.size());
        guide_distances.assign(n, INF_DISTANCE);
        guide_next.assign(n, -1);
        // Materialize the sorted cache key once per rebuild. Zero blocks entry.
        // Relaxation then costs one indexed lookup per neighbor, even for ten actors.
        static_assert(AUTO_FAR_THREAT_COST < 255, "Byte-sized entry cost");
        std::vector<std::uint8_t> cost(n, 1);
        for (int cell : soft) cost[cell] = 1 + AUTO_FAR_THREAT_COST;
        for (int cell : hard) cost[cell] = 0;
        // Dial's algorithm: integer edge costs in [1, AUTO_FAR_THREAT_COST + 1].
        std::vector<std::vector<int>> buckets(AUTO_FAR_THREAT_COST + 2);
        std::size_t pending = 0;
        if (cost[terrain.exit_cell]) {
            guide_distances[terrain.exit_cell] = 0; buckets[0].push_back(terrain.exit_cell); pending = 1;
        }
        const auto step = terrain.offsets();
        for (int current = 0; pending > 0; ++current) {
            auto& bucket = buckets[static_cast<std::size_t>(current) % buckets.size()];
            while (!bucket.empty()) {
                int u = bucket.back(); bucket.pop_back(); --pending;
                if (guide_distances[u] != current) continue;
                // Reverse traversal charges the destination u, independent of v.
                const int candidate = current + cost[u];
                for (int d = 0; d < 4; ++d) if (terrain.open_sides[u] >> d & 1) {
                    const int v = u + step[d];
                    if (cost[v] && candidate < guide_distances[v]) {
                        guide_distances[v] = candidate;
                        guide_next[v] = u;  // The cost of entering u is already in candidate.
                        buckets[static_cast<std::size_t>(candidate) % buckets.size()].push_back(v);
                        ++pending;
                    }
                }
            }
        }
    }
    return guide_distances[player] == INF_DISTANCE ? *terrain.exit_distances : guide_distances;
}

/// On unit-cost terrain the first lower neighbor is a shortest step to the exit.
int Maze::terrain_exit_step(int cell) const {
    for (int v : terrain.adjacency[cell])
        if (v >= 0 && (*terrain.exit_distances)[v] < (*terrain.exit_distances)[cell]) return v;
    return -1;
}

/// Look further ahead while a threat is at mid range: close enough to shape the
/// route, far enough that the default window cannot see how it will arrive.
int Maze::choose_horizon() {
    auto from_player = terrain.local_field(player);
    int nearest = THREAT_RADIUS + 1;
    for (const auto& m : monsters) nearest = std::min(nearest, from_player->at(m.cell));
    return nearest >= 10 && nearest <= 36 ? AUTO_HORIZON_MAX : AUTO_HORIZON;
}
