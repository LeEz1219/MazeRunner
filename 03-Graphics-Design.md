# MazeRunner V5.5.0 graphics design

[Choose a theme](#choose-a-theme) · [Figma brief](#figma-brief-for-a-complete-redraw) · [Rendering](#1-existing-graphics-implementation) · [UI and HUD](#2-ui-structure-and-redesign-boundaries) · [Preview artwork](#preview-and-approve-artwork) · [Rebuild themes](#rebuild-the-theme-artwork)

## Choose a theme

MazeRunner V5.5.0 includes six sets of pixel art. **Moonkeep** is the default. Changing the theme updates the menu painting, walls, paths, lights, exit, route and HUD. It preserves the difficulty, dimensions and monster count. With the same seed, settings and build, switching themes leaves the maze and monster behavior unchanged.

- **Desktop** — Use the arrows beside the theme name at the bottom of Setup, or press Left or Right when a number field is inactive. The selector wraps in both directions. Use Tab or Shift+Tab to focus controls and Enter or Space to activate them.
- **Browser** — Use the theme buttons or the compact selector with previous and next arrows. When local storage is available, the browser remembers the theme under `mazerunner.theme`. The game also works with storage disabled. Choose **Custom** for separate width and height fields. **How to play** includes the seed setting.

Start with **33 × 33, Medium, six monsters**. The 33, 63 and 101 square presets change only the dimensions. Custom sides accept 5–501 cells and round even values up. The monster count accepts 0–10. To switch themes after starting, pause and choose **New Game** or use **Change Setup** on the result screen.

![Moonkeep setup showing the theme selector and run settings](artifacts/screenshots/setup.png)

The first column opens each menu painting. The second opens its full tile sheet.

| Theme and menu artwork | Walls and paths | Light and decoration | Exit | Clear route |
|---|---|---|---|---|
| [Moonkeep](art/Themes/moonkeep/menu.png) | [Violet stone · Slate floor](art/Themes/moonkeep/tiles.png) | Wall torch · Wild ivy | Castle gate | `#68C9FF` |
| [Neon Eclipse](art/Themes/neon-eclipse/menu.png) | [Neon alloy · Light grid](art/Themes/neon-eclipse/tiles.png) | Power core · Circuitry | Warp gate | `#55FCFF` |
| [Sakura Moon](art/Themes/sakura-moon/menu.png) | [Clay tiles · Cedar path](art/Themes/sakura-moon/tiles.png) | Lantern · Blossoms | Torii gate | `#FBDD95` |
| [Frostwatch](art/Themes/frostwatch/menu.png) | [Glacial ice · Frozen lake](art/Themes/frostwatch/tiles.png) | Ice lamp · Crystals | Frost gate | `#FFDA80` |
| [Ember Crown](art/Themes/ember-crown/menu.png) | [Basalt · Cinder path](art/Themes/ember-crown/tiles.png) | Brazier · Obsidian | Forge gate | `#FFCC5F` |
| [Sunken Keep](art/Themes/sunken-keep/menu.png) | [Sea stone · Tidal floor](art/Themes/sunken-keep/tiles.png) | Moon pearl · Coral | Reef gate | `#63F9F1` |

## Read the maze

The knight has a ring in the theme’s accent color. Follow the green-lit gate to escape. Auto-solve draws the route in the color listed above when it avoids monsters. **Amber** signals a route that may cross an occupied cell. The line ends at the gate threshold so the doorway stays visible.

| State | Eyes | Marker above the monster |
|---|---|---|
| Patrol | Gold | None |
| Searching | Orange | Amber bar |
| Hunting | Red | Upward chevron in the theme’s hunt color |

The small amber **diamond** shows where a monster looked during a search. On High, it also marks a first sighting. The diamond ends at the scan deadline. A hunter keeps its chevron while the hunt continues.

![State markers in the gameplay viewport](artifacts/screenshots/states.png)

## Figma brief for a complete redraw

The designer creates the menus, controls, player, exit and ten monsters in Figma. A separate review board shows how walls, routes and markers look together. The developer implements the interface, movement and rendering.

[Download the archived V5.4.6 Figma starter pack](design/MazeRunner-v5.4.6-Figma-starter.zip) · [See the current setup](artifacts/screenshots/setup.png) · [See a chase](artifacts/screenshots/hud.png) · [Meet the cast](artifacts/screenshots/monsters.png)

The archive preserves the V5.4.6 layouts, captures and examples. Its character grids still apply. For V5.5.0 menus and terrain, use the [current screens](artifacts/screenshots/), [theme artwork](art/Themes/) and the measurements below. The archive’s menu copy and screen positions belong to the earlier release.

### First character export

**A single character change requires one transparent PNG and a link to its editable frame.** For a quick test, the designer drags `editable/goblin.svg` into Figma, changes the tunic to **#3066DE** and exports the outer frame as `goblin.png` at **1×**. The file should measure **20 × 20 pixels**. The developer can preview that goblin alongside the other eleven built-in drawings without rebuilding.

The desktop game loads local character artwork at startup. The Figma link lets the developer inspect the design. The exported files supply the artwork that appears in play.

| Scope | Designer deliverables | Developer preview |
|---|---|---|
| One character or a few | One transparent PNG per changed character, in **Characters** | A preview with the remaining characters filled in by the game |
| All ten monsters | Ten named PNGs, plus the knight and exit for a complete cast | A whole-set check and a gallery in spawn order |
| An editable vector drawing | SVG with the material groups below, in a separate **Editable** folder | A second preview route for supported shapes |
| All ten monster frames in one local Figma file | Optional **.fig** copy in its own folder, with PNGs as a fallback | A preview of all ten masters on a build with the optional reader |
| A menu, font, wall, marker or animation idea | Editable frames and review images with notes | A reference for the developer to implement. These screens do not replace the game interface automatically. |

The full checklist applies to a complete redesign. A single character change follows [the drawing exercise](#c-draw-the-knight-exit-and-ten-creatures).

**Initial review.** The designer presents one Setup screen, the knight and goblin side by side, and a maze corner containing both characters. The reviewer identifies the player, selected difficulty and start button. Any ambiguity at this stage is easier to correct before the designer draws the other nine monsters.

### Full redesign deliverables

The designer supplies **one editable Figma link and one ZIP** with three folders.

| ZIP folder | Contents | PNG dimensions |
|---|---|---|
| **Characters** | Twelve transparent drawings with the exact filenames in the cast list | 20 × 20 pixels |
| **Screens** | Ten screen previews named as listed below, from `01-setup.png` to `10-caught.png` | 1000 × 760 pixels |
| **Review** | Four boards named `controls.png`, `cast.png`, `world.png` and `sizes.png` | Frame sized to the content, with readable labels at 1× |

The full set contains **26 PNGs**. The developer loads only the twelve character files into the game. The screens and review boards explain layout, states and behavior. The designer keeps the originals editable in Figma. The developer handles conversion, programming and testing.

### Figma file setup

1. The designer extracts the starter pack and opens **OPEN-FIRST.html** in a browser. The folders stay together so the guide can display its SVGs and game captures.
2. The Figma file has six sections or pages named **Start**, **Components**, **Screens**, **Characters**, **World** and **Review**. Start lists the revision date, approvals and open questions.
3. The color profile is **sRGB**. Locked references sit below the editable artwork. Layer names describe their purpose, such as **Start button**, **Difficulty selected** or **Eyes**.
4. On Screens, create a **1000 × 760** frame. Place a current desktop capture in it with its proportions locked. Crop any outer margins. Keep the reference on a locked layer below editable components.
5. Where a playfield is needed, take the maze area from the [HUD capture](artifacts/screenshots/hud.png). Exclude its buttons and labels so they appear only once.

### A. Draw ten screen previews

The ten frames show different moments in one game. The designer duplicates frames between states and reuses the same components. The **HUD** displays time, steps and danger during play.

| Frame and export name | What the player must be able to see |
|---|---|
| `01-setup` | Selected theme and landscape, difficulty, three presets, custom dimensions, monster count and roster, start and quit. Show the default 33 × 33 Medium run with six monsters. |
| `02-error` | Enter 999 in Width. Show the field warning and disabled start control. See the [invalid form](artifacts/screenshots/setup-invalid.png). |
| `03-loading` | Knight and the two loading lines. See [loading](artifacts/screenshots/loading.png). |
| `04-ready` | Maze, knight, gate, MOVE OR PRESS G TO START, Auto-solve off, Pause and controls. The clock is stopped. |
| `05-playing` | Time, steps, difficulty, director phase, menace, radio count and report area. Include the ordinary route. |
| `06-search` | Search count, amber bars and a separate diamond beside an investigator looking down a passage. |
| `07-hunt` | Hunt count, chevrons and an amber risk route. Show a mixed search and hunt example on the controls board. |
| `08-paused` | [Paused panel](artifacts/screenshots/pause.png) with Resume focused, New Game and Quit. Remove the live buttons. |
| `09-escaped` | YOU ESCAPED!, elapsed seconds, steps, Play Again focused, Change Setup and Quit. |
| `10-caught` | CAUGHT! and the same result controls. Make the outcome clear in grayscale. |

### B. Build reusable controls and show how they change

For each control show normal, hover, pressed, keyboard focus and disabled states where applicable. Keep the selected difficulty and preset distinct from keyboard focus. Include an empty field, selected digits, a validation error and monster counts of 0, 6 and 10. Check that **Neon Eclipse** fits the wide panel and **Frostwatch** fits the centered panel.

The table uses desktop design pixels from the top left. The complete control definitions live in [SetupLayout](src/ui/UiState.hpp) and [UiState::widgets](src/ui/UiState.cpp).

| Element | X, Y | Width × height |
|---|---|---|
| Right-hand panel for Moonkeep, Sakura Moon, Ember Crown and Sunken Keep | 510, 22 | 478 × 622 |
| Neon Eclipse lower panel | 0, 332 | 1000 × 428 |
| Frostwatch centered panel | 262, 219 | 476 × 535 |
| Theme selector | 296, 688 | 408 × 48 |
| Top status strip | 18, 16 | 964 × 62 |
| Auto-solve / Pause | 560, 22 · 836, 22 | 260 × 48 · 130 × 48 |
| Maze area at the design size | 0, 94 | 1000 × 608 |
| Bottom hints | 18, 711 | 964 × 35 |
| Pause / result panels | 284, 224 | 440 × 332 · 440 × 396 |

### C. Draw the knight, exit and ten creatures

The characters in this version are small flat drawings that face the player. Each **master** is the one drawing the game uses. The designer paints the shading, shine, cloth, fur or stone markings directly into that drawing. One facing per character is enough. The game handles turning and hovering, and draws the player ring in the theme’s accent color.

![The knight and ten monsters in the arranged gallery](artifacts/screenshots/monsters.png)

| Exact filename | What should still read at a tiny size |
|---|---|
| `knight.png` | A clear helmet and plume, with a distinct shield side. The game adds the ring in the theme’s accent color. |
| `exit.png` | A green doorway with an open center. The opening stays visible beside each theme’s wall. |
| `goblin.png` | Wide pointed ears and a compact body. |
| `demon.png` | Two high horns and broad shoulders. The horn tips stand clear of the head. |
| `wraith.png` | A hood and tapering, floating hem. Gaps separate the hanging edges. |
| `skeleton.png` | A pale skull, thin limbs and visible gaps between bones. |
| `slime.png` | A low, broad mound with a simple highlight. |
| `bat.png` | Outstretched wings with clear gaps under the tips. |
| `spider.png` | Thin separated legs around a central body. The outline differs from the bat. |
| `stone-golem.png` | A squared head, heavy fists and a wide stance. |
| `evil-eye.png` | One dominant floating eye. The central pupil remains legible. |
| `mushroom.png` | A broad cap and narrow stem. A gap separates the cap from the face. |

**Vertical placement.** The grid runs from row 0 at the top to 19 at the bottom. The lowest painted square includes any tail or trailing robe. A goblin’s one-pixel foot at Y 18 leaves row 19 blank.

| Last painted row | Blank rows below | Drawings |
|---:|---:|---|
| 15 | 4 | bat |
| 16 | 3 | spider |
| 18 | 1 | goblin, demon, skeleton, slime, stone-golem, evil-eye, mushroom, exit |
| 19 | 0 | wraith, knight |

**Goblin example.** The same workflow applies to the other eleven drawings.

1. The designer creates a transparent **20 × 20** frame named **goblin**, enables Clip content and sets a 1-pixel square grid. At high zoom, the empty space around the ears and feet should remain visible.
2. The designer places `reference/goblin.png` at X 0, Y 0 with a size of 20 × 20, locks it and aligns `editable/goblin.svg` above it. The ears and feet provide alignment marks if the import trimmed empty space. The reference then stays hidden.
3. For a blue tunic, the designer selects **material-T**, sets the fill to **#3066DE** and renames the group **material-B**. Rectangles have whole-pixel positions and dimensions. Each square is fully opaque or empty. Strokes, blur, shadows, gradients and translucent edges interfere with import. A centered body stays in place when mirrored.
4. The **Eyes** layer contains the four gold eye squares. The same name applies to every monster regardless of eye count. **#FFD43B** changes color in play. Permanent yellow trim uses **#FFD46E**.
5. The **cast** board shows three copies in order. Roaming has gold eyes, searching uses **#FF851A** and hunting uses **#FF1F14**. Only the Eyes layer changes. The starter includes `art/Cast.png` for comparison. Only the roaming master belongs in Characters.
6. With references and guides hidden, the designer exports the **outer frame** as a **1× PNG**. The file should measure **20 × 20**. A 40 × 40 file indicates a 2× export. A smaller file often means only the painted shapes were selected. A white box indicates a visible background.

![Monster drawings with roaming, searching and hunting colors](art/Cast.png)

**Color sheet.** The editable masters and the following sRGB values provide the approved swatches. Screenshot colors can shift. A new palette belongs on a separate board for approval before the designer repaints the cast.

| Family | Current drawing colors |
|---|---|
| Ink, steel, shine, bone | `#0B0D11` · `#4A596E` · `#DBEBF7` · `#F0DEAB` |
| Yellow, ochre, brown, blue | `#FFD46E` · `#D19430` · `#733B1F` · `#3066DE` |
| Red, dark red, green, dark green | `#F53036` · `#8C0F1F` · `#66C745` · `#2B6321` |
| Purple, dark purple, cyan, dark cyan | `#B54AC4` · `#5C1C6E` · `#52BAD6` · `#245782` |

The **cast** board places the knight and exit above ten monster rows. Columns show roaming, searching and hunting. The designer shows each drawing at **actual size** and **8×** on light and near-black backgrounds. A flipped copy reveals any sideways jump. The monster previews on Setup use the same cast.

### SVG and local Figma handoffs

**SVG is optional.** The names in `editable` are case-sensitive. The letters after `material-` identify colors. A brown-to-blue edit requires both a new fill and the matching group name. The designer keeps **Eyes** together and includes layer IDs during export. Conflicting names and fills can produce the old color. Flattened, masked or styled shapes are better supplied as PNGs. The test folder contains one format per character.

**A local .fig copy is optional and has tighter limits.** The starter contains [a ten-monster example](art/MazeRunner-Monsters.fig) and [a version with a blue goblin](art/Examples/Blue-Goblin.fig). Both work in the game's optional reader. Opening and resaving these generated samples in Figma Desktop has yet to be verified. The SVGs in **editable** are the starting point if the local copy will not open.

1. The designer duplicates the artwork into a small handoff file. Each monster requires an ordinary frame named after its file without `.png`, such as `stone-golem`. A page, component, group or section alone cannot replace the frame.
2. Each of the ten frame names appears once in the entire document. Review copies have different names, such as `review-goblin`. The developer receives the knight and exit as separate exports.
3. Each transparent 20 × 20 frame contains groups and opaque, square-corner rectangles. The designer leaves gaps in the face for the eyes so no two rectangles overlap. Positions and dimensions use whole pixels, with sRGB at 100% opacity. The reader excludes rotations, flips, masks, strokes, effects, components, text and image fills.
4. Where available, **File → Save local copy** produces the `.fig` file. The designer sends a file under 32 MiB beside the PNG folder. A URL, renamed ZIP or screenshot cannot substitute for the file. When local export is unavailable, the PNGs and editable link are sufficient.

### D. Show the maze, textures and markers

On the **world** board, place a straight corridor, a corner and a junction from one [tile sheet](art/Themes/). Show the north edge, raised wall lip and a wall light that extends into the passage. Use the [game view](artifacts/screenshots/game.png) to check the camera angle. Show both a full-board view and a zoomed detail.

Keep the ring, route, state marks and directional diamond on separate layers. Check that the knight remains distinct from the gate and that highlights on the terrain cannot be mistaken for an open route. For new terrain, deliver the [two source PNGs](#rebuild-the-theme-artwork) separately from the character handoff.

### E. Check sizes and deliver

The **sizes** board compares Setup and the busiest HUD at **800 × 600**, **1600 × 900** and **600 × 1000**. The interface scales proportionally and stays centered. At 1600 × 900 it occupies about 1184 pixels across, with 208 pixels on each side. The maze can fill the extra width. The designer checks the controls at fit zoom and close up against the small, wide, portrait and zoom captures.

### If a preview looks wrong

| Preview issue | Figma check |
|---|---|
| White box or fuzzy edge | The frame needs a transparent background and whole-pixel edges at 1×. |
| Character shifts when turning | A horizontally flipped copy reveals uneven weight or a cropped border. |
| A belt turns red or the eyes stay still | Eyes require **#FFD43B**. Permanent trim uses **#FFD46E**. The export contains the roaming master. |
| Two monsters look identical at small sizes | Single-color copies reveal differences in outline and gaps. At least 32 grid positions must differ in occupancy. |
| An old color persists | The designer checks the SVG group name or supplies a single PNG. The developer restarts the game with the updated file. |
| A local copy is rejected | The designer checks frame names, overlaps, fractional coordinates and missing monsters. Transparent PNGs provide a fallback. |

The designer reviews the exported images with guides hidden.

- [ ] All ten screen previews have the same outer size. No placeholder text or measurement arrows remain.
- [ ] The selected difficulty and the keyboard focus are easy to tell apart. An invalid width visibly blocks starting.
- [ ] HUD text leaves room for the buttons. The player, doorway and risky route are recognizable at small size.
- [ ] Characters contains exactly twelve transparent 20 × 20 PNGs. Only the eyes change inside each sprite. All status symbols are separate overlays.
- [ ] The four boards explain the controls, cast, world and size checks. New ideas are labeled separately.
- [ ] The editable Figma link opens for the intended team. The developer can inspect and export the approved frames, and the current revision is clearly marked.

## 1. Existing graphics implementation

### Terrain artwork and camera

The desktop OpenGL 3.3 and browser WebGL 2 builds use the same [renderer](src/graphics/Renderer.cpp), [geometry](src/graphics/Geometry.cpp) and [shader bodies](src/graphics/Shaders.cpp). The compiler selects the GLSL version and precision declarations for the target. The game draws a single rectangle for the terrain. Two textures supply the selected sheet and the map of cell properties.

[tilesets.json](art/Themes/tilesets.json) describes a **384 × 680** RGBA sheet per theme. Frames are **24 × 40**, arranged in 16 columns and 17 rows. The 24 × 24 playable cell starts at (0, 10) within each frame. The extra space accommodates raised walls and decorations that cross an edge.

| Zero-based row | Contents | Column |
|---|---|---|
| 0–7 | Eight wall variations | Exposed sides |
| 8–15 | Eight floor variations | Adjacent walls |
| 16 | Lights, wall details and exit | 0–1 lights, 2–5 details, 6 gate |

For each cell, `build_tile_map` adds **1 north, 2 east, 4 south, 8 west** when the neighbor has a different material. Outside the map counts as floor. A wall open on the north and east uses column 3. Its six-pixel raised edge can overlap the floor immediately to its north. Cell indices select stable variations. Lights require a south-facing wall and space around them. Smaller details also keep clear of the entrance, gate and nearby fixtures.

The four bytes per cell encode column, row, object and a relative light offset. Object 0 means empty. Other values are one plus the object column. The light offset distinguishes a gate’s green glow from the local lamp color. The shader applies a radial glow over 36 artwork pixels before placing the object. This avoids a new light search at every pixel. At **501 × 501**, the per-maze texture occupies **1,004,004 bytes**. The selected atlas adds **1,044,480 bytes**, independent of board size.

The camera uses a **25° orthographic tilt**. Fit shows the whole maze. Zoom follows the knight and clamps at the perimeter up to 64×. When the horizontal spacing falls below four framebuffer pixels per cell, the renderer uses average wall and floor colors and a bright exit. This keeps isolated highlights from breaking up a distant corridor. Zoom in to restore full tile detail.

### Actors and route

[MonsterArt](src/graphics/MonsterArt.hpp) selects [compiled sprites](src/graphics/EmbeddedSprites.hpp) or validated replacements. [Sprites.hpp](src/graphics/Sprites.hpp) fixes spawn order and hover flags. The knight and monsters use camera-facing 20 × 20 grids. Opaque pixels each form a quad. A desktop exit override that differs from `EXIT_SPRITE` replaces the themed gate and its glow with one custom sprite. Loading a custom goblin alone leaves the themed gate in place.

One actor pixel measures 0.044 cells. Horizontal movement can mirror the sprite. The knight bobs during a step, while the wraith, bat and evil eye hover. These offsets affect only the picture. The simulation still locates each actor in a grid cell.

The route uses a dark strip under a narrower, brighter line. Its width adjusts to projected cell size and the final segment stops halfway into the last step. Actors and the route share a depth-tested batch over the terrain. The knight’s octagonal ring uses the theme’s action color.

After the world pass the renderer projects a searching or hunting actor to screen space and draws an amber bar or hunt-colored chevron with a dark edge. Its width is 5, 7 or 11 physical pixels according to projected cell size. Patrolling has no overhead mark. A search scan or a first sighting on High draws an amber diamond 0.45 cells toward the selected direction. The screen-space pass keeps its radius between 2.5 and 6.5 physical pixels, including when the whole maze fits on screen. East and west scans also turn the sprite. The diamond disappears at the scan deadline. Its direction shows where the investigator looked. The amber route overlay separately indicates a potentially obstructed player route.

| Spawn ID | Appearance | Sprite constant | Cosmetic hover |
|---:|---|---|---|
| 0 | Goblin | `GOBLIN_SPRITE` | No |
| 1 | Demon | `DEMON_SPRITE` | No |
| 2 | Wraith | `WRAITH_SPRITE` | Yes |
| 3 | Skeleton | `SKELETON_SPRITE` | No |
| 4 | Slime | `SLIME_SPRITE` | No |
| 5 | Bat | `BAT_SPRITE` | Yes |
| 6 | Spider | `SPIDER_SPRITE` | No |
| 7 | Stone golem | `GOLEM_SPRITE` | No |
| 8 | Evil eye | `EVIL_EYE_SPRITE` | Yes |
| 9 | Mushroom | `MUSHROOM_SPRITE` | No |

![All ten monsters in an arranged rendering fixture](artifacts/screenshots/monsters.png)

The gallery places all ten appearances together for inspection. A render test removes each monster in turn and verifies that its absence changes visible pixels.

### Palette and batching

The table shows normalized RGB for character materials. `E` changes with state and `.` leaves the background visible. Theme-specific UI and world colors live in [Themes.cpp](src/graphics/Themes.cpp).

| Symbol | RGB / behavior | Intended visual role |
|---|---|---|
| `.` | No geometry | Transparent background |
| `K` | 0.045, 0.050, 0.065 | Outline / near black |
| `S` | 0.290, 0.350, 0.430 | Dark steel |
| `L` | 0.860, 0.920, 0.970 | Steel highlights |
| `W` | 0.940, 0.870, 0.670 | Bone / cream |
| `Y` | 1.000, 0.830, 0.430 | Light yellow |
| `A` | 0.820, 0.580, 0.190 | Gold / ochre |
| `B` | 0.190, 0.400, 0.870 | Blue |
| `R` | 0.960, 0.190, 0.210 | Red |
| `r` | 0.550, 0.060, 0.120 | Dark red |
| `T` | 0.450, 0.230, 0.120 | Brown |
| `G` | 0.400, 0.780, 0.270 | Green |
| `g` | 0.170, 0.390, 0.130 | Dark green |
| `P` | 0.710, 0.290, 0.770 | Purple |
| `p` | 0.360, 0.110, 0.430 | Dark purple |
| `C` | 0.320, 0.730, 0.840 | Cyan |
| `D` | 0.140, 0.340, 0.510 | Dark cyan |
| `E` | Roaming (1.000, 0.830, 0.230) · Hunting (1.000, 0.120, 0.080) · Searching (1.000, 0.520, 0.100) | Monster eyes |

The shader uses mode 0 for colored geometry, 1 for detailed terrain, 2 for native menu paintings and 3 for distant terrain. A separate screen-space batch draws state marks after the actor pass. This keeps the marks visible at fit zoom. Native Setup draws the painting before the text and controls. All texture sampling uses nearest neighbors.

## 2. UI structure and redesign boundaries

### Desktop

[UiState](src/ui/UiState.cpp) lists controls in navigation order. A control’s rectangle drives both its painting and hit testing. [UiRenderer](src/ui/UiRenderer.cpp) draws the panels, character previews, icons, text and gameplay overlays. [UiTransform](src/ui/UiState.hpp) centers the 1000 × 760 logical canvas and converts pointer coordinates through the actual framebuffer scale. The playfield uses the available width between the status and hint strips.

[InputHandler](src/app/InputHandler.cpp) routes Left and Right to the theme selector only on Setup outside a numeric field. In a field, Up and Down adjust the value, Enter or Esc returns focus to Start, and Q cannot accidentally quit. In play, WASD or the arrow keys move, G toggles auto-solve, Esc pauses, the wheel zooms and Home restores fit. Pausing, losing focus and toggling auto-solve clear held movement. Test the on-screen button as well as G so an old held key cannot move the knight after a toggle.

Desktop screen transitions follow this sequence.

```mermaid
stateDiagram-v2
    [*] --> Setup
    Setup --> Loading: Valid Start
    Loading --> Playing: Ready and focused
    Loading --> Paused: Ready without focus
    Loading --> Setup: Generation failure
    Playing --> Paused: Pause or focus loss
    Paused --> Playing: Resume
    Playing --> Result: Escape or capture
    Paused --> Setup: Change setup
    Result --> Setup: Change setup
    Result --> Loading: Play again
```

Maze generation runs on a worker. The main thread presents Loading and creates the renderer with its GL context current when the maze is ready. Release textures, buffers and programs before destroying that context.

### Browser

The [HTML setup](web/shell.html), [setup behavior](web/setup.js) and [responsive styles](web/style.css) use the same theme order as the desktop. [Packaging](web/package.py) embeds the menu PNGs for offline use. [The game controller](web/game.js) passes the selection through [the WebAssembly bridge](web/bridge.cpp) before starting the run.

[Board layout](web/board.js) scales the WebGL canvas by device pixel ratio. In a wide, fine-pointer browser the C++ UI draws the gameplay controls. HTML buttons follow their rectangles for pointer and keyboard input. On a coarse pointer or a window up to 699 CSS pixels wide, the compact layout puts visible HTML controls and a directional pad outside the playfield.

### HUD during play

![Status strip, gameplay area, auto-solve and pause buttons, and state legend](artifacts/screenshots/hud.png)

Before movement, the full-size status strip shows the theme, difficulty and **MOVE OR PRESS G TO START**. During play it adds elapsed seconds, combined manual and automatic steps, the director phase or **BACKSTAGE**, menace (M), report count (RADIO) and the current area dimensions. Nonzero SEARCH and HUNT counts can appear together. Keep both labels clear of the Auto-solve and Pause buttons.

The bottom strip pairs key reminders with the bar and chevron. Pause and result panels take over the live buttons while keeping the scene visible. The desktop [bitmap font](src/ui/Font.cpp) uses five columns, seven rows and a six-pixel advance before scaling. An unsupported character displays a question mark.

## 3. Technical reference for the full art pipeline

The character importer reads individual masters. Menu and terrain images follow a separate build step. The screen previews describe layout and controls for the developer.

### Build the character masters

The developer compares the twelve 20 × 20 exports with the approved **Characters** frames, checking whole-pixel alignment and transparent margins. Only roaming masters enter conversion. Enlarged drawings and state variants remain on the review board.

The master names are `knight`, `exit`, `goblin`, `demon`, `wraith`, `skeleton`, `slime`, `bat`, `spider`, `stone-golem`, `evil-eye` and `mushroom`. Rows run from top to bottom and columns from left to right, both numbered 0–19. The approved master supplies the baseline. In world units the box is 0.88 cells wide, centered on the cell’s horizontal midpoint, with the foot line at row-coordinate +0.82. Bottom-row pixels have zero local height. An off-center new pose will jump horizontally when mirrored. The renderer applies mirroring, bobbing and hover, so each asset needs only one facing. At 1× the outer contour alone should distinguish a bat from a wraith and a golem from a slime.

The palette below describes the input PNG. Each sRGB channel is the corresponding normalized source value multiplied by 255 and rounded to the nearest integer, with ties rounded up. Screenshots also include projection, state cues and compositing. The designer uses the roaming swatch for the **Eyes** layer, which maps to `E`. Only those pixels change to orange or red on the review board. Permanent yellow details use `Y`. Empty pixels have alpha 0 and painted pixels have alpha 255.

| Material | sRGB | Material | sRGB |
|---|---|---|---|
| `K` | `#0B0D11` | `S` | `#4A596E` |
| `L` | `#DBEBF7` | `W` | `#F0DEAB` |
| `Y` | `#FFD46E` | `A` | `#D19430` |
| `B` | `#3066DE` | `R` | `#F53036` |
| `r` | `#8C0F1F` | `T` | `#733B1F` |
| `G` | `#66C745` | `g` | `#2B6321` |
| `P` | `#B54AC4` | `p` | `#5C1C6E` |
| `C` | `#52BAD6` | `D` | `#245782` |
| `E` | `#FFD43B` | `E / Searching` | `#FF851A` |
| `E / Hunting` | `#FF1F14` | `.` | `transparent` |

In Figma the designer selects each master frame, adds a **PNG / 1×** export setting and exports with its frame name. The designer should verify that the file is really 20×20 RGBA, transparent outside the figure, at the intended sRGB values. Exporting only the visible layer group can trim the transparent border and change the pivot. The designer should keep state variants and enlarged inspection images in a separate preview directory. The strict checker can print the indexed rows from approved exports. A flattened PDF of the board is suitable for comments only. [Figma static export](https://help.figma.com/hc/en-us/articles/360040028114-Export-static-designs-from-Figma) · [Export settings and color profiles](https://help.figma.com/hc/en-us/articles/13402894554519-Export-formats-and-settings-for-static-designs)

### Preview and approve artwork

The following examples assume a completed [Ubuntu desktop build](04-Build-Test-and-Reproduce.md). The developer runs them from the folder containing `CMakeLists.txt`. CMake places the executable under `build/cmake/bin` and direct GCC places it under `build`.

```bash
game=./build/cmake/bin/mazerunnerV5.5.0
"$game" --check-art art/PNG/goblin.png
"$game" --art art/PNG/goblin.png --seed 42
"$game" --check-art design/masters --strict
"$game" --art art/PNG --strict --seed 42
"$game" --builtin --seed 42
```

With `-DMAZERUNNER_FIGMA=ON` also try these local snapshots. The second command should visibly change the goblin in Setup. `--figma` aliases `--art` and `--check-figma` invokes a strict check.

```bash
"$game" --check-figma art/MazeRunner-Monsters.fig
"$game" --art art/Examples/Blue-Goblin.fig --strict --seed 42
```

An explicit path wins over `MAZERUNNER_ART` and automatic discovery of `assets/sprites` in the working directory and near the executable. `--builtin` bypasses discovery. Direct a .fig import to the file itself. Folder scans accept PNG and SVG. Reopen the game after editing. The compiled game never contacts Figma.

| Decision | Preview | Strict review |
|---|---|---|
| Set membership | One or more files. Missing or invalid slots retain defaults. A duplicate tries SVG before PNG. | All ten monsters, knight and exit optional. Unknown art names, duplicates and errors reject the set. The header generator requires all twelve. |
| Pixel policy | PNG or SVG up to 1 MiB each. Uniform integer PNG blocks up to 8× can be reduced. A close RGB color can snap within two levels per channel. | The developer should export 1× at exact palette values. Corrections such as scaling, color rounding, state eyes or conflicting layer IDs fail. |
| Recognition | The loader checks the body, transparent space and monster eyes. Placement and silhouette warnings are visible. | Bottom rows must match the designer table. Mean occupied column must be within 0.5 of 9.5, or 1.0 for the knight. Every monster pair must differ in at least 32 occupied versus empty cells. |
| Result | Gameplay can use good slots even after a rejection. The checker returns failure for reported errors even if fallback succeeds. | Review failures publish no replacement catalog. A clean checker run prints accepted grids and exits successfully. |

SVG supports aligned rectangles, orthogonal polygons and straight M/L/H/V/Z contours, simple transforms, inherited fills, material IDs and rectangular user-space clips. The developer should export PNG for complex paths, CSS, filters or unsupported effects. The optional offline reader accepts a ZIP with a `canvas.fig` Kiwi snapshot. It reconstructs named rectangle frames in memory. Private format changes can require an importer update. [Reader and schema notice](art/NOTICE.txt)

### Promote approved exports to the compiled default

The developer should keep one approved drawing per slot in [design/masters](design/masters/). If a PNG replaces an SVG there, the developer removes the superseded file. The developer should preserve the reference fixtures under `art` for comparison. The generator uses the compiled strict checker, writes [EmbeddedSprites.hpp](src/graphics/EmbeddedSprites.hpp) atomically and keeps the release binary self-contained.

```bash
cmake --build build/cmake --target generate-art
cmake --build build/cmake --parallel 2
cmake --build build/cmake --target check-art
ctest --test-dir build/cmake --output-on-failure
```

The developer can review the changed grids and compare screenshots using the same seed. A runtime override leaves the executable and approved masters untouched.

### Rebuild the theme artwork

Edit the appropriate `menu.png` and `tiles.png` under [art/Themes](art/Themes/). Preserve the tile coordinates, transparent margins and hard edges. Each tile sheet supports up to 256 distinct RGBA values. Preserve the dimensions of the menu painting or update its width and height in [Themes.cpp](src/graphics/Themes.cpp). The native build quantizes the menu to 256 RGB colors. The browser embeds the original painting.

[embed_themes.py](scripts/embed_themes.py) stores repeated horizontal strips once in [ThemeData.hpp](src/graphics/ThemeData.hpp). Only the selected sheet is unpacked at runtime. The manifest controls the source file order. Keep it aligned with [Theme](src/graphics/Themes.hpp), the C++ palettes and browser selectors. When changing a color, check the runtime palette and CSS as well as the manifest.

From the repository root, with Pillow installed, a configured CMake build and the [web build prerequisites](web/README.md) available, run the following commands.

```bash
python3 scripts/embed_themes.py
python3 scripts/embed_themes.py --check
cmake --build build/cmake --parallel 2
bash web/build.sh
```

### Translate the interface and font into game data

The developer derives the control table from the approved 1000 × 760 frames and the Controls board. Each row records the widget ID, parent screen, logical bounds, text scale, alignment and focus order. Drawn and clickable bounds must match in every state. Test cases cover the pre-move prompt, both outcomes, invalid input, the longest radio footprint, counters and version label.

Test the composition in an 800×600 frame, a wide frame and a portrait frame. For a framebuffer of size $W,H$, UI scale is $s=\min(W/1000,H/760)$ and the content offset is $((W-1000s)/2,(H-760s)/2)$. The preview frames use centered, uniform scaling. At 1600×900, $s=900/760$ and the side margins are about 208 pixels each. The review also includes a 2× framebuffer preview of one button with the same logical hit target, plus a zoomed-out HUD over a 101×101 map. A HUD label that passes on a blank canvas may disappear over bright wall tops. [Setup](artifacts/screenshots/setup.png) · [Portrait](artifacts/screenshots/setup-portrait.png) · [High-zoom view](artifacts/screenshots/zoom.png)

A bitmap glyph occupies seven integers in the range 0–31, top first, with the leftmost pixel as bit 4. Capital A uses `[14,17,17,31,17,17,17]`. Check long strings such as BACKSTAGE M100 alongside the radio area, time, step total and both threat counts. The browser setup also has its own [lettering](web/lettering.py).

## 4. Where to make a change

| Change | Source | Check |
|---|---|---|
| Walls, floors, lights and gates | [Theme artwork](art/Themes/) and [generator](scripts/embed_themes.py) | Seams at corners, nearest-neighbor edges and distant overview |
| Decoration placement and route width | [Geometry.cpp](src/graphics/Geometry.cpp) | Preserve clearance around gates and lamps, and the amber risk route |
| Projected state marks and exit override | [Renderer.cpp](src/graphics/Renderer.cpp) | Four directions at fit zoom and a single visible gate |
| Texture sampling and glow | [Shaders.cpp](src/graphics/Shaders.cpp) | Desktop GLSL and WebGL 2 compilation |
| Roster and eye material | [Sprites.hpp](src/graphics/Sprites.hpp) and [masters](design/masters/) | Spawn order, distinct silhouettes and eye-only color changes |
| Native menu, HUD and focus | [UiState.hpp](src/ui/UiState.hpp), [UiState.cpp](src/ui/UiState.cpp) and [UiRenderer.cpp](src/ui/UiRenderer.cpp) | Match visible bounds and hit targets in every layout |
| Web setup and compact controls | [setup.js](web/setup.js), [style.css](web/style.css) and [board.js](web/board.js) | Keyboard, touch, resize, storage disabled and offline launch |

## 5. Future option for animated sprites

An animation handoff would include the canvas size, foot pivot, transparent margin, facing direction, frame durations and loop rules. Select frames from simulation events or timestamps. A short sequence of 20 × 20 grids could reuse the present actor path. Larger frames would need a sprite atlas reader and a sampling path separate from the terrain frames.

## 6. Future option for 3D actors

A model-based design would require model import, normals, materials, animation and transforms. Agree on scale and a foot-centered origin before authoring models. Keep the authoritative collision position in the simulation grid and check readability against every theme at fit zoom.

## 7. Validation workflow for visual changes

### Regressions to watch

- **Missing notice on High.** A monster already hunting by sound could spot the player without the first-sighting diamond appearing. The renderer now checks for a pending sighting independently of the search state. A plain hunt without a fresh sighting gets only its chevron.
- **Stale movement.** Pressing an alias such as W and Up together used to make key release ambiguous. Release Up while holding W and check that movement continues. Then pause or switch to auto-solve and check that no held input carries across the change.
- **Frame timing.** A slow frame could change the order of moves. Simulation events now resolve at scheduled times. During interactive play a long stall advances the game clock by at most 250 ms per frame. Pausing freezes the clock, so resuming should never replay the time spent on the pause panel.

### Review steps

1. Compare the same seed, difficulty, monster count and board on the same build. Use **33 × 33**, **63 × 63** and **101 × 101** for review, with both dimensions at least 30 in additional scenarios. Switch through all six themes and verify the settings survive.
2. Inspect the [small](artifacts/screenshots/setup-small.png), [wide](artifacts/screenshots/setup-wide.png) and [portrait](artifacts/screenshots/setup-portrait.png) layouts, then exercise the keyboard, pointer, pause and result controls. Check the compact browser layout separately.
3. At fit and high zoom, check the doorway, knight, route and a mixed search/hunt scene. Eye color alone can disappear at fit zoom. A first sighting on High should show a directional diamond even before Searching and clear it at the scan deadline. Confirm that the persistent state mark still reports the correct state afterward.
4. Run the [build and test workflow](04-Build-Test-and-Reproduce.md). [Geometry tests](tests/visual_tests.cpp) check edge masks, projection and random-state isolation. [EGL tests](tests/render_tests.cpp) sample the rendered tiles and route colors in all six themes and exercise the 501 × 501 overview. [Visibility tests](tests/visibility.cpp) compare search and hunt pixels around each monster. [Browser tests](web/test-browser.cjs) cover the packaged game.

The screenshot fixtures include deliberately arranged scenes. Use them to spot graphic regressions. Compare naturally generated mazes separately when evaluating gameplay.

## 8. Figma collaboration roadmap

### 8.1 Approved character sources

Twelve [masters](design/masters/), a [palette reference](design/palette.json) and [generator](scripts/import_art.py) make changes reviewable. CI runs `check-art` and checks for an obsolete header. The [archived V5.4.6 designer pack](design/MazeRunner-v5.4.6-Figma-starter.zip) includes the ten layout guides, editable defaults, captured views and two local Figma examples.

### 8.2 Shipped · layer names and paint

The [SVG parser](src/art/Svg.cpp) reads material IDs and inherited paint. A mismatch gives precedence to the named layer in preview and fails strict checks. The PNG route relies on pixel values. The optional .fig route reads frame geometry and solid paint.

### 8.3 Shipped · rendered review

[Artwork CI](.github/workflows/art.yml) builds both configurations. With the direct reader enabled, [the comparison](scripts/check_art.py) renders the built-ins, approved SVGs, reference .fig, PNG and SVG sets, alternate drawings and edited goblin.

### 8.4 State shapes

[Visibility tests](tests/visibility.cpp) use ten monsters on each square preset and compare search and hunt pixels at 1280 × 960 and 1920 × 1080. The separate notice test checks the amber diamond in four directions. Keeping the two checks separate catches a missing transient notice even when persistent markers remain visible.

### 8.5 Proposed handoff improvements

A future export could include named component bounds for the desktop layout, plus browser breakpoints and focus order. A generated comparison sheet could place each proposed character and theme beside the current version. Review the resulting screenshots before promoting artwork to compiled defaults. The current build reads local files and requires no Figma service credentials.
