#pragma once

#include <cstdint>
#include <limits>

// One version string for logs, the window title, the setup screen, and --help.
// CMake supplies the release label. Direct builds use the same default.
#ifndef MAZERUNNER_VERSION
#define MAZERUNNER_VERSION "5.5.0"
#endif
#define MAZERUNNER_TITLE "Maze Runner V" MAZERUNNER_VERSION

// Times are integer simulation milliseconds. The renderer uses a monotonic clock.
inline constexpr int AUTO_SOLVE_SPEED_MS = 40;
inline constexpr int MANUAL_HOLD_DELAY_MS = 220;
inline constexpr int MANUAL_HOLD_REPEAT_MS = 120;
inline constexpr int MAX_FRAME_MS = 250;  // Longest real-time gap one desktop frame may simulate.
inline constexpr int MAX_MONSTERS = 10;
inline constexpr int MAX_MAZE_DIMENSION = 501;
inline constexpr int MONSTER_REPLAN_MS = 700;
inline constexpr int AUTO_HORIZON = 12;          // Default lookahead, in player actions.
inline constexpr int AUTO_HORIZON_MAX = 18;      // Extended lookahead while threats are at mid range.
inline constexpr int AUTO_BEAM_WIDTH = 64;
// Navigation retains the same intelligence and action rate on every difficulty.
inline constexpr int AUTO_STALL_MS = 2400;
inline constexpr int AUTO_RECOVERY_COMMIT_MS = 4000;
inline constexpr int AUTO_VISIT_MEMORY_MS = 12000;
// The solver hard-blocks only threats it could meet before they move away.
// Farther monsters add a soft detour cost instead of closing the route outright.
inline constexpr int AUTO_NEAR_THREAT_CELLS = 14;
inline constexpr int AUTO_FAR_THREAT_COST = 24;
inline constexpr int AUTO_STATIONARY_MS = 1500;
// Repeated detours inside this window raise boldness and shorten waiting.
inline constexpr int AUTO_LOOP_WINDOW_MS = 20000;
inline constexpr int AUTO_MAX_BOLDNESS = 4;
// Bounded per-monster distance fields; beyond this radius a lower bound is used.
inline constexpr int THREAT_RADIUS = 64;
// Interceptors walk at most this far along the exit tree looking for chokepoints.
inline constexpr int CUTTER_SEARCH_STEPS = 80;
inline constexpr int CUTTER_PACE_MS = 80;
inline constexpr int CUTTER_CAMP_MS = 4000;
// Patrols spread across coarse regions by preferring ones not recently visited.
inline constexpr int PATROL_REGION = 8;
// Corridor sight first notices the player at this distance or more; a charging
// monster keeps tracking at any range. Junction scans inspect arm cells from here out.
inline constexpr int SIGHT_MIN_CELLS = 3;
// Moves a monster must keep the player in view before it charges; the first is a
// visible stop-and-look that gives the player one monster period to break sight.
inline constexpr int SIGHT_NOTICE_TICKS = 2;
// Movement period by intent, as a percent of the profile interval: monsters prowl
// while roaming, sweep a little faster, hunt at the profile pace, and burst on sight.
inline constexpr int PATROL_PACE_PERCENT = 130, SEARCH_PACE_PERCENT = 115, CHARGE_PACE_PERCENT = 85;
// Generation retries before deterministically adding connections instead.
inline constexpr int MAX_GENERATION_ATTEMPTS = 64;
// The director changes information precision, never movement speed or collisions.
inline constexpr int DIRECTOR_TICK_MS = 200;
inline constexpr int DIRECTOR_RECOVERY_MS = 2000;
inline constexpr int MENACE_HIGH = 76, MENACE_LOW = 26;
inline constexpr int WITHDRAW_HOLD_MS = 1400, WITHDRAW_DISTANCE = 10;
inline constexpr int SWEEP_SPREAD = 5, INSPECTION_MEMORY_MS = 1800;
// Radio ramps with route progress. Near the entrance, reports are spaced so a
// remote search lapses for part of each cycle; from halfway on, the full rate.
inline constexpr int RADIO_EARLY_UPTIME_PERCENT = 50, RADIO_FULL_PROGRESS_PERCENT = 50;
// Pack lessons: the pack adapts to what actually let the player get away, one
// lesson at a time and never in the opening seconds, so each new trick is noticeable.
inline constexpr int LESSON_EVIDENCE = 2, LESSON_SPACING_MS = 12000, LOOP_RETURN_MS = 4000;
inline constexpr int INF_DISTANCE = 100000000;
using Millis = std::int64_t;
inline constexpr Millis NEVER = std::numeric_limits<Millis>::max() / 4;
inline constexpr char WALL = '#', PATH = ' ', EXIT = 'E';

// Integer row/column coordinates; grid cells and moving entities are independent.
struct Point {
    int r = -1, c = -1;
    /// Compare both coordinates.
    bool operator==(const Point& p) const { return r == p.r && c == p.c; }
    /// Compare coordinates for inequality.
    bool operator!=(const Point& p) const { return !(*this == p); }
};

enum class MonsterState { Patrolling, Hunting, Searching };
enum class MonsterRole { Chaser, Cutter };
enum class PackDuty { Roam, Investigate, Perimeter, Withdraw };
enum class Outcome { Playing, Won, Caught };
enum class Difficulty { Low, Medium, High };
enum Lesson : int { AlcoveSweep, CorridorHeading, JunctionAmbush, DoubleBack, LESSON_COUNT };
