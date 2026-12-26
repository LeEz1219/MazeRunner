#include "maze/MazeGraph.hpp"
#include <algorithm>
#include <iterator>
#include <queue>
#include <stdexcept>

MazeGraph::MazeGraph(int r, int c) : rows(r), cols(c) {
    if (r < 5 || c < 5 || r > MAX_MAZE_DIMENSION || c > MAX_MAZE_DIMENSION)
        throw std::runtime_error("Maze dimensions must be between 5 and 501.");
    if (rows % 2 == 0) ++rows;
    if (cols % 2 == 0) ++cols;
    grid.assign(rows * cols, WALL);
    entrance = id({1, 0});
    exit_cell = id({rows - 2, cols - 1});
    graph_signature = terrain_signature();
}

/// Verify two distinct simple solutions in O(V+E), ignoring moving entities.
/// An iterative DFS marks bridges. If its entrance-to-exit tree path contains
/// a non-bridge edge, an alternate route exists. A cycle on a side branch alone
/// does not qualify. Iteration avoids recursion overflow on large mazes.
bool MazeGraph::has_at_least_two_solutions() const {
    if (!walkable(entrance) || !walkable(exit_cell)) return false;
    const int n = static_cast<int>(grid.size());
    std::vector<int> discovered(n, -1), low(n), parent(n, -1), next_neighbor(n, 0);
    std::vector<unsigned char> bridge_to_parent(n, 0);
    std::vector<int> stack{entrance};
    int sequence = 0;
    discovered[entrance] = low[entrance] = sequence++;
    while (!stack.empty()) {
        int u = stack.back();
        if (next_neighbor[u] < 4) {
            int v = adjacency[u][next_neighbor[u]++];
            if (v < 0 || v == parent[u]) continue;
            if (discovered[v] < 0) {
                parent[v] = u;
                discovered[v] = low[v] = sequence++;
                stack.push_back(v);
            } else {
                low[u] = std::min(low[u], discovered[v]);
            }
        } else {
            stack.pop_back();
            int p = parent[u];
            if (p >= 0) {
                low[p] = std::min(low[p], low[u]);
                bridge_to_parent[u] = low[u] > discovered[p];
            }
        }
    }
    if (discovered[exit_cell] < 0) return false;
    for (int u = exit_cell; u != entrance; u = parent[u])
        if (!bridge_to_parent[u]) return true;
    return false;
}

/// Return a conservative lower bound on simple solutions, capped at four.
/// In a biconnected block, cycle rank r guarantees at least r+1 paths between
/// its entry/exit vertices (start with a cycle and add ears). Independent
/// blocks along the entrance/exit route multiply those choices. Off-route
/// cycles contribute nothing. This iterative Tarjan traversal is O(V+E).
/// Low additionally ignores tiny blocks: useful blocks need at least twelve
/// vertices, scaled down for small maps where such separation cannot fit.
int MazeGraph::solution_diversity(bool substantial_only) const {
    if (!walkable(entrance) || !walkable(exit_cell)) return 0;
    const int n = static_cast<int>(grid.size());
    std::vector<int> discovered(n, -1), low(n), parent(n, -1), cursor(n, 0);
    std::vector<int> tree_block(n, -1), marked(n, -1), choices;
    std::vector<int> stack{entrance};
    std::vector<std::pair<int, int>> edges;
    int sequence = 0;
    const int minimum_block = substantial_only ? std::min(12, ((rows - 1) / 2) * ((cols - 1) / 2)) : 2;
    discovered[entrance] = low[entrance] = sequence++;
    while (!stack.empty()) {
        int u = stack.back();
        if (cursor[u] < 4) {
            int v = adjacency[u][cursor[u]++];
            if (v < 0 || v == parent[u]) continue;
            if (discovered[v] < 0) {
                parent[v] = u; edges.emplace_back(u, v);
                discovered[v] = low[v] = sequence++; stack.push_back(v);
            } else if (discovered[v] < discovered[u]) {
                low[u] = std::min(low[u], discovered[v]); edges.emplace_back(u, v);
            }
        } else {
            stack.pop_back(); int p = parent[u];
            if (p < 0) continue;
            low[p] = std::min(low[p], low[u]);
            if (low[u] < discovered[p]) continue;
            const int block = static_cast<int>(choices.size());
            int edge_count = 0, vertex_count = 0;
            for (;;) {
                auto edge = edges.back(); edges.pop_back(); ++edge_count;
                for (int v : {edge.first, edge.second}) if (marked[v] != block) {
                    marked[v] = block; ++vertex_count;
                }
                if (parent[edge.second] == edge.first) tree_block[edge.second] = block;
                if (edge.first == p && edge.second == u) break;
            }
            choices.push_back(vertex_count < minimum_block ? 1 : std::min(4, edge_count - vertex_count + 2));
        }
    }
    if (discovered[exit_cell] < 0) return 0;
    std::vector<unsigned char> used(choices.size(), 0);
    int total = 1;
    for (int u = exit_cell; u != entrance; u = parent[u]) {
        int block = tree_block[u];
        if (!used[block]) {
            total = std::min(4, total * choices[block]); used[block] = 1;
        }
    }
    return total;
}

/// Rebuild adjacency, dead-end depths, and search buffers after terrain edits.
void MazeGraph::rebuild_graph() {
    const int n = static_cast<int>(grid.size());
    adjacency.assign(n, {-1, -1, -1, -1});
    degrees.assign(n, 0);
    open_sides.assign(n, 0);
    open_cells.clear();
    for (int u = 0; u < n; ++u) {
        if (!walkable(u)) continue;
        open_cells.push_back(u);
        Point p = point(u);
        for (int d = 0; d < 4; ++d) {
            int v = id({p.r + directions[d].r, p.c + directions[d].c});
            if (walkable(v)) {
                adjacency[u][d] = v; ++degrees[u];
                open_sides[u] = static_cast<std::uint8_t>(open_sides[u] | (1 << d));
            }
        }
    }
    // Prune leaves toward junctions; protect the entrance-to-exit backbone.
    std::vector<int> remaining = degrees, parent(n, -1), removed;
    std::queue<int> leaves;
    for (int u : open_cells)
        if (remaining[u] == 1 && u != entrance && u != exit_cell) leaves.push(u);
    while (!leaves.empty()) {
        int u = leaves.front(); leaves.pop();
        if (remaining[u] != 1) continue;
        remaining[u] = 0;
        removed.push_back(u);
        for (int v : adjacency[u]) if (v >= 0 && remaining[v] > 0) {
            parent[u] = v;
            if (--remaining[v] == 1 && v != entrance && v != exit_cell) leaves.push(v);
            break;
        }
    }
    dead_end_depth.assign(n, 0);
    branch_gate.assign(n, -1);
    for (auto it = removed.rbegin(); it != removed.rend(); ++it) {
        int p = parent[*it];
        if (p >= 0) {
            dead_end_depth[*it] = dead_end_depth[p] + 1;
            branch_gate[*it] = branch_gate[p] >= 0 ? branch_gate[p] : p;
        }
    }
    fields.clear();
    exit_distances = distance_field(exit_cell);
    local_pool.clear();
    build_exit_tree();
    graph_signature = terrain_signature();
}

/// Hash the terrain so debug builds can detect edits made without rebuild_graph().
std::uint64_t MazeGraph::terrain_signature() const {
    std::uint64_t hash = 1469598103934665603ull;
    for (char c : grid) { hash ^= static_cast<unsigned char>(c); hash *= 1099511628211ull; }
    return hash ^ grid.size();
}

    /// Debug-only guard: cached adjacency and distance fields describe the old map
    /// if grid[] changes without rebuild_graph(). Release builds (NDEBUG) skip it.
    void MazeGraph::verify_graph() const {
#ifndef NDEBUG
        if (graph_signature != terrain_signature())
            throw std::logic_error("Maze terrain changed without rebuild_graph().");
#endif
    }

/// Cache reverse BFS fields by destination; shared ownership survives eviction.
/// Hits move to the back, so long-lived target fields are not evicted by churn.
std::shared_ptr<const std::vector<int>> MazeGraph::distance_field(int destination) {
    for (auto it = fields.begin(); it != fields.end(); ++it) if (it->first == destination) {
        auto hit = *it;
        if (std::next(it) != fields.end()) { fields.erase(it); fields.push_back(hit); }
        return hit.second;
    }
    auto distances = std::make_shared<std::vector<int>>(grid.size(), INF_DISTANCE);
    std::vector<int> queue;
    if (walkable(destination)) {
        (*distances)[destination] = 0;
        queue.push_back(destination);
    }
    const auto step = offsets();
    int* const field = distances->data();
    for (std::size_t head = 0; head < queue.size(); ++head) {
        const int u = queue[head];
        for (int d = 0; d < 4; ++d) if (open_sides[u] >> d & 1) {
            const int v = u + step[d];
            if (field[v] == INF_DISTANCE) { field[v] = field[u] + 1; queue.push_back(v); }
        }
    }
    if (fields.size() >= 24) fields.pop_front();
    fields.emplace_back(destination, distances);
    return distances;
}

/// Return a bounded field, reusing pooled buffers. Entries still referenced by
/// a live forecast are never overwritten, because only unshared ones are recycled.
std::shared_ptr<const MazeGraph::LocalField> MazeGraph::local_field(int source, int radius) {
    if (radius < 0 || radius > std::numeric_limits<std::uint8_t>::max())
        throw std::invalid_argument("Local distance radius exceeds the byte field.");
    for (std::size_t i = local_pool.size(); i-- > 0;) {
        if (local_pool[i]->source != source || local_pool[i]->radius != radius) continue;
        auto hit = local_pool[i];
        local_pool.erase(local_pool.begin() + static_cast<std::ptrdiff_t>(i));
        local_pool.push_back(hit);
        return hit;
    }
    std::shared_ptr<LocalField> field;
    if (local_pool.size() >= MAX_MONSTERS + 4) {
        for (std::size_t i = 0; i < local_pool.size(); ++i) if (local_pool[i].use_count() == 1) {
            field = local_pool[i];
            local_pool.erase(local_pool.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    if (!field) field = std::make_shared<LocalField>();
    if (field->stamp.size() != grid.size()) {
        field->stamp.assign(grid.size(), 0); field->dist.assign(grid.size(), 0); field->epoch = 0;
    }
    if (++field->epoch == 0) { std::fill(field->stamp.begin(), field->stamp.end(), 0); field->epoch = 1; }
    field->source = source;
    field->radius = radius;
    field->queue.clear();
    if (walkable(source)) {
        field->stamp[source] = field->epoch; field->dist[source] = 0; field->queue.push_back(source);
    }
    for (std::size_t head = 0; head < field->queue.size(); ++head) {
        int u = field->queue[head], d = field->dist[u];
        if (d >= radius) continue;
        for (int v : adjacency[u]) if (v >= 0 && field->stamp[v] != field->epoch) {
            field->stamp[v] = field->epoch; field->dist[v] = static_cast<std::uint8_t>(d + 1); field->queue.push_back(v);
        }
    }
    local_pool.push_back(field);
    return field;
}

/// Iterative Tarjan rooted at the exit. Used to find route chokepoints for
/// interceptors from an approximate area only; it never reads the player cell.
void MazeGraph::build_exit_tree() {
    const int n = static_cast<int>(grid.size());
    exit_parent.assign(n, -1); exit_cut_above.assign(n, 0);
    if (!walkable(exit_cell)) return;
    std::vector<int> disc(n, -1), low(n, 0), cursor(n, 0), stack{exit_cell};
    int sequence = 0;
    disc[exit_cell] = low[exit_cell] = sequence++;
    while (!stack.empty()) {
        int u = stack.back();
        if (cursor[u] < 4) {
            int v = adjacency[u][cursor[u]++];
            if (v < 0 || v == exit_parent[u]) continue;
            if (disc[v] < 0) {
                exit_parent[v] = u; disc[v] = low[v] = sequence++; stack.push_back(v);
            } else low[u] = std::min(low[u], disc[v]);
        } else {
            stack.pop_back();
            int p = exit_parent[u];
            if (p < 0) continue;
            low[p] = std::min(low[p], low[u]);
            exit_cut_above[u] = p != exit_cell && low[u] >= disc[p];
        }
    }
}
