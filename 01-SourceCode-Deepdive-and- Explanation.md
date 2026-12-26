# MazeRunner v5.5.0 source code deep dive

This is a reading guide for C++ developers studying the design of a deterministic game simulation. The production program links separate C++17 translation units through a shared simulation library. Its important boundaries are ownership, the source of an observation, the clock on which it becomes valid, and the point at which a prediction can diverge from live state. Each chapter follows one of those boundaries. Its function index links to the exact definition and gives the design reason for keeping it.

The simulation chapters follow generation, simulation events, evidence and automatic navigation. The desktop chapters cover setup, input, native callbacks and the journey of a frame through the renderer. The CLI, desktop and tests all exercise the same Maze implementation. [Production modules](src/) · [Algorithm proofs and costs](02-AI-Design-Deepdive.md) · [Renderer and design assets](03-Graphics-Design.md)

## How a theme reaches the maze

Choose a theme in Setup. On desktop, `SetupForm::theme` survives screen changes. The arrow buttons and the left and right keys cycle through six choices when a numeric field is not being edited. [SetupLayout](src/ui/UiState.hpp) supplies one set of logical rectangles for drawing, pointer input and keyboard focus. The [offline menu](web/setup.js) uses the same order and optionally remembers the choice in browser storage. [The browser adapter](web/bridge.cpp) passes the selected index into the C++ renderer.

The theme stays outside the simulation. [Renderer](src/graphics/Renderer.cpp) reads the selected atlas and builds a four-byte description of each cell from terrain and deterministic cell indices. [The shader](src/graphics/Shaders.cpp) selects a sprite frame, samples raised wall caps, applies lighting and draws the exit. Actor art and alerts remain separate. The same seed and run settings therefore produce the same graph and decisions across all six themes.

[Theme assets and regeneration](art/Themes/README.md) cover the menu PNGs, frame geometry, palette data and the embedded header. After any renderer edit, check both the browser build and the native EGL suite.

## Timing and input corrections in V5.5.0

A physical key release can remove a direction or leave an alias held. The desktop and browser both restore the surviving key order without taking a new step. Pausing or changing automatic control clears the held inputs. A terminal manual step reports its result before the next callback can pause it. The desktop discards wall-clock time beyond 250 ms in a stalled frame.

The Director reads a route snapshot from solver activation or the last solver decision. Display refreshes between those events cannot change that evidence. The frame-partition regression uses Medium, 31 × 31, five monsters and seed 242. Its expected escape takes 328 solver steps and 16,240 ms.

## How the single source file became a set of modules

The [last single-file version](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp) put 3,929 lines in one translation unit. A developer changing monster pursuit had to navigate the same file as a designer's sprite data, the simulation clock, shader strings and GLFW callbacks. An edit to any of them invalidated the same object file. The harder problem was reasoning about ownership. A method on `Maze` could consult any field, so a reader had to audit a whole decision path to know which evidence a monster actually used.

**V5.4.5 introduced the split. V5.4.6 exercises it with an artwork importer.** The latter changes the executable, asset storage and drawing paths while leaving maze generation, scheduling, AI, solver and difficulty algorithms intact. The current tree has 73 C++ headers and implementation files. They form ordinary C++17 libraries and executables. Each game still runs one simulation with one authoritative clock.

### Follow the old file into the new tree

The first column identifies landmarks in the frozen V5.4.4 source. The remaining columns identify the current implementation and explain the boundary.

| Old landmark | Current ownership | Reason for the boundary |
|---|---|---|
| [Monster data, line 179](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp#L179) | [Monster memory](src/ai/Monster.hpp), [shared types](src/core/Types.hpp), [difficulty](src/core/Difficulty.cpp) | The developer should keep per-actor memory beside its rules. The developer should give the solver and simulator the same timing parameters. |
| [Maze, line 242](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp#L242) | [Session declaration](src/simulation/Maze.hpp), [event loop](src/simulation/Maze.cpp), [generation](src/maze/MazeGenerator.cpp), [graph queries](src/maze/MazeGraph.cpp) | The developer should separate the topology and its caches from mutable actors and event deadlines. The developer should preserve one order for mutations across all callers. |
| Pursuit and automatic play inside that class | [Turn coordinator](src/ai/MonsterTurns.cpp), [target selector](src/ai/MonsterAI.cpp), [route planner](src/solver/RoutePlanner.cpp), [threat forecast](src/solver/ThreatForecast.cpp) | A policy can be exercised against a small fixture. A prediction can change its copied pack without consuming a live turn. |
| [Simulation CLI, line 2664](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp#L2664) | [Simulation driver](src/cli/Simulation.cpp) and [entry point](src/main.cpp) | The developer should keep parsing, text output and process status at the boundary. Replays use the same core as interactive play. |
| [Appearance registry, line 2860](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp#L2860) | [Stable spawn slots](src/graphics/Sprites.hpp), [generated defaults](src/graphics/EmbeddedSprites.hpp), [catalog](src/graphics/MonsterArt.hpp) | Changing a drawing cannot change the actor's ID, role, movement or RNG sequence. |
| [Setup, line 3124](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp#L3124), world and UI renderers at 3357 and 3477 | [Menu state](src/ui/UiState.cpp), [UI drawing](src/ui/UiRenderer.cpp), [geometry](src/graphics/Geometry.cpp), [world drawing](src/graphics/Renderer.cpp), [shaders](src/graphics/Shaders.cpp) | The developer should test hit boxes and mesh generation on the CPU. The developer should reserve a live graphics context for buffer uploads and drawing. |
| [Application, line 3651](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp#L3651), window at 3831 and main at 3888 | [Application lifecycle](src/app/GameApplication.cpp), [input](src/app/InputHandler.cpp), [desktop](src/app/Desktop.cpp), [main](src/main.cpp) | The worker constructs CPU state. The thread that owns the window creates and destroys GL objects and processes input. |

### What changed at compile time

The split begins with declarations and definitions. A header such as [Maze.hpp](src/simulation/Maze.hpp) defines the class layout and declares its operations. An implementation includes that header and defines a qualified method such as `Maze::advance_to`. Other implementations can define different methods on that same class. They all operate on the same instance. Splitting definitions across files creates no second copy of the player or clock.

A policy becomes a separate type once its inputs can be named precisely. [MonsterAI.hpp](src/ai/MonsterAI.hpp) declares references to the graph, settings, pack, lessons, search workspace and RNG plus a timestamp. The caller constructs that short-lived view when a decision is due. The graph can fill query caches. The policy has no handle to the live session. Copying a permanently self-referential policy as part of a forecast could leave a reference into live state, so the caller builds the view from the intended state each time.

Finally the build compiles each implementation once per consuming target and links the resulting objects. The compiler can check a call against a declaration even when the body lives elsewhere. If the build omits that body, the linker reports an undefined reference. Including an implementation directly as well as compiling it can cause duplicate definitions. C++17 `inline constexpr` sprite data can appear in multiple translation units under the one-definition rule. File-private parsing and projection helpers use unnamed namespaces. A change to one implementation normally recompiles that object and relinks its consumers. A change to a widely included class layout still forces its dependents to rebuild.

### Trace a turn across the boundary

1. A desktop input reaches [InputHandler](src/app/InputHandler.cpp). [GameApplication](src/app/GameApplication.cpp) translates physical keys into movement requests. A CLI simulation instead drives the same [session](src/simulation/Maze.cpp) from a fixed seed and time limit.
2. `Maze::advance_to` selects the earliest deadline and advances the simulation clock. At a tie, monster events run before a player step. This ordering belongs in one place because moving either operation into the render loop could change capture outcomes with frame rate.
3. A successful move can publish a clue. The Director can see the true position and pressure history. [DirectorRadio](src/ai/DirectorRadio.cpp) decides when to report. [RadioPolicy](src/ai/RadioPolicy.cpp) converts the position into a bounded sector with a revision. Two positions in the same sector can produce the same clue. Difficulty and pressure affect the reporting policy. Relief widens the search and spaces reports, and Backstage suspends them. This steers distant investigators toward an area on large boards while preserving uncertainty.
4. On a due monster turn, [Perception](src/ai/Perception.cpp) can test actual visibility and the notice rule. Sight is a separate basis for pursuit. A remote investigator reasons from delivered evidence. [MonsterMovement](src/ai/MonsterMovement.cpp) resolves movement with reservations. [MonsterTurns](src/ai/MonsterTurns.cpp) commits the result under the scheduler's priority rules.
5. [ThreatForecast](src/solver/ThreatForecast.cpp) projects threats for the solver. Rendering reads the resulting state. Switching a monster from Searching to Hunting changes its eyes and overhead shape with no additional movement event.

The split leaves some coupling by design. A `Maze::` definition in `src/ai` still has class access. The directory alone cannot enforce a sensory boundary. The boundary depends on what the decision object receives, which methods commit changes and what tests rule out. If a future policy needs a new observation, define its source, uncertainty, timestamp and expiry before extending that interface.

### Trace a Figma edit from disk to a frame

A blue goblin starts with [the editable master](design/masters/goblin.svg). A designer can send one transparent PNG. At launch [main](src/main.cpp) resolves an explicit source, discovery or the built-in selection. [ArtLoader](src/art/MonsterArt.cpp) begins with twelve defaults. A PNG passes through [block and alpha checks](src/art/Png.cpp). For SVG, [the XML reader](src/art/Svg.cpp) applies inherited transforms, rectangular clips and material IDs. For a supported local Figma copy, the optional [archive reader](src/fig/FigArchive.cpp), [Kiwi decoder](src/fig/Kiwi.cpp) and [frame walker](src/fig/FigFrames.cpp) reconstruct all ten monsters. The same [palette](src/art/Palette.cpp) and placement checks produce material cells for each path.

Preview can replace only the goblin and retain eleven defaults. Strict mode requires all ten monsters, rejects corrections and publishes nothing on error. Generation requires the knight and exit as well. `MonsterArt` holds shared immutable storage for 12 × 20 × 20 material cells when overrides are active. Its `PixelSprite` rows borrow that storage. A catalog owner must outlive every borrowed row view. Access through a temporary is deleted to catch the easiest lifetime mistake.

The desktop passes the catalog through `GameApplication` to both the menu and world renderers. While a maze loads, only CPU work runs on the generation worker. A frame reads the catalog, resolves facing and state, emits colored quads, then draws the projected indicator. XML parsing, archive decompression and filesystem access stay outside the frame loop. A new preview requires a fresh launch. To ship a new default, the developer runs [the generator](scripts/import_art.py) against the twelve approved drawings, reviews the generated difference and rebuilds.

### How to extend the split without changing game rules accidentally

| Change | Smallest useful check | Wider check before shipping |
|---|---|---|
| Radio report radius | The [radio tests](tests/regressions.cpp) compare moves within a sector and across its edge. The developer checks the payload and its recipients. | Deterministic replays and calibration expose changes in pursuit. An intentional policy change needs an explanation for the first divergence. |
| Search or pursuit | Two monsters receive different clues on one graph. The test checks target choice, tie order and duplicate reservations. | The solver forecast and live movement run with the same seed. |
| Silhouette or palette | The developer runs the [import cases](scripts/verify_art.py) and compares a single override with the embedded set. | Review covers Setup, gallery, gameplay and state captures, plus [visibility](tests/visibility.cpp) at normal fit zoom. |
| Button or rendering changes | Logical widget bounds must agree with pointer and keyboard behavior. | Application and EGL tests cover the automated checks. The tester verifies focus, scaling and input in a native window. |

The migration test uses [paired probes](tests/replay_probe.cpp) and a [pinned V5.4.4 reference](scripts/compare_replays.py). It compares outcome, time, auto steps, terrain, actors, decisions, Director state and verbose events. A second [comparison](scripts/compare_gameplay.py) uses the V5.4.6 CLI directly. These checks guard behavior that should stay fixed. They cannot tell whether new artwork is legible. That needs separate framebuffer checks and a human review at actual size.


## Reading the modular source

The desktop, command line and test fixtures each own a [`Maze`](src/simulation/Maze.hpp) session. A session owns its [terrain](src/maze/MazeGraph.hpp), Director memory, monster memories, route workspace and one seeded generator. `Maze` methods span several files so that a change to scheduling, radio policy or rendering has a predictable home. The developer should keep cross-system mutations in the simulation. Small decision objects borrow state for one call and can never outlive the session through a stored self-reference.

| Change | Relevant modules | Required behavior |
|---|---|---|
| Generation or graph storage | [Generator](src/maze/MazeGenerator.cpp) and [graph](src/maze/MazeGraph.cpp) | The developer should rebuild through `Maze::rebuild_graph()` after fixture edits. Calling the inner graph rebuild alone leaves session scratch stale. |
| Player controls or ties | [Player](src/simulation/PlayerController.cpp) and [scheduler](src/simulation/Maze.cpp) | One clock, monsters first on ties, immediate capture checks |
| Search and pursuit | [MonsterAI](src/ai/MonsterAI.hpp), [Perception](src/ai/Perception.cpp), [movement](src/ai/MonsterMovement.cpp) | Search targets use private clues. Sight requires line of sight and the existing notice rule. |
| Global pressure | [Pacing](src/ai/EncounterPacing.cpp), [reports](src/ai/DirectorRadio.cpp), [pack](src/ai/PackCoordinator.cpp) | Reports describe fixed sectors. Confinement widens them and Backstage suspends them. |
| Automatic play | [Planner](src/solver/RoutePlanner.cpp), [forecast](src/solver/ThreatForecast.cpp), [recovery](src/solver/Recovery.cpp) | Forecasts operate on pack copies and leave the live RNG untouched. |
| Appearance or UI | [Sprites](src/graphics/Sprites.hpp), [world](src/graphics/Renderer.cpp), [HUD](src/ui/UiRenderer.cpp), [controls](src/ui/UiState.cpp) | Renderer state stays on the context thread. Menu geometry and hit testing use the same logical coordinates. |

### Boundaries and incremental builds

The optional `mazerunner_art` library consumes `mazerunner_presentation` for shared palette behavior. PNG and Expat support exported art. Enabling `MAZERUNNER_FIGMA` adds the archive and Kiwi sources to that same target and links libarchive, zstd and zlib. CMake propagates the feature definitions to the executables. With graphics and import disabled, the headless simulator needs none of those libraries. An import-enabled headless checker can inspect artwork without creating a window.

`mazerunner_core` has no dependency on the presentation library, GLFW, GLEW or shaders. `mazerunner_cli` and `mazerunner_presentation` both consume it. The former provides argument parsing and simulation reporting. The latter owns CPU geometry, glyphs and menu state. `mazerunner_graphics` adds the desktop GL backend. The EGL tests compile the same renderer sources against test declarations and link the system GL implementation. This separation matters because GLEW may expand a GL function to a function pointer while the offscreen harness calls a symbol directly.

A player step publishes evidence through `Maze::publish_movement_hint`. A remote receiver gets a `LocationHint`. When it next needs a goal, `MonsterAI` borrows the map, pack, learned flags, search buffers, clock and RNG. The type has no player cell or session pointer. The graph reference is mutable for cached BFS queries. Terrain changes remain the generator's responsibility. The selected target goes to `MonsterMovement` with the batch reservations. The forecast invokes the movement rules on copied monsters, preserving the live pack and RNG. Adding an observation should begin with a test that distinguishes what two monsters could actually know.

Header edits can rebuild many consumers. The developer should keep algorithm bodies in the owning implementation unless they need constant evaluation or are tiny hot accessors. The sprite registry uses inline C++17 constants with stable program-wide identity and references to complete drawings. An art edit recompiles its consumers without recompiling the simulation. A developer adding a source registers it in [CMake](CMakeLists.txt), the [direct build](scripts/build_direct.py) where needed, and the [release list](scripts/devkit-files.txt). The same change requires updated function links and a run of the [verification procedure](04-Build-Test-and-Reproduce.md).

## Difficulty and map coordinates

A grid cell is an integer key shared by terrain, adjacency, distance fields and rendering. For width $C$, flattening $(r,c)$ to $rC+c$ is a bijection on the checked rectangle. Division and remainder recover the coordinates because $0\le c<C$. It is unsafe to increment an arbitrary ID to step east. On a 7-column board, 13 and 14 differ by one but lie on opposite sides of a row boundary. The checked coordinate API and precomputed adjacency enforce the distinction. With each dimension capped at 501, valid products fit comfortably in a signed 32-bit integer. The negative sentinel must be rejected before converting to an unsigned vector index.

A difficulty profile collects policy in a value. It controls topology requirements and evidence lifetimes in addition to movement rates. Changing a number here can alter the generated graph *before* it changes an encounter. When comparing policies, distinguish a same-seed end-to-end comparison from a fixed-terrain fixture. The latter isolates sensing or movement and is the better place to debug a single decision.

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`Point::operator==`](src/core/Types.hpp#L76) | Coordinate equality compares both axes. Vector<Point> route comparisons rely on this operation. | Coordinates serve as values in route and replay comparisons. |
| [`Point::operator!=`](src/core/Types.hpp#L78) | Inequality delegates to equality so the two operators remain consistent. | Keeping inequality tied to equality prevents inconsistent coordinate tests. |
| [`difficulty_settings`](src/core/Difficulty.hpp#L26) | Return a complete immutable balance profile. constexpr permits compile-time evaluation for known difficulty values. | A single profile feeds generation, clocks, clues and the calibration harness. |
| [`parse_difficulty`](src/core/Difficulty.cpp#L7) | Normalize a supplied difficulty token and return the corresponding enum. Used by CLI parsing and the retained stream-prompt helper. | The CLI and interactive prompt accept the same names and numbers. |
| [`prompt_difficulty`](src/core/Difficulty.cpp#L19) | Retained stream-based prompt, useful to tests/legacy callers. The graphical startup path no longer invokes it. | An invalid answer can be retried without losing the next setup input. |
| [`LocationHint::center`](src/ai/Monster.hpp#L14) | Return the integer midpoint of the delivered bounds. | Lead assignment and search use the same representative even near map edges. |
| [`LocationHint::contains`](src/ai/Monster.hpp#L18) | Membership query for candidate hunting destinations inside a clue rectangle. | Listeners can plan from rectangular evidence without a hidden player coordinate. |
| [`MazeGraph::MazeGraph`](src/maze/MazeGraph.cpp#L7) | Validate dimensions and establish grid storage and endpoints. | The graph can be constructed without a player, a renderer or a clock. |
| [`Maze::Maze`](src/simulation/Maze.cpp#L6) | Construct the terrain, player, log destination, profile and seeded generator in member order. | Normalizing the grid at construction establishes valid dimensions for every index. |
| [`MazeGraph::id`](src/maze/MazeGraph.hpp#L31) | Checked coordinate-to-index conversion. Returning -1 lets callers reject out-of-bounds neighbors uniformly. | A compact integer key indexes the terrain and every navigation field. |
| [`MazeGraph::point`](src/maze/MazeGraph.hpp#L35) | Inverse flattening for valid, nonnegative indices: integer division yields row and remainder yields column. | Coordinates are needed for corridor geometry, input and drawing. |
| [`MazeGraph::walkable`](src/maze/MazeGraph.hpp#L37) | Terrain-only traversability query, deliberately independent of monsters and the player. | One terrain predicate keeps movement and search consistent at the border. |
| [`MazeGraph::manhattan`](src/maze/MazeGraph.hpp#L41) | Compute the Manhattan heuristic between two valid cells. It ignores walls and therefore underestimates corridor distance. | The inexpensive lower bound rejects obviously distant acoustic candidates. |
| [`MazeGraph::neighbors`](src/maze/MazeGraph.hpp#L46) | Return the precomputed four-neighbor array by const reference. Consumers must supply a valid cell index. | A common cardinal adjacency order makes traversals reproducible. |
| [`MazeGraph::offsets`](src/maze/MazeGraph.hpp#L48) | Give the four changes in cell index in cardinal order. | The mask identifies valid sides before a whole-grid search adds the offset. |
| [`MazeGraph::degree`](src/maze/MazeGraph.hpp#L50) | Expose cached graph degree for junction and dead-end heuristics. | Searchers need to distinguish junctions, corridor interiors and tips. |

</details>

## Generation, graph and patrol coverage

Generation constructs a connected carved maze, proposes loops and certifies route diversity before spawning actors. The test concerns *simple paths between two specified endpoints*. Adding a loop behind a single articulation can raise the cycle rank while leaving exactly one escape route. Read the bridge test and the vertex-biconnected block test together. They use explicit DFS stacks, which move the worst-case traversal depth off the process call stack. Rebuilding topology also invalidates caches, clears cell histories and rebuilds the exit-rooted tree. A terrain edit followed by an old distance lookup is a semantic error even if every index stays in bounds.

Full reverse BFS answers repeated queries to the same destination with one array. For each reachable non-goal cell at distance $k>0$, a shortest path supplies a neighbor at $k-1$. Descending this potential reaches the goal in exactly $k$ steps on static unoccupied terrain. The bounded field serves a different consumer. Its radius-plus-one value lets a caller make a conservative bound outside the explored ball. A stamp and generation counter allow reuse without clearing the entire grid on every search. The returned shared pointer keeps a field alive through cache eviction. The local pool must likewise avoid rewriting arrays still pinned by a forecast. Epoch wrap requires a real clear before a numeric stamp can recur.

The return type of `distance_field` has two independent properties:

```cpp
std::shared_ptr<const std::vector<int>> distance_field(int destination);
```

Here `shared_ptr` expresses lifetime and the inner `const` restricts mutation through that handle. A caller may retain the exit field while 24 other goals displace it from the cache. A reference directly into a recycled buffer would still compile, and might return plausible *wrong distances*. This is precisely where a memory-safety test can pass while a replay diverges. To diagnose it, retain a small field, request enough distinct source/radius pairs to trigger recycling, and re-read the original distances. To diagnose a stale adjacency bug instead, hash or regenerate the terrain and compare fields only after rebuilding the graph. [Full and bounded fields](src/maze/MazeGraph.cpp#L184)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`Maze::generate`](src/maze/MazeGenerator.cpp#L8) | Generate terrain until the profile topology certificate passes, falling back to adding connections after 64 attempts so generation always terminates. Then spawn monsters. | Seeded carving supplies a new playable maze with reproducible terrain and spawns. |
| [`Maze::route_diversity_met`](src/maze/MazeGenerator.cpp#L90) | Apply the selected profile’s route-diversity requirement to the current terrain. | A shared acceptance rule enforces the profile’s required route diversity. |
| [`Maze::add_connections_until_diverse`](src/maze/MazeGenerator.cpp#L98) | Generation fallback: open connecting walls in seeded batches until the requirement holds. Always terminates. | Bounded retries keep awkward thin grids from spending unbounded time regenerating. |
| [`MazeGraph::has_at_least_two_solutions`](src/maze/MazeGraph.cpp#L22) | Determine whether at least two distinct simple entrance-to-exit paths exist in O(V+E), using iterative bridge analysis. | An alternate route must help get from the entrance to the exit. |
| [`MazeGraph::solution_diversity`](src/maze/MazeGraph.cpp#L64) | Compute a capped lower-bound certificate for up to four simple solutions, with optional minimum-size filtering of useful cyclic blocks. | A conservative lower bound checks Low's extra choices without enumerating paths. |
| [`MazeGraph::rebuild_graph`](src/maze/MazeGraph.cpp#L116) | Recompute adjacency, prune branches, rebuild exit fields and invalidate stale distances. | Graph caches depend only on the terrain. Actor and beam buffers are invalidated by the session. |
| [`Maze::rebuild_graph`](src/simulation/Maze.cpp#L13) | Rebuild adjacency, dead-end structure, cached fields, the exit chokepoint tree, patrol regions, and the terrain signature after terrain changes. | Reusing the graph makes frequent sensing and movement queries inexpensive. |
| [`MazeGraph::terrain_signature`](src/maze/MazeGraph.cpp#L167) | FNV-1a hash of the terrain, recorded when caches are rebuilt. | Changing terrain invalidates every derived path field. |
| [`MazeGraph::verify_graph`](src/maze/MazeGraph.cpp#L175) | Debug-only check that terrain was not edited without rebuild_graph(). | Debug builds catch map edits that would otherwise produce stale routes. |
| [`Maze::reset_game`](src/simulation/Maze.cpp#L27) | Reset a run’s dynamic state, including clues, detour history, and patrol regions, without carving a map or reseeding the RNG. | An independent replay starts with fresh clocks, clues, lessons and solver memory. |
| [`Maze::spawn_monsters`](src/simulation/Maze.cpp#L53) | Place monsters in distinct cells at least two steps from the player. Their spawn-relative deadlines stay frozen until the first input. | Distinct initial positions avoid immediate stacking and favor room to start. |
| [`MazeGraph::distance_field`](src/maze/MazeGraph.cpp#L184) | Return a shared reverse BFS field from a least-recently-used cache. A miss traverses the whole terrain graph. | Repeated queries to the same destination can reuse exact corridor distances. |
| [`MazeGraph::LocalField::at`](src/maze/MazeGraph.hpp#L72) | Read the distance under this field’s generation stamp, or return its radius plus one. | A truncated search still needs a safe distance for cells beyond its radius. |
| [`MazeGraph::local_field`](src/maze/MazeGraph.cpp#L212) | Build or reuse a bounded BFS by source and radius. Threat forecasts and step listeners can request different bounds. | Short-range threat and hearing queries avoid exploring a whole large maze. |
| [`MazeGraph::build_exit_tree`](src/maze/MazeGraph.cpp#L254) | Iterative Tarjan traversal rooted at the exit that marks route chokepoints. | Precomputed articulation relationships make frequent cutter assignment practical. |
| [`Maze::exit_chokepoints`](src/ai/Interception.cpp#L8) | List cells every route from a clue cell to the exit must pass, with exact distances. | An assigned intercept should sit on a route the player actually has to traverse. |
| [`Maze::mark_region`](src/ai/Inspection.cpp#L7) | Record that a monster covered an 8x8 patrol region. | A visit by one agent can spread later patrols across the pack. |
| [`MonsterAI::region_age`](src/ai/MonsterAI.cpp#L6) | Time since any monster entered the region containing a cell. | Patrol decisions need a comparable age for each candidate region. |

</details>

## Diagnostics and encounter measurements

Telemetry exposes different units. An episode counts entry into Backstage, an order assigns a job and a withdrawal step records an actual change of cell. In a blocked junction the first two can occur without the third. Similarly, the current menace level is a sample, while the radio total is cumulative. Subtract counters across known simulation timestamps and preserve the seed, profile, board dimensions and monster count alongside them. A count by itself cannot establish that the player experienced a breather.

The seed-26 Medium trace provides a concrete audit. Menace crosses the entry threshold at 21.800 s, a retreat is ordered, and Backstage ends at 23.200 s. Nine physical retreat steps are attributed to the run. The outcome at 30.800 s is an escape, but that single observation cannot identify which decision caused it. To evaluate alternate policies, measure corridor clearance under matched seeds and report how many runs actually entered the measurement window. [Encounter trace](artifacts/results/director-relief.log)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`Maze::configuration_summary`](src/simulation/Diagnostics.cpp#L8) | Compose the startup summary, including hearing radius, interceptors, sight, and search time, without modifying state. | A player can reproduce a run using the settings printed at startup. |
| [`Maze::director_hint_width`](src/simulation/Diagnostics.cpp#L34) | Nominal uncertain rectangle width equals base side length plus twice the padding. Actual bounds may be clipped by map size. | Tests can observe the local clue footprint during relief. |
| [`Maze::director_phase`](src/simulation/Diagnostics.cpp#L36) | Expose the director's current intensity phase. Positive clue padding corresponds to RELIEF. | The HUD and traces need a consistent name for confinement precision. |
| [`Maze::menace`](src/simulation/Diagnostics.cpp#L38) | Read the Director’s current pressure score from 0 to 100. | Pressure can be compared between otherwise identical encounter replays. |
| [`Maze::withdrawing`](src/simulation/Diagnostics.cpp#L40) | Read the Backstage pacing flag. | The HUD can show Backstage while confinement precision has a separate state. |
| [`Maze::withdrawal_episodes`](src/simulation/Diagnostics.cpp#L42) | Read the count of Backstage episodes begun in this run. | Telemetry distinguishes a new withdrawal episode from another retreat step. |
| [`Maze::withdrawal_steps`](src/simulation/Diagnostics.cpp#L44) | Read the number of cardinal steps physically taken under a withdrawal order. | The release fixtures can distinguish a physical retreat from a duty assignment. |
| [`Maze::junction_scans`](src/simulation/Diagnostics.cpp#L46) | Read the number of junction scans performed in live play. | A real pause at a junction is observable in headless validation. |
| [`Maze::director_reports`](src/simulation/Diagnostics.cpp#L48) | Return the cumulative broadcast count for the HUD, terminal and regressions. | Radio activity can be measured independently of local footsteps. |
| [`Maze::radio_area_label`](src/simulation/Diagnostics.cpp#L51) | Format the current strategic footprint for diagnostics without changing simulation state. | Edge clipping changes what the player actually sees reported on a rectangular map. |
| [`Maze::route_progress_percent`](src/simulation/Diagnostics.cpp#L58) | Calculate the greatest fraction of the entrance-to-exit corridor distance covered so far. | Backtracking should preserve progress already earned in the radio ramp. |
| [`Maze::radio_interval_ms`](src/simulation/Diagnostics.cpp#L68) | Interpolate the normal radio cooldown from the opening interval to its full rate at 50% best progress. | An opening search can expire before the next broadcast while late pursuit tightens. |
| [`Maze::auto_recovery_target`](src/simulation/Diagnostics.cpp#L76) | Expose only the active recovery waypoint ID for testing/diagnostics, or -1 if none. | Recovery detours can be inspected independently of the displayed full route. |
| [`Maze::hearing_radius`](src/simulation/Diagnostics.cpp#L80) | Compute acoustic reach in walkable steps using the profile and longer map axis. | Corridor sound should scale with map size and remain consistent at walls. |
| [`Maze::auto_boldness`](src/simulation/Diagnostics.cpp#L85) | Solver loop-detection level from detours in the last 20 seconds (0–4). | Repeated detours should influence the solver’s appetite for another retreat. |
| [`Maze::cell_label`](src/simulation/Diagnostics.cpp#L96) | Format a terrain-valid cell for logs. This utility does not grant monsters player-position access. | Uniform point formatting makes movement traces comparable. |
| [`Maze::log_event`](src/simulation/Diagnostics.cpp#L103) | Append one timestamped diagnostic event when a logging destination exists. | Headless and graphical play can expose the same timestamped events. |
| [`Maze::log_status`](src/simulation/Diagnostics.cpp#L111) | Emit a snapshot of player state, director status, and hunting/searching counts. | A compact status snapshot supports comparison across replay seeds. |
| [`Maze::monster_name`](src/simulation/Diagnostics.cpp#L130) | One-based monster label for logs. | Stable actor names let a reader follow an individual through job changes. |

</details>

## Evidence, pack duties and the Director

A successful player step emits a footstep, the bounded hearing query selects listeners, a listener records a sector and revision, and the pack assigns duties from eligible evidence. A sector rectangle can contain walls. Algorithms that need a graph origin must first choose a walkable representative. Firsthand sight can justify an exact cell, but a remote broadcast contains only a coarse region. Sharing a learned tactic across the pack gives no member a new coordinate.

A monster has three independent commitments. Sensory state describes what it knows, duty assigns responsibility for the encounter, and the Cutter role can supply an interception target. Treating them as one enum would require a product of states and obscure priority. For instance an investigator can still be Hunting when ordered to Withdraw. Its route is retained in reverse order so the next outward step is a constant-time pop from the back. For a learned ambush, nomination scans eligible listeners and minimizes a (distance, cell ID) pair. Assignment separately tests which hunter can arrive at that site in time. Conflating these two decisions used to make a later listener’s viable proposal disappear. The retreat planner accepts the actual or hypothetical pack as a parameter. Reading live teammates from inside it would make forecast decisions depend on actors at a different simulated time.

The retained withdrawal path intentionally runs from goal back toward the next move:

```cpp
for (int v = best; v != m.cell; v = retreat_parent[v])
    m.retreat_route.push_back(v);
```

For a planned leg A→B→C→D the vector holds [D,C,B]. Taking B needs `back()` and `pop_back()`, and leaves [D,C] for the next action. A supporter reserving this vector cares about membership, not iteration order. With blocked destinations, ordinary hunting may use a side step to get unstuck. Doing that on an ordered retreat could send the actor straight back toward the clue. That is why the withdrawal branch precedes the generic target-gradient branch and holds when replanning finds no outward edge. [Leg construction](src/ai/MonsterMovement.cpp#L13) · [Consumption and repair](src/ai/MonsterMovement.cpp#L61)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`RadioPolicy::radio_sector_size`](src/ai/RadioPolicy.cpp#L5) | Calculate the normal map-wide radio sector before relief padding or clipping by axis. | The Director needs a broader clue while respecting small maps. |
| [`RadioPolicy::widen_hint`](src/ai/RadioPolicy.cpp#L10) | Work on a copy of a remembered rectangle so callers choose which stored memory to replace. | Relief can reduce precision without disclosing any new location. |
| [`RadioPolicy::make_location_hint`](src/ai/RadioPolicy.cpp#L22) | Quantize an actual displacement by local or radio sector size, clip it to the board and apply current relief. | Quantization gives different hidden positions an identical local report. |
| [`RadioPolicy::sector_center`](src/ai/RadioPolicy.cpp#L31) | Compute the midpoint from the clue boundaries shared with the listener. | Hearing can compare sector transitions without storing a player cell. |
| [`RadioPolicy::clue_anchor`](src/ai/RadioPolicy.cpp#L36) | Reuse a walkable center when available and return a sentinel for an absent clue. | A walkable representative lets a rectangular clue seed real corridor searches. |
| [`Maze::note_evidence`](src/ai/PackLearning.cpp#L7) | Insert a source-clue revision into the pack’s evidence set for a pending tactic. | Several listeners and late-finishing searches can share one causal observation. |
| [`Maze::unlock_lessons`](src/ai/PackLearning.cpp#L12) | At a Director tick, unlock the best supported pending tactic with at least two distinct observations. Space unlocks by 12 seconds. | Spacing makes separate learned behaviors visible over a sufficiently long run. |
| [`MonsterAI::junction_ahead`](src/ai/MonsterAI.cpp#L14) | Search outward from a clue anchor for a usable junction beyond the leading edge of the heard heading. | A lead can intercept using heard direction and known terrain. |
| [`Maze::pack_learned`](src/simulation/Diagnostics.cpp#L91) | Read the current run’s shared unlock flag for one tactic. | Diagnostics can read a shared lesson without changing its state. |
| [`Maze::lesson_evidence`](src/simulation/Diagnostics.cpp#L93) | Count the distinct source-clue IDs credited to a tactic. | Tests distinguish observing evidence from reaching the scheduled unlock time. |
| [`Maze::clear_heard_route`](src/ai/PackLearning.cpp#L28) | Clear the heard sector, recent departures, directional streak and continuous-contact flag. | A disconnected chase or widened clue cannot complete an earlier precise route. |
| [`Maze::sector_circuit`](src/ai/PackLearning.cpp#L37) | Follow the observed sectors in order through cardinal passages and require a real closing edge back to the starting cell. | Returning after a delay also happens on straight paths and in cut-open rings. |
| [`Maze::observe_footstep`](src/ai/PackLearning.cpp#L85) | Track up to six audible departures. Credit a sustained U-turn or a continuous return compatible with a terrain cycle. | Only a continuous sequence of audible transitions supports a directional habit. |
| [`set_duty`](src/ai/PackCoordinator.cpp#L4) | Transfer pack duty, release an incompatible waypoint and cancel unfinished local-search evidence on withdrawal. | A job change must release incompatible plans and reservations. |
| [`coordinate_pack`](src/ai/PackCoordinator.cpp#L19) | Find a single eligible investigator in stable monster order. | One investigator and several perimeter agents reduce crowding on a single clue. |
| [`Maze::deliver_hint`](src/ai/DirectorRadio.cpp#L8) | Give a hearing monster the latest clue, switching it to hunting and keeping a valid target. | Physical hearing can start a hunt without teaching other agents an exact cell. |
| [`Maze::investigate_report`](src/ai/DirectorRadio.cpp#L32) | Deliver a coarse report to a monster eligible for remote investigation. | A remote report motivates a search without renewing a listener’s scent. |
| [`Maze::publish_movement_hint`](src/ai/DirectorRadio.cpp#L49) | Determine acoustic listeners, renew physical contact, publish eligible local clues and independently broadcast a strategic area. | The Director and listeners share a causal step while retaining different precision. |
| [`Maze::assign_interceptors`](src/ai/Interception.cpp#L24) | Reserve existing guards and assign eligible listeners to distinct chokepoints within the global profile cap. | Reservations spread eligible guards over reachable chokepoints or learned ambushes. |
| [`Maze::set_director_precision`](src/ai/DirectorRadio.cpp#L115) | Widen stored clues, clear precise hearing history and release stale guard targets when relief increases. | Widened clues must invalidate stale headings and targets before the next move. |
| [`MonsterMovement::retreat_anchor`](src/ai/MonsterMovement.cpp#L6) | Choose a fresh firsthand sighting or a walkable representative of this monster’s clue. | Monotone withdrawal requires an origin the actor could legitimately know. |
| [`MonsterMovement::plan_retreat`](src/ai/MonsterMovement.cpp#L13) | Explore outward edges, reject occupied or claimed cells, rank endpoints, and retain the path in reverse order. | The first step and every later step must separate from the clue. A destination alone cannot enforce this. |
| [`DirectorState::integrate_pressure`](src/ai/EncounterPacing.cpp#L137) | Accumulate nearby threats, separation and relief, apply phase decay and clamp the gauge. | One update per Director tick keeps pressure independent of rendering cadence. |
| [`Maze::pace_encounter`](src/ai/EncounterPacing.cpp#L9) | Advance menace, order a primary retreat, optionally select one sustained-pressure supporter and end the quiet interval. | Hysteresis separates entry from exit. Per-monster evidence and a two-order cap constrain how pacing can intervene. |
| [`Maze::update_director`](src/ai/EncounterPacing.cpp#L75) | Run one fixed-time director sample: confinement, relief escalation, and recovery hysteresis. A manual player standing still is not counted as confined. | Confinement relief depends on sustained movement history and recovery. |

</details>

## Simulation events, input and sensing

The scheduler advances an integer clock to the next due event and drains same-time work in source order. This makes input ordering observable: a monster can move or complete a sensory transition at the same instant as an automatic action. Deadline equality must count as due, and each handler must move its own next deadline forward or disable it. Otherwise an event can be lost at the boundary, or a loop can process the same timestamp forever. Frame time determines how much simulated time to request. The state transition itself belongs to the simulation.

The first successful manual move releases the staggered monster clocks, updates movement history, and can trigger immediate local and radio evidence. Walking into a wall does not stand in for a footstep. High visual acquisition is also a scheduled action: first notice spends a beat, confirmation can start a charge, and a confirmed hunter can track at closer range. Altering the relative order of sensory checks and movement can change who reaches a shared square. Compare timestamped transitions, not just the final board.

Four calls determine the order of events inside `advance_to`.

```cpp
now = event;
expire_monster_states();
update_director();
update_monsters();
```

Only after these calls, provided the player is still alive, can the due automatic step or held manual repeat run. For example, if scent expiry, a 200 ms Director tick and a monster move share a deadline, the Director observes the *expired* sensory state. The monster then acts under the duty selected for that state. A capture here wins the race against a pending player move. Advancing to the same destination in two calls processes the same due timestamps in the same order under the same inputs; only the intermediate overlay refresh differs. Moving a gait update into the draw loop would invalidate that argument. [Scheduler](src/simulation/Maze.cpp#L88) · [Partitioned replay tests](tests/stalker_tests.cpp)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`Maze::next_monster_state_change`](src/ai/MonsterState.cpp#L8) | Find the next scent, search or interceptor deadline. | State expiry must take effect even between two movement deadlines. |
| [`Maze::expire_monster_states`](src/ai/MonsterState.cpp#L20) | Expire roles, change an abandoned hunt into a search, and credit an in-sector tip inspection only when the local search expires. | An unsuccessful local sweep can teach the pack only what the searcher checked. |
| [`Perception::sees_player`](src/ai/Perception.cpp#L6) | Select the profile range for the monster’s current visual state and test a clear corridor. | Initial notice and an established charge have distinct legal distance windows. |
| [`Perception::line_of_sight`](src/ai/Perception.cpp#L10) | Check axial alignment, the caller’s minimum and profile maximum distance, and intervening walls. | An intervening wall must break even perfect axial alignment. |
| [`Maze::advance_to`](src/simulation/Maze.cpp#L88) | Advance the discrete-event simulation. Monster moves and state expiries are scheduled only after the player’s first input. | Frame size should never reorder simulation events or collision outcomes. |
| [`Maze::update_monsters`](src/ai/MonsterTurns.cpp#L9) | Move due monsters with a short reservation list, apply High corridor sightings and interceptor hold expiry, and track patrol coverage. | Monsters sharing a deadline need fair ordering and consistent occupancy. |
| [`Maze::set_auto_solve`](src/simulation/PlayerController.cpp#L5) | Toggle automatic assistance, reset its tactical memory, and update the overlay while preserving the existing map and actor positions. | Changing control mode releases conflicting movement timers. |
| [`Maze::move_player`](src/simulation/PlayerController.cpp#L23) | Manual movement wrapper. Both manual and automatic displacements eventually use commit_player_move. | Manual and automatic steps must use the same movement and collision rules. |
| [`Maze::begin_held_move`](src/simulation/PlayerController.cpp#L34) | Start held movement with a direction supplied by the graphical input layer. | A held key should give an immediate first step and deterministic repeats. |
| [`Maze::repeat_held_move`](src/simulation/PlayerController.cpp#L47) | Try the newest open direction at the repeat deadline. | The player can hold a turn early while continuing along a corridor. |
| [`Maze::release_held_move`](src/simulation/PlayerController.cpp#L61) | Remove the released direction and retire its reversal guard. | A remaining key can resume, even if another held direction faces a wall. |
| [`Maze::prioritize_held_move`](src/simulation/PlayerController.cpp#L71) | Move an active direction to the end of the priority list without stepping. | Lifting an alternate key can change which remaining key was pressed most recently. |
| [`Maze::cancel_held_move`](src/simulation/PlayerController.cpp#L77) | Clear all held directions and retire the repeat deadline. | Focus loss, pause and release must stop future synthetic steps. |
| [`Maze::check_outcome`](src/simulation/Maze.cpp#L118) | Resolve outcomes with capture precedence, then cancel all pending scent and search deadlines. | Capture and escape need one precedence rule in every input mode. |
| [`Maze::remember`](src/simulation/PlayerController.cpp#L84) | Append an action cell to a bounded history deque. Shared by player history and monster recent-cell memory. | Behavioral memory stays bounded during long runs. |
| [`Maze::start_timer`](src/simulation/PlayerController.cpp#L90) | Start the clock once and release frozen monsters, preserving their spawn staggering. | The first action releases actors together while preserving their spawn staggering. |
| [`Maze::update_elapsed`](src/simulation/PlayerController.cpp#L109) | Elapsed gameplay time is now minus timer_start when active. Pre-movement patrol time is therefore excluded. | The displayed result needs the last elapsed game time even after play freezes. |
| [`visit_heat`](src/solver/RoutePlanner.cpp#L6) | Return a linearly time-decayed revisit penalty without mutating stored memory. | Lingering briefly should count differently from repeatedly circling a route. |
| [`Maze::commit_player_move`](src/simulation/PlayerController.cpp#L113) | Common transaction for one cardinal move or wait: validate, update clocks/memory, publish movement information, and resolve capture/escape. | Only a successful displacement can publish movement evidence. |

</details>

## Target selection, searching and threat prediction

Suspicion is a bounded reachable set with discrete scores, not a normalized probability distribution. A clue seeds multiple walkable cells, time since the clue expands the set, and recent inspections suppress already checked candidates. At a junction a look has its own (junction, arm, time) memory. An orange marker can consequently identify a useful arm even on profiles where vision cannot certify the distant cells as inspected. The visual and acoustic knowledge rules survive the display effect.

A forecast starts with copies of all monsters and advances their due clocks and reservations. Holding copies of the route vectors matters: simulating one reverse-pop on a live retreat route would consume a future game action. Geometry caches may be reused as scratch because they do not encode learned behavior. A projected action can still diverge after actual player movement emits a clue. The solver evaluates both projected occupancy and an earliest physical arrival bound. Four edges with 126 ms left to the first move and 107 ms minimum subsequent steps yield 447 ms. Multiplying four by the roaming gait would claim safety for too long.

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`MonsterAI::target_claimed`](src/ai/MonsterAI.cpp#L30) | Determine whether another monster of the same behavior state has already selected a candidate waypoint. | Nearby hunters should spread their plans over different plausible cells. |
| [`move_period`](src/ai/Perception.cpp#L36) | Scale the base hunt interval to 130% for patrol, 115% for search or 85% during a visual charge. | Different gaits make patrol, sweep and pursuit distinguishable in motion. |
| [`Perception::sight_check`](src/ai/Perception.cpp#L23) | Sample corridor sight at a due monster action. Return no contact, a notice pause or a charge. | A visual chase requires an observable beat before it can accelerate. |
| [`Maze::inspect_cell`](src/ai/Inspection.cpp#L13) | Refresh the bounded inspection history and remember a lead’s dead-end tip check in its unresolved local clue. | The lead can credit a local trail only after visiting or seeing an in-sector tip. |
| [`recently_inspected`](src/ai/Perception.cpp#L42) | A cell is discounted until its observation ages past the inspection-memory window. | Recent inspections prevent the searcher repeatedly checking the same alcove. |
| [`Maze::scan_junction`](src/ai/Inspection.cpp#L26) | Choose an eligible arm by clue gradient, straight reach and the learned alcove bonus. Record the glance and pause for one gait period. | Remembering looks separately from confirmed inspections gives the marker direction without granting extra vision. |
| [`MonsterAI::sweep_target`](src/ai/MonsterAI.cpp#L37) | Start a sweep from the stored sector and its genuine observation time. | Directing the lead through unexplored branches creates a methodical local search. |
| [`MonsterAI::choose_target`](src/ai/MonsterAI.cpp#L83) | Prioritize firsthand sight, retreat, a Cutter assignment, a learned return, a local sweep, heading interception or ordinary patrol as appropriate. | Each sensory state and pack job needs an appropriate destination. |
| [`MonsterMovement::is_reserved`](src/ai/MonsterMovement.cpp#L55) | Membership test for the short reservation list. | Two monsters cannot claim the same place in a simultaneous movement batch. |
| [`MonsterMovement::choose_monster_step`](src/ai/MonsterMovement.cpp#L61) | Consume or repair a withdrawal path. Otherwise descend the target field with batch reservations and bounded backtracking. | Ordered retreat enforces outward progress even when an ordinary shortest path would turn back toward the clue. |
| [`Maze::forecast_monsters`](src/solver/ThreatForecast.cpp#L10) | Advance copied agents, including their individual withdrawal paths, using hypothetical occupancy and batch reservations. | A solver query must preserve live route vectors, learned evidence, scan counts and movement decisions. |
| [`earliest_arrival`](src/solver/RoutePlanner.cpp#L12) | Combine the next-move delay with remaining edges at the fastest possible gait for the difficulty. | A player planning a retreat needs a bound even if a hunter accelerates next beat. |
| [`RoutePlanner::evaluate_action`](src/solver/RoutePlanner.cpp#L20) | Evaluate one time-indexed player action under forecast occupancy and conservative/soft uncertainty rules. | A route into a branch needs enough time to leave before the mouth is sealed. |

</details>

## Automatic navigation and recovery

Global guidance, local action selection and recovery solve different optimization problems. The global field prices occupied cells and gives an exit gradient. Beam search then admits five actions, including waiting, and enforces near-term threat checks. Two arrivals at the same cell and depth can have different parent cells and different turn-back costs. Keeping the lower-ranked candidate saves work but loses part of the information necessary for a globally optimal solution. A width increase can improve some runs while also changing which later states appear.

Repeated stalls trigger bounded detour search. The score combines clearance, visitation heat, branch depth and progress. Its temporary target may increase terrain distance to the exit. That is consistent with the tactical objective of surviving the next encounter. The displayed route can extend beyond the beam horizon using guidance. Distinguish the tested first action, the hypothetical tactical prefix and the illustrative tail when diagnosing a seemingly hazardous overlay. With zero monsters the field can instead give an exact shortest path.

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`Maze::route_guidance`](src/solver/RouteGuidance.cpp#L9) | Build one byte of entry cost per cell on a cache miss. A reverse Dial sweep treats zero as blocked and charges 1 or 25 for an open cell. | A clear detour can beat the terrain-shortest path through a distant occupied cell. |
| [`Maze::terrain_exit_step`](src/solver/RouteGuidance.cpp#L63) | Select a shortest-path successor using the cached terrain field. | An empty maze only needs the shortest-path gradient. |
| [`Maze::recovery_distance_field`](src/solver/Recovery.cpp#L8) | Compute an independent occupancy-aware BFS toward a recovery waypoint. This avoids redirecting the visual exit overlay toward a temporary detour. | A committed side route needs guidance toward its own temporary goal. |
| [`Maze::finish_recovery`](src/solver/Recovery.cpp#L23) | Retire a committed detour and remember its neighborhood so the next attempt avoids oscillating between the same choices. | Completion or cancellation must release the old commitment and its cached route. |
| [`Maze::begin_recovery`](src/solver/Recovery.cpp#L37) | Choose a detour waypoint within 4,096 expansions and depth 32. Recent detours raise boldness, which weights exit progress more. | A blocked player needs a physical alternative after bounded waiting. |
| [`Maze::update_recovery`](src/solver/Recovery.cpp#L94) | Maintain an existing recovery commitment, reacting to progress, changed enemy occupancy, arrival, cutoff, or timeout. | Repeated failure and renewed progress both need to alter a detour’s lifetime. |
| [`Maze::recovery_step`](src/solver/Recovery.cpp#L121) | Select a safe adjacent step that makes progress toward the committed recovery goal, even when that step moves away from the maze exit. | A chosen detour still has to respect the current threats on the next step. |
| [`RoutePlanner::beam_plan`](src/solver/RoutePlanner.cpp#L47) | Search to the forecast horizon, sharing visit costs per cell and safety checks per cell and depth within each plan. | Bounded time-expanded planning keeps interactive replanning affordable. |
| [`Maze::choose_horizon`](src/solver/RouteGuidance.cpp#L71) | Use 18 actions of lookahead while the nearest threat is 10–36 steps away, otherwise 12. | More lookahead is worth its cost when threats are approaching. |
| [`Maze::refresh_solution_overlay`](src/solver/AutoSolver.cpp#L9) | Trace weighted successors to the exit or follow terrain when blocked. Mark occupied routes amber. | The overlay starts at the current player and reaches the exit as plans change. |
| [`Maze::plan_auto_route`](src/solver/AutoSolver.cpp#L45) | Choose between terrain guidance, a bounded wait, a committed detour, time-expanded planning and an emergency action. | A single decision point keeps waiting, emergency moves and normal routing compatible. |
| [`Maze::auto_step`](src/solver/AutoSolver.cpp#L141) | Execute one tactical action and let the common movement transaction update state, scent, outcomes, and the complete overlay. | The next action must go through the same publication and outcome logic as manual play. |

</details>

## Simulation CLI

The CLI is a second front end to the same simulation. Parsing bounds counts and timestamps before narrowing integer values; the common simulation functions then enforce the same generation and scheduling contracts as desktop play. A result of RUNNING records censoring at the selected time limit. Counting it as a capture would change the meaning of a balance measurement. Record both counts and the deadline.

For a reproducibility check, the developer holds the build, standard-library implementation, seed, dimensions, profile, action schedule and limit fixed. Compare simulated milliseconds, moves, outcome and encounter counters. Host compute time is a benchmark for that execution environment. The standard library may implement a distribution or shuffle differently across toolchains even with the same generator seed. [Build commands and seed protocol](04-Build-Test-and-Reproduce.md)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`outcome_name`](src/core/Difficulty.cpp#L32) | Map the outcome enum to consistent labels shared by HUD-adjacent diagnostics and simulation output. | Logs and calibration scripts require stable terminal outcome names. |
| [`parse_number`](src/cli/Simulation.cpp#L8) | Parse a whole nonnegative decimal argument with a caller-selected maximum, reporting overflow as a readable range error. | External numeric arguments need range and syntax checks. |
| [`run_simulation`](src/cli/Simulation.cpp#L20) | Headless CLI entry point using exactly the same Maze implementation. No OpenGL context or desktop is needed. | Automated tests can run the complete simulation with a specified seed and cutoff. |

</details>

## Artwork, wall geometry and projection

Terrain uses a single rectangle and a tile-index texture. Each cell records the neighbouring edges, material variation, prop and nearest light position. A 501 × 501 board uses 1,004,004 bytes for that texture. A fully opaque twenty-by-twenty character still needs at most 400 quads or 2,400 triangle vertices.

The [generated defaults](src/graphics/EmbeddedSprites.hpp) borrow string literals with program lifetime. The [catalog](src/graphics/MonsterArt.hpp) can also return views into shared runtime storage. Compile-time validation checks dimensions and symbols for embedded sprites. Import adds checks for alpha, eyes, placement and distinct silhouettes. The artist supplies editable shapes or transparent exports. The renderer interprets `E` as an eye material and adds an amber bar for search or a red chevron for pursuit. [Sprite, font and wall handoff](03-Graphics-Design.md)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_appearance`](src/graphics/Sprites.hpp#L29) | Resolve an integer spawn ID to an immutable appearance record. | Different silhouettes remain stable across a monster’s sensory state changes. |
| [`valid_sprite`](src/graphics/Sprites.hpp#L34) | Compile-time-capable validation of one sprite's dimensions and palette membership. | Malformed sprite rows or palette symbols would produce missing or misaligned pixels. |
| [`valid_monster_sprites`](src/graphics/Sprites.hpp#L44) | Validate the entire monster registry, including entries added in future revisions. | Every supported spawn index needs a valid drawing. |
| [`shade`](src/graphics/Geometry.cpp#L8) | Scale a colour by a constant. | A single brightness adjustment covers interactive highlights and material averages. |
| [`append_quad`](src/graphics/Geometry.cpp#L11) | Accept four quad corners and a constant color, appending to a caller-owned vertex batch. | The shared triangle representation allows a small number of draw calls. |
| [`append_floor_rect`](src/graphics/Geometry.cpp#L16) | Start a horizontal rectangle helper using opposite x/y corners. | Floor-level overlays need the same world coordinates as the maze. |
| [`build_tile_map`](src/graphics/Geometry.cpp#L23) | Encode the edge mask, texture row, prop and nearby light in four bytes per cell. | The GPU can draw terrain without allocating geometry for every wall face. |
| [`sprite_color`](src/graphics/Geometry.cpp#L89) | Map a material symbol to a color. Eyes are red while hunting and orange while searching. | Semantic palette entries let eye color communicate sensory state. |
| [`append_sprite`](src/graphics/Geometry.cpp#L114) | Emit an actor or exit as colored pixel quads in one grid cell, with optional searching-eye coloring. | Embedded pixel art can render in the 3D scene with no texture asset dependency. |
| [`append_actor_ring`](src/graphics/Geometry.cpp#L132) | Create a ground marker around the knight so its position remains recognizable when the sprite becomes small. | A ground ring helps locate a small or hovering actor on the grid. |
| [`scene_projection`](src/graphics/Geometry.cpp#L146) | Calculate a column-major 4×4 orthographic projection with fixed tilt, aspect preservation, and optional player-following zoom. | Viewport fit must stay stable across aspect ratios and zoom levels. |
| [`material_average`](src/graphics/Renderer.cpp#L37) | Sample representative material colours for distant views. | Tiny cells remain readable when one pixel covers multiple details. |
| [`append_route`](src/graphics/Geometry.cpp#L167) | Render the already-computed complete player-to-exit overlay. This function performs no path search. | Distinct clear and occupied-route colors communicate the overlay’s current cost. |

</details>

## Setup and input model

The interface uses a fixed logical canvas while GLFW reports cursor positions in window coordinates and OpenGL draws in framebuffer pixels. The conversion must apply the window-to-framebuffer ratio, then undo the centered viewport offset and scale. For a 2000×1520 framebuffer displayed in a 1000×760 window, a cursor at the window center lands at logical (500,380). On an ultrawide display the horizontal bars must also be subtracted. Testing only a 1:1 aspect ratio hides either mistake.

The edit fields keep strings while a user types. An empty string can be a valid *editing state* even though it cannot start a game. Widget validity, keyboard focus, mouse capture and activation therefore belong to separate decisions. A press on one control and release over another must not transfer activation. Reuse the same logical rectangles for display and hit testing when altering the layout.

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`UiRect::contains`](src/ui/UiState.hpp#L24) | Use half-open bounds: left/top edges are included, right/bottom excluded. Adjacent buttons therefore do not both claim a shared boundary. | Buttons and hit testing should agree at rectangle boundaries. |
| [`UiTransform::UiTransform`](src/ui/UiState.hpp#L51) | Construct the transform from framebuffer width and height, not GLFW window-coordinate dimensions. | Logical UI positions should survive resizing and letterboxing. |
| [`UiTransform::pointer`](src/ui/UiState.hpp#L56) | Convert a GLFW cursor position to UI coordinates, taking both window size and framebuffer size to account for high-DPI displays. | A pointer in window coordinates must hit its visible framebuffer control. |
| [`SetupForm::number`](src/ui/UiState.hpp#L67) | Parse a bounded decimal field into an output integer, reporting validity without throwing. | Editable setup values require strict numeric input. |
| [`SetupForm::values`](src/ui/UiState.hpp#L75) | Validate the three setup fields and obtain normalized integer game settings. | Starting a game must use the exact normalized values shown by validation. |
| [`SetupForm::error`](src/ui/UiState.hpp#L80) | Return the most relevant validation message for the current edit state. | Players need a specific reason when the Start action is unavailable. |
| [`UiState::is_field`](src/ui/UiState.cpp#L9) | Identify the three numeric fields, used consistently by typing, selection, and keyboard handling. | Typing and navigation keys should affect only a focused editable control. |
| [`UiState::field`](src/ui/UiState.cpp#L12) | Return a mutable reference to the string associated with a numeric control. | Both typing and stepping must modify the selected setup value. |
| [`UiState::show`](src/ui/UiState.cpp#L19) | Transition to a new screen while resetting transient pointer/focus state. | Screen changes must release stale focus, presses, and hover state. |
| [`UiState::widgets`](src/ui/UiState.cpp#L26) | Construct the current screen's widget list from live UI and optional maze state. The same list governs drawing and interaction. | Keyboard and pointer navigation should operate on the same widget definitions. |
| [`UiState::select`](src/ui/UiState.cpp#L80) | Move keyboard focus and arm whole-field replacement for the next digit typed. | A focused control must match the next keyboard action. |
| [`UiState::tab`](src/ui/UiState.cpp#L83) | Advance or reverse keyboard focus through enabled widgets only. | Keyboard-only players can traverse the interactive controls. |
| [`UiState::digit`](src/ui/UiState.cpp#L93) | Handle one text-input codepoint for numeric editing. | Digit input needs consistent replacement or append behavior in numeric fields. |
| [`UiState::erase`](src/ui/UiState.cpp#L102) | Implement Backspace or whole-field deletion without leaving the setup model. | Correction of numeric input should respect field selection. |
| [`UiState::step`](src/ui/UiState.cpp#L110) | Adjust a numeric field using its +/- button or Up/Down while editing. | Numeric adjustments must stay within the game’s supported bounds. |
| [`UiState::request_start`](src/ui/UiState.cpp#L120) | Validate a request to generate a game before entering Loading. | The UI must validate input before launching asynchronous generation. |
| [`UiState::activate`](src/ui/UiState.cpp#L128) | Dispatch one enabled visible control, optionally operating on the current maze. | All input devices should trigger identical underlying actions. |
| [`UiState::hit`](src/ui/UiState.cpp#L166) | Find the control under a logical UI point. | Overlapping or disabled widgets require a single hit-resolution rule. |
| [`UiState::pointer_button`](src/ui/UiState.cpp#L172) | Track a press/release pair for one logical pointer location. | Dragging off a control should cancel an unintended activation. |

</details>

## Font, shaders and rendering

The shader shares one vertex format across terrain, menu art, actors and text. A uniform selects the pass. At a pitch below four screen pixels the terrain pass switches to representative wall and floor colours so that fine details cannot hide the path. The final cue pass draws screen-sized marks above the actors.

The UI renders filled bitmap glyph cells as geometry. For an A, the first mask is decimal 14, binary 01110. The five bits, read left to right, illuminate the middle three columns. The six-unit advance leaves one column between nominal five-column glyphs. Changing just the masks preserves text metrics; changing the advance requires rechecking centered labels, button widths and HUD fit. This is a layout contract shared by measuring and drawing.

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`ui_glyph`](src/ui/Font.cpp#L4) | Resolve a character to seven five-bit font rows. This embedded bitmap font needs no font files or text library. | An embedded font makes labels portable and preserves lowercase release suffixes. |
| [`compile_shader`](src/graphics/Shaders.cpp#L7) | Compile one GLSL shader stage in the current OpenGL context and return its owned object handle. | Compiler diagnostics locate real shader failures on the user’s graphics driver. |
| [`create_shader_program`](src/graphics/Shaders.cpp#L21) | Create the shared position/color shader program used by the world and UI renderers. | One linked shader interface supports world and menu geometry. |
| [`GLSL vertex::main`](src/graphics/Shaders.cpp#L30) | Project the vertex and pass its grid coordinates and colour to the fragment stage. | Interpolated coordinates let the terrain pass find a cell for every output pixel. |
| [`GLSL fragment::main`](src/graphics/Shaders.cpp#L100) | Select colour, detailed terrain, menu image or distant terrain rendering. | One linked program supports desktop OpenGL and browser WebGL 2. |
| [`Renderer::release`](src/graphics/Renderer.cpp#L48) | Centralize cleanup for normal destruction and partially completed construction. | Construction failures and normal shutdown both need to release owned GPU objects. |
| [`Renderer::Renderer`](src/graphics/Renderer.cpp#L57) | Construct the world renderer from immutable maze terrain while an OpenGL context is current. | Static terrain and dynamic actors have different upload lifetimes. |
| [`Renderer::Renderer`](src/graphics/Renderer.hpp#L31) | Delete the copy constructor to prevent two Renderers from owning and deleting the same GL handles. | Copying a renderer would duplicate ownership of the same OpenGL handles. |
| [`Renderer::operator=`](src/graphics/Renderer.hpp#L33) | Delete copy assignment for the same exclusive-ownership reason. | Assignment would let two owners delete identical graphics objects. |
| [`Renderer::~Renderer`](src/graphics/Renderer.cpp#L97) | Release GL objects in the destructor. The application must destroy the renderer before destroying the context. | The graphics context must still be current while freeing its resources. |
| [`Renderer::change_zoom`](src/graphics/Renderer.cpp#L100) | Apply a scroll/key zoom request without changing any Maze field or simulation clock. | Zoom is a presentation choice independent of simulated movement and time. |
| [`Renderer::reset_view`](src/graphics/Renderer.cpp#L105) | Reset the visual camera to a full-maze fit. | A player can restore the whole-maze view after zooming in. |
| [`Renderer::zoom_factor`](src/graphics/Renderer.cpp#L108) | Expose the current zoom as a const accessor for verification and diagnostics. | Tests can confirm zoom limits without inspecting private GPU state. |
| [`Renderer::draw`](src/graphics/Renderer.cpp#L112) | Render the world into a caller-selected vertical viewport within the current framebuffer. | World drawing combines cached terrain with movement, clue cues and route changes. |
| [`UiRenderer::rect`](src/ui/UiRenderer.cpp#L14) | Convert a logical UI rectangle into a flat colored quad at z = 0, appending to the overlay batch. | A small set of primitive geometry supports every menu and HUD panel. |
| [`UiRenderer::border`](src/ui/UiRenderer.cpp#L17) | Draw an outline from four filled rectangles, with configurable thickness defaulting to two logical pixels. | Edges distinguish focused or selected controls against their background. |
| [`UiRenderer::text`](src/ui/UiRenderer.cpp#L23) | Render a string as enlarged 5×7 bitmap glyphs at a requested logical pixel size. | Bitmap text shares the UI batch and needs no host font installation. |
| [`UiRenderer::centered`](src/ui/UiRenderer.cpp#L33) | Center one line of bitmap text within a rectangle. | Constant glyph metrics keep button and panel labels aligned. |
| [`UiRenderer::icon`](src/ui/UiRenderer.cpp#L39) | Draw one catalog sprite in flat UI coordinates. No world tilt or camera transform is used for this illustration. | The menu preview should match the appearance assigned in play. |
| [`UiRenderer::widget`](src/ui/UiRenderer.cpp#L45) | Render a widget from the same model used by focus and pointer interaction. | One widget model keeps visual state consistent with interaction state. |
| [`UiRenderer::setup`](src/ui/UiRenderer.cpp#L90) | Draw setup labels, form guidance, the active theme, and decorative player/monster art. | Players can inspect difficulty, dimensions and count before generating a maze. |
| [`UiRenderer::hud`](src/ui/UiRenderer.cpp#L144) | Draw status and help panels: a start prompt before the first input, then time, steps, and hunting/searching counts. | Players can read active pressure and direct the game while watching the maze. |
| [`UiRenderer::release`](src/ui/UiRenderer.cpp#L170) | Release UI GPU resources during normal destruction or initialization failure. | The menu batch must be freed on error as well as normal shutdown. |
| [`UiRenderer::UiRenderer`](src/ui/UiRenderer.cpp#L179) | Construct the UI renderer with a current GL context, before any game maze is required. | A reusable UI batch avoids rebuilding GPU objects on every screen. |
| [`UiRenderer::UiRenderer`](src/ui/UiRenderer.hpp#L30) | Disable copying so UI GPU handles have one owner. | Copy construction would alias the overlay’s program, vertex array and buffer. |
| [`UiRenderer::operator=`](src/ui/UiRenderer.hpp#L31) | Disable copy assignment for the same reason. | Copy assignment would violate the overlay’s exclusive ownership. |
| [`UiRenderer::~UiRenderer`](src/ui/UiRenderer.cpp#L192) | Delete UI resources while the context is still alive. | Menu graphics resources must be released before destroying the window. |
| [`UiRenderer::draw`](src/ui/UiRenderer.cpp#L195) | Draw either a full menu screen or an overlay above a supplied maze frame. | Only the active screen should contribute UI geometry for a frame. |

</details>

### Theme data and layout

| Definition | Purpose | Design reason |
|---|---|---|
| [`upload_texture`](src/graphics/Shaders.cpp#L130) | Upload a top-down RGBA8 image with nearest sampling. | Exact texel lookup preserves both pixel art and integer cell codes. |
| [`rgb`](src/graphics/Themes.cpp#L6) | Convert packed hexadecimal RGB to normalised components. | The native palette can be compared directly with the CSS values. |
| [`unpack`](src/graphics/Themes.cpp#L29) | Expand indexed strips and palette entries into RGBA pixels. | Repeated runs of tile art share storage in the executable. |
| [`theme_info`](src/graphics/Themes.cpp#L43) | Look up a checked theme identifier. | Both renderers use the same name, colours and dimensions. |
| [`theme_tiles`](src/graphics/Themes.cpp#L48) | Decode one selected atlas. | The GPU only needs the sheet for the current run. |
| [`theme_menu`](src/graphics/Themes.cpp#L53) | Decode and size-check a native menu scene. | The browser displays the original PNG directly and omits this second copy. |
| [`UiRenderer::draw_landscape`](src/ui/UiRenderer.cpp#L65) | Cache and draw the selected landscape behind the form. | A menu frame does not have to unpack its artwork again. |
| [`UiRenderer::flush`](src/ui/UiRenderer.cpp#L236) | Submit the queued triangles and retain vector capacity. | Text and controls can follow the backdrop in a separate pass. |
| [`SetupLayout::SetupLayout`](src/ui/UiState.hpp#L31) | Choose panel anchors and control spacing from the theme. | Input and drawing agree across split, wide and centred compositions. |

## Application and native callbacks

GameApplication owns the menu state, asynchronous maze construction and the active renderer. The worker captures configuration by value and returns a CPU-side maze. The main thread takes the result and builds GPU resources with the context current. This boundary makes failure recoverable at the setup screen. A future delivering an exception needs the same cleanup path as an ordinary allocation or initialization failure. GLFW callbacks reach the active application through the window's stored pointer, so its lifetime must extend beyond every possible callback.

Pause, focus loss and replay are transitions with temporal consequences. Resetting the wall-clock baseline on resume prevents the pause from being simulated as a burst of catch-up actions. Releasing held input removes stale keystrokes on focus loss. Fixed-seed replay and new-seed replay also have different ownership of randomness. Trace a full Setup → Loading → Playing → Paused → Playing cycle when debugging clocks, and exercise the injected worker-failure fixture when altering asynchronous construction. [Application integration tests](tests/app_tests.cpp)

<details>
<summary>Functions in this section · behavior and design notes</summary>

| Function | What it does | Why it exists |
|---|---|---|
| [`GameApplication::release_hold`](src/app/GameApplication.cpp#L8) | Forget all physical keys and disarm the simulation repeat. | Input from a previous screen must not continue moving the player. |
| [`GameApplication::release_key`](src/app/GameApplication.cpp#L14) | Drop one physical key and restore priority among those still held. | Two keys can control the same direction. |
| [`GameApplication::press_move`](src/app/GameApplication.cpp#L30) | Submit a first move to the maze and retain the physical key while its timed repeats are armed. | A physical key and its held-repeat direction need a common lifetime. |
| [`GameApplication::GameApplication`](src/app/GameApplication.cpp#L39) | Construct the application from startup options, before a maze has been generated. | A fixed seed supports repeatable play while the setup remains editable. |
| [`GameApplication::discard_game`](src/app/GameApplication.cpp#L46) | Destroy world graphics before the Maze, reset reporting, and cancel any held movement key. | Re-entering setup must release the old renderer before its scene. |
| [`GameApplication::begin_generation`](src/app/GameApplication.cpp#L49) | Start background generation from a validated snapshot of the form. | Large maze generation can run while the UI continues drawing a loading screen. |
| [`GameApplication::finish_generation`](src/app/GameApplication.cpp#L65) | Poll and install a completed Maze on the thread with the current GL context. | Completed results and worker exceptions must reach the main thread safely. |
| [`GameApplication::finish_run`](src/app/GameApplication.cpp#L80) | Cancel holds, record the outcome and open the result screen. | A manual step can finish the game between two events in one input poll. |
| [`GameApplication::tick`](src/app/GameApplication.cpp#L91) | Advance the full nonnegative elapsed interval while Playing. The maze chronologically dispatches due manual repeats. | Only active play should advance the simulation clock. |
| [`GameApplication::draw`](src/app/GameApplication.cpp#L99) | Draw the world in the central reserved area and then draw the full-frame UI above it. | The game world and controls need distinct viewport regions. |
| [`ui_cursor`](src/app/InputHandler.cpp#L7) | Convert the live GLFW cursor into the logical coordinate system used by widget rectangles. | High-DPI displays require conversion between window and framebuffer coordinates. |
| [`key_callback`](src/app/InputHandler.cpp#L14) | Dispatch key events: Esc pauses, resumes, or leaves a field but never quits. Movement keys start a hold. Each release removes one key. | Each key needs one interpretation in setup, active play, pause, or results. |
| [`character_callback`](src/app/InputHandler.cpp#L69) | Receive GLFW text codepoints separately from physical-key events, enabling consistent numeric typing. | Text entry must use translated digit characters independently of key positions. |
| [`mouse_callback`](src/app/InputHandler.cpp#L74) | Translate GLFW mouse button actions into UI press/release behavior. | Mouse clicks need the same activation behavior as keyboard commands. |
| [`scroll_callback`](src/app/InputHandler.cpp#L84) | Handle mouse-wheel input as a visual zoom operation. | Scroll-wheel zoom must apply to the active world view. |
| [`focus_callback`](src/app/InputHandler.cpp#L90) | Pause on focus loss and cancel any held movement key. | Losing focus must prevent involuntary movement in the background. |
| [`initialize_glew`](src/app/Desktop.cpp#L12) | Initialize GLEW after making an OpenGL context current, then verify the capabilities this renderer actually requires. | The renderer needs confirmed driver capabilities before creating resources. |
| [`run_graphical`](src/app/Desktop.cpp#L31) | Open the native window with the shared title and run the loop, sleeping to a frame deadline while playing. | Window, context, workers and GPU owners must shut down in a safe order. |
| [`main`](src/main.cpp#L18) | Program entry point for both graphical and headless executables. | Both desktop users and automation need one versioned executable entry point. |

</details>

## Artwork import function reference

The links below follow the same definitions used in both the desktop executable and an import-enabled headless checker. The two entries for each catalog accessor cover the ordinary view and the deliberately deleted overload on temporaries.

### src/art/ArtLoader.hpp

| Function | What it does | Why it exists |
|---|---|---|
| [`ArtReport::ok`](src/art/ArtLoader.hpp#L13) | Require an accepted slot and no errors. | A silent all-default result would hide a failed import. |

### src/art/MonsterArt.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`embedded`](src/art/MonsterArt.cpp#L14) | Copy the compiled drawings into a candidate catalog. | A partial preview needs known-good values for all other slots. |
| [`validate`](src/art/MonsterArt.cpp#L23) | Check symbols, body, eyes, centering and last painted row. | An otherwise valid picture can lose its state cue or jump when flipped. |
| [`compare_shapes`](src/art/MonsterArt.cpp#L42) | Count occupied cells that differ for each pair of monsters. | Different colors alone can hide duplicate silhouettes. |
| [`decode`](src/art/MonsterArt.cpp#L53) | Bound and read an export, then select its PNG or SVG decoder. | A shared size check applies before either parser allocates input storage. |
| [`normalized`](src/art/MonsterArt.cpp#L63) | Canonicalize the filename stem and common scale suffix. | A Figma export can carry spacing or scale annotations. |
| [`index_file`](src/art/MonsterArt.cpp#L71) | Group recognized file paths by character slot. | Collecting candidates first exposes duplicates regardless of directory order. |
| [`load_files`](src/art/MonsterArt.cpp#L81) | Try each slot in a deterministic order and record any fallback. | Preview can keep valid work while strict checks reject ambiguity. |
| [`ArtReport::loaded`](src/art/MonsterArt.cpp#L121) | Count accepted slots. | The caller can distinguish an empty import from a useful partial set. |
| [`ArtReport::print`](src/art/MonsterArt.cpp#L122) | Print diagnostics and optionally the accepted material grids. | The generator consumes the same rows that passed runtime checks. |
| [`ArtLoader::read`](src/art/MonsterArt.cpp#L133) | Construct and validate a candidate before publishing its immutable storage. | Strict failures must leave no partly installed roster. |
| [`MonsterArt::load`](src/art/MonsterArt.cpp#L161) | Load with strict rules and throw a combined diagnostic on failure. | Tests and tools can require a complete set using a single operation. |
| [`ArtLoader::discover`](src/art/MonsterArt.cpp#L171) | Resolve the environment override and search for local sprite folders. | A launch from a build directory should still find project assets. |

### src/art/Palette.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::packed`](src/art/Palette.cpp#L11) | Pack renderer RGB values into an integer swatch. | Converting at a single boundary fixes channel order and rounding. |
| [`monster_art::palette`](src/art/Palette.cpp#L15) | Build a lookup table from the renderer's material colors. | The importer and drawing code must agree on the palette. |
| [`monster_art::hex`](src/art/Palette.cpp#L24) | Format an RGB value for an error message. | A designer can paste the swatch into Figma to locate the error. |
| [`monster_art::match`](src/art/Palette.cpp#L29) | Compare RGB channels with a specified tolerance. | Preview can tolerate small color conversion differences. |
| [`monster_art::lower`](src/art/Palette.cpp#L40) | Normalize case for extensions and identifiers. | An export tool may capitalize a file suffix. |
| [`monster_art::Policy::warn`](src/art/Palette.cpp#L44) | Record a correction in preview or reject it under strict policy. | A convenient preview correction must remain visible at release time. |
| [`monster_art::Policy::material`](src/art/Palette.cpp#L48) | Resolve layer identity, exact swatches, state eyes and near matches. | Semantic eyes and permanent yellow trim have different behavior. |
| [`monster_art::symbol`](src/art/Palette.cpp#L66) | Request an exact material match for a color. | Direct frame import requires unambiguous palette semantics. |

### src/art/Png.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::Image::Image`](src/art/Png.cpp#L10) | Set the simplified libpng structure version. | The decoder needs a correctly initialized interface before reading. |
| [`monster_art::Image::~Image`](src/art/Png.cpp#L11) | Free libpng resources when the scope ends. | Validation exceptions must also release decoder memory. |
| [`monster_art::read_png`](src/art/Png.cpp#L14) | Decode PNG to RGBA and verify transparency and uniform scale blocks. | Downsampling an antialiased picture would silently invent materials. |

### src/art/Svg.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::Node::get`](src/art/Svg.cpp#L15) | Read an XML attribute with an explicit fallback. | Inherited paint and optional attributes need different defaults. |
| [`monster_art::Node::number`](src/art/Svg.cpp#L19) | Read and validate a numeric attribute. | Malformed lengths must be distinguished from missing dimensions. |
| [`monster_art::Document::start`](src/art/Svg.cpp#L34) | Construct a bounded element tree as Expat enters tags. | Paint can reference a clip defined later in the file. |
| [`monster_art::Document::end`](src/art/Svg.cpp#L46) | Return to the parent when an XML element closes. | Sibling elements must receive their own inherited context. |
| [`monster_art::Document::reject_dtd`](src/art/Svg.cpp#L50) | Refuse a document type declaration. | The accepted sprite format needs no custom entity definitions. |
| [`monster_art::Document::Document`](src/art/Svg.cpp#L53) | Configure parser callbacks and require a well-formed SVG root. | Only a complete document can advance to painting. |
| [`monster_art::coordinate`](src/art/Svg.cpp#L71) | Require a transformed coordinate on the pixel grid. | Subpixel corners would make coverage ambiguous. |
| [`monster_art::reject_effects`](src/art/Svg.cpp#L76) | Reject unsupported visual attributes and effects. | The game should report features it cannot reproduce. |
| [`monster_art::transformed`](src/art/Svg.cpp#L82) | Compose a local transform with the inherited matrix. | Nested groups position their children in local coordinates. |
| [`monster_art::rectangle`](src/art/Svg.cpp#L88) | Convert rectangular geometry into transformed bounds. | Shapes and clip rectangles need consistent edge rules. |
| [`monster_art::Svg::Svg`](src/art/Svg.cpp#L101) | Initialize the SVG canvas as transparent. | Only painted cells should contribute to a silhouette. |
| [`monster_art::Svg::index`](src/art/Svg.cpp#L102) | Register clip definitions and reject duplicate IDs and styles. | Resolving references independently of paint order avoids missing clips. |
| [`monster_art::Svg::intersect`](src/art/Svg.cpp#L110) | Resolve a rectangular clip and intersect it with the active bounds. | Nested frame clips can only reduce the painted area. |
| [`monster_art::Svg::paint`](src/art/Svg.cpp#L126) | Fill grid cells using path edges and the active fill rule. | Holes and multiple contours must survive conversion. |
| [`monster_art::Svg::visit`](src/art/Svg.cpp#L182) | Traverse groups while propagating paint, transform and clipping. | Sibling elements must not leak styling into one another. |
| [`monster_art::read_svg`](src/art/Svg.cpp#L204) | Validate the 20-square viewport and render the SVG tree. | All vector input must end in the same grid used by PNG. |

### src/art/SvgGeometry.hpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::svg::Matrix::after`](src/art/SvgGeometry.hpp#L13) | Compose affine mappings in drawing order. | Translation and scaling do not commute. |
| [`monster_art::svg::Matrix::apply`](src/art/SvgGeometry.hpp#L18) | Map one point into the parent coordinate system. | All shape types should use identical transform arithmetic. |
| [`monster_art::svg::Matrix::axis_aligned`](src/art/SvgGeometry.hpp#L19) | Check that axes stay aligned or exchange places. | A diagonal transform would require a different rasterizer. |
| [`monster_art::svg::read_number`](src/art/SvgGeometry.hpp#L26) | Consume one number while advancing a parse cursor. | Transform and path lists share number syntax. |
| [`monster_art::svg::number_attribute`](src/art/SvgGeometry.hpp#L55) | Validate the entire numeric attribute. | A valid prefix cannot excuse an unsupported suffix. |
| [`monster_art::svg::parse_transform`](src/art/SvgGeometry.hpp#L64) | Parse supported SVG transformations into a matrix. | Simple exported grouping operations should preserve pixel placement. |
| [`monster_art::svg::parse_paint`](src/art/SvgGeometry.hpp#L108) | Interpret supported fill values and transparent paint. | Skipping a fill and painting black must stay distinguishable. |
| [`monster_art::svg::layer_symbol`](src/art/SvgGeometry.hpp#L143) | Recognize material IDs and semantic eye layers. | An explicit layer can signal intent when an export changes a fill. |
| [`monster_art::svg::grid`](src/art/SvgGeometry.hpp#L160) | Test proximity to a whole grid coordinate and return its integer value. | Allow floating-point roundoff without accepting fractional pixels. |
| [`monster_art::svg::parse_path`](src/art/SvgGeometry.hpp#L167) | Parse straight path commands into contours. | Orthogonal outline exports can be checked without a general vector engine. |

### src/fig/FigArchive.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::read_canvas`](src/fig/FigArchive.cpp#L9) | Read one bounded canvas.fig entry from the archive in memory. | The reader needs no extraction of unrelated files. |

### src/fig/FigFrames.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::part`](src/fig/FigFrames.cpp#L14) | Read one numeric part of a Figma layer identifier. | Parent and child references must use comparable keys. |
| [`monster_art::id`](src/fig/FigFrames.cpp#L20) | Assemble the layer identity from its component fields. | Objects from separate sessions can reuse a local number. |
| [`monster_art::whole`](src/fig/FigFrames.cpp#L25) | Validate an integral position or dimension. | Fractional layers would require resampling. |
| [`monster_art::visible`](src/fig/FigFrames.cpp#L31) | Evaluate layer visibility. | A hidden guide must contribute no pixels. |
| [`monster_art::solid`](src/fig/FigFrames.cpp#L33) | Require a supported opaque solid fill and reject unsupported styling. | Blending and effects cannot be represented by a single material. |
| [`monster_art::channel`](src/fig/FigFrames.cpp#L56) | Quantize a color channel for palette lookup. | Document colors use normalized values while the game compares bytes. |
| [`monster_art::paint`](src/fig/FigFrames.cpp#L63) | Walk child groups and paint bounds-checked, disjoint rectangles. | Layer ordering must never decide between overlapping materials. |
| [`monster_art::decode_frames`](src/fig/FigFrames.cpp#L102) | Index nodes, locate ten unique named frames and paint each slot. | Board order and unrelated reference frames must not alter spawn identity. |

### src/fig/Kiwi.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::kiwi::fail`](src/fig/Kiwi.cpp#L13) | Report an invalid Kiwi stream by throwing a diagnostic. | Decoding can abandon the candidate before any renderer sees it. |
| [`monster_art::kiwi::Reader::Reader`](src/fig/Kiwi.cpp#L21) | Borrow the input buffer for a cursor. | The schema and message can be parsed without per-read copies. |
| [`monster_art::kiwi::Reader::done`](src/fig/Kiwi.cpp#L22) | Check whether the cursor reached the end. | Parsers need to detect incomplete or trailing data. |
| [`monster_art::kiwi::Reader::take`](src/fig/Kiwi.cpp#L23) | Reserve a checked byte range and advance the cursor. | Every scalar and skipped field needs the same bounds guarantee. |
| [`monster_art::kiwi::Reader::byte`](src/fig/Kiwi.cpp#L29) | Read one byte. | Variable-length decoding shares the checked cursor. |
| [`monster_art::kiwi::Reader::le32`](src/fig/Kiwi.cpp#L30) | Read a little-endian 32-bit word. | Chunk lengths are independent of the host byte order. |
| [`monster_art::kiwi::Reader::uint32`](src/fig/Kiwi.cpp#L34) | Decode an unsigned variable-length integer with an overflow check. | Oversized tags or lengths cannot wrap silently. |
| [`monster_art::kiwi::Reader::integer`](src/fig/Kiwi.cpp#L44) | Restore a signed integer from its encoded magnitude and sign. | Schema type references can be negative. |
| [`monster_art::kiwi::Reader::real`](src/fig/Kiwi.cpp#L49) | Undo Kiwi float bit rotation and handle compact zero. | Layer sizes and paint values use that encoding. |
| [`monster_art::kiwi::Reader::string`](src/fig/Kiwi.cpp#L59) | Read a bounded, terminated string view. | An unterminated field must not reach into another allocation. |
| [`monster_art::kiwi::Reader::chunk`](src/fig/Kiwi.cpp#L67) | Inflate a size-limited Zstandard or raw DEFLATE block. | Both supported snapshot encodings need an output bound. |
| [`monster_art::kiwi::Definition::at`](src/fig/Kiwi.cpp#L106) | Look up a schema member by its encoded identifier. | A field number has meaning only within its type. |
| [`monster_art::kiwi::useful`](src/fig/Kiwi.cpp#L113) | Select the fields needed for character extraction. | Unrelated document data need not be retained. |
| [`monster_art::kiwi::Decoder::charge`](src/fig/Kiwi.cpp#L130) | Account for decoded values against the allocation budget. | A short input can describe very large collections. |
| [`monster_art::kiwi::Decoder::set_text`](src/fig/Kiwi.cpp#L134) | Store retained text with length accounting. | Keeping strings must respect the decoder budget. |
| [`monster_art::kiwi::Decoder::field`](src/fig/Kiwi.cpp#L140) | Decode a scalar or repeated field and skip unused byte arrays. | Unneeded fields must still advance the cursor correctly. |
| [`monster_art::kiwi::Decoder::read`](src/fig/Kiwi.cpp#L156) | Interpret a value from the schema under a recursion limit. | The file supplies the structure of nested messages. |
| [`monster_art::kiwi::Decoder::Decoder`](src/fig/Kiwi.cpp#L189) | Read the schema and construct type definitions. | Field order and numbers can vary between file versions. |
| [`monster_art::kiwi::Decoder::decode`](src/fig/Kiwi.cpp#L217) | Decode the root message from an inflated buffer. | The frame walker requires a single consistent node tree. |
| [`monster_art::kiwi::read_message`](src/fig/Kiwi.cpp#L228) | Check the canvas signature and pass the schema and payload to the decoder. | Archive handling and binary interpretation can fail independently. |

### src/fig/Kiwi.hpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::kiwi::Value::get`](src/fig/Kiwi.hpp#L16) | Look up a named field with a missing-value fallback. | Optional properties can be absent in compact snapshots. |
| [`monster_art::kiwi::Value::num`](src/fig/Kiwi.hpp#L21) | Return a numeric field or its declared default. | Absent transform entries need identity defaults. |

### src/graphics/MonsterArt.hpp

| Function | What it does | Why it exists |
|---|---|---|
| [`monster_art::slot_name`](src/graphics/MonsterArt.hpp#L17) | Map a slot number to its external filename stem. | Every loader and diagnostic should use the same public names. |
| [`MonsterArt::view`](src/graphics/MonsterArt.hpp#L28) | Return borrowed material rows from the override or compiled storage. | The drawing API can consume both without a per-frame pixel copy. |
| [`MonsterArt::sprite`](src/graphics/MonsterArt.hpp#L43) | Resolve a monster by its stable spawn index. | A cosmetic override must preserve gameplay identity. |
| [`MonsterArt::knight`](src/graphics/MonsterArt.hpp#L46) | Return a view of the player drawing. | Setup and gameplay share a single knight. |
| [`MonsterArt::exit`](src/graphics/MonsterArt.hpp#L47) | Return a view of the exit drawing. | The goal uses its own slot outside the monster roster. |
| [`MonsterArt::sprite`](src/graphics/MonsterArt.hpp#L48) | Delete monster access on a temporary catalog. | Borrowed monster rows could otherwise dangle immediately. |
| [`MonsterArt::knight`](src/graphics/MonsterArt.hpp#L49) | Delete knight access on a temporary catalog. | A player preview must retain its storage owner. |
| [`MonsterArt::exit`](src/graphics/MonsterArt.hpp#L50) | Delete exit access on a temporary catalog. | A goal preview must retain its storage owner. |

### src/graphics/Renderer.cpp

| Function | What it does | Why it exists |
|---|---|---|
| [`append_state_cue`](src/graphics/Renderer.cpp#L13) | Project the actor and draw a search bar or hunting chevron. | Eye pixels alone can disappear when a large maze is fitted to the window. |
