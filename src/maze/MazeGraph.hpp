#pragma once

#include "core/Types.hpp"
#include <array>
#include <cstdlib>
#include <deque>
#include <memory>
#include <utility>
#include <vector>

// Owns the walkable graph and its derived caches. No actor state or window dependencies.
class MazeGraph {
public:
    int rows, cols;
    std::vector<char> grid;
    int entrance, exit_cell;
    static constexpr std::array<Point, 4> directions{{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    std::vector<std::array<int, 4>> adjacency;
    // Bit d is set when directions[d] leads to an open cell: adjacency in one byte
    // per cell, for whole-grid searches that would otherwise miss cache on every step.
    std::vector<std::uint8_t> open_sides;
    std::vector<int> degrees, open_cells, dead_end_depth, branch_gate;
    std::shared_ptr<const std::vector<int>> exit_distances;
    // Exit-rooted DFS tree: exit_cut_above[u] means exit_parent[u] separates u's
    // subtree from the exit, i.e. every route from there must pass that parent.
    std::vector<int> exit_parent;
    std::vector<unsigned char> exit_cut_above;

    MazeGraph(int r, int c);
    /// Convert valid coordinates to a flat index; return -1 outside the grid.
    int id(Point p) const {
        return p.r >= 0 && p.r < rows && p.c >= 0 && p.c < cols ? p.r * cols + p.c : -1;
    }
    /// Convert a valid flat cell index to row and column.
    Point point(int cell) const { return {cell / cols, cell % cols}; }
    /// Test bounds and terrain, without making assumptions about entity occupancy.
    bool walkable(int cell) const {
        return cell >= 0 && cell < static_cast<int>(grid.size()) && grid[cell] != WALL;
    }
    /// Return four-neighbor Manhattan distance for valid cell indices.
    int manhattan(int a, int b) const {
        Point p = point(a), q = point(b);
        return std::abs(p.r - q.r) + std::abs(p.c - q.c);
    }
    /// Expose cached cardinal adjacency, with -1 marking absent neighbors.
    const std::array<int, 4>& neighbors(int cell) const { return adjacency[cell]; }
    /// Index offsets matching directions, for cells whose open_sides bit is set.
    std::array<int, 4> offsets() const { return {-cols, cols, -1, 1}; }
    /// Return the number of open cardinal neighbors of a cell.
    int degree(int cell) const { return degrees[cell]; }
    bool has_at_least_two_solutions() const;

    int solution_diversity(bool substantial_only = false) const;

    void rebuild_graph();

    std::uint64_t terrain_signature() const;

    void verify_graph() const;

    std::shared_ptr<const std::vector<int>> distance_field(int destination);

    /// Bounded corridor distances. Unreached cells report radius + 1, a lower
    /// bound for threat estimates and an out-of-range value for hearing.
    struct LocalField {
        int source = -1;
        int radius = THREAT_RADIUS;
        std::uint32_t epoch = 0;
        std::vector<std::uint32_t> stamp;
        std::vector<std::uint8_t> dist;
        std::vector<int> queue;
        int at(int cell) const { return stamp[cell] == epoch ? dist[cell] : radius + 1; }
    };

    std::shared_ptr<const LocalField> local_field(int source, int radius = THREAT_RADIUS);

private:
    std::deque<std::pair<int, std::shared_ptr<const std::vector<int>>>> fields;
    std::vector<std::shared_ptr<LocalField>> local_pool;
    std::uint64_t graph_signature = 0;
    void build_exit_tree();
};
