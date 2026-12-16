# MazeRunner v5.4.6 graphics design

The [Figma brief](#figma-brief-for-a-complete-redraw) covers the screens, character drawings, export settings and final checklist.

The [rendering reference](#1-existing-graphics-implementation) covers integration and testing. Section 8 distinguishes current features from proposed work.

## Figma brief for a complete redraw

The designer creates the menus, controls, player, exit and ten monsters in Figma. A separate review board shows how walls, routes and markers look together. The developer implements the interface, movement and rendering.

[Download the Figma starter pack](design/MazeRunner-v5.4.6-Figma-starter.zip) · [See the current setup](artifacts/screenshots/setup.png) · [See a chase](artifacts/screenshots/hud.png) · [Meet the cast](artifacts/screenshots/monsters.png)

### First export in V5.4.6

**A single character change requires one transparent PNG and a link to its editable frame.** For a quick test, the designer drags `editable/goblin.svg` into Figma, changes the tunic to **#3066DE** and exports the outer frame as `goblin.png` at **1×**. The file should measure **20 × 20 pixels**. The developer can preview that goblin alongside the other eleven built-in drawings without rebuilding.

The game loads local artwork at startup. The Figma link lets the developer inspect the design. The exported files supply the artwork that appears in play.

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
4. On Screens, the designer creates a **1000 × 760** frame and places `layouts/01-setup.svg` at X 0, Y 0 with the same dimensions. The guide stays locked underneath the components. Its letters are shapes, so editable text comes from `Screen-copy.txt`. Hiding the guide reveals any missing details.
5. The ten layouts provide size and spacing references. The designer replaces **MAZE PREVIEW** with a playfield crop from `captures/hud.png` or an original maze drawing. The crop excludes the controls to prevent duplicates.

### A. Draw ten screen previews

The ten frames show different moments in one game. The designer duplicates frames between states and reuses the same components. The **HUD** displays time, steps and danger during play.

| Frame and export name | What the player must be able to see |
|---|---|
| `01-setup` | Title and version, three difficulty cards with two short descriptions each, Small / Standard / Large presets, Width, Height and Monsters fields with minus and plus buttons, ten monster slots, run summary, knight, instructions, **Enter the Maze** and **Quit**. The defaults are Medium, width 31, height 21 and five monsters. None of the square presets is selected. |
| `02-error` | A copy of Setup with **999** in Width, **WIDTH MUST BE BETWEEN 5 AND 501.** beside the field, **CHECK SETTINGS** in the summary and a disabled start button. |
| `03-loading` | The knight centered above the two loading lines in `Screen-copy.txt`. No buttons or percentage appear during this brief wait. |
| `04-ready` | Maze, knight, exit, **MOVE OR PRESS G TO START**, **AUTO-SOLVE: OFF**, **PAUSE** and bottom keyboard hints. The clock is still stopped. |
| `05-playing` | Elapsed time, difficulty, steps, **NORMAL**, the M number, RADIO count and search area. Auto-solve is on, the normal route is visible and the alert area is empty. |
| `06-search` | **5 SEARCH** in amber, a horizontal bar above each investigator and a separate amber diamond beside the creature looking down a passage. |
| `07-hunt` | The [busy HUD](artifacts/screenshots/hud.png) shows **BACKSTAGE M57**, **RADIO 2**, **21X25**, **MEDIUM**, **12.4 S**, **114 STEPS**, **3 HUNT** and an amber route. A red chevron appears above each hunter. The controls board also shows **2 SEARCH** beside **3 HUNT**. |
| `08-paused` | An opaque panel over the maze with **PAUSED**, **TAKE A BREATHER.**, **RESUME**, **NEW GAME** and **QUIT**. Resume has keyboard focus. The status remains visible and the two live play buttons disappear. |
| `09-escaped` | The victory heading from `Screen-copy.txt`, elapsed seconds, steps, **PLAY AGAIN**, **CHANGE SETUP** and **QUIT**. Play Again has the strongest emphasis and keyboard focus. |
| `10-caught` | The result layout with **CAUGHT!**, a different time and step count, and a heading that remains distinct in grayscale. |

![Current Setup screen with difficulty cards, numeric fields, monster slots and summary](artifacts/screenshots/setup.png)

### B. Build reusable controls and show how they change

On **Components**, the designer creates each control once and reuses linked instances. The **controls** board on **Review** shows one example of each shared style per state, arranged in labeled rows.

| Row | What to draw side by side |
|---|---|
| Main and secondary buttons | **ENTER THE MAZE** and **QUIT** at rest, on hover, with keyboard focus and when pressed. The start button also has a disabled variant. All variants retain the same bounds. |
| Difficulty cards and presets | Selected, unselected, hover and focus states. In one example **Medium is selected while High has keyboard focus**. An underline indicates selection and an outline indicates focus. |
| Number fields and steppers | Normal, selected for replacement, typing, empty and invalid states, with separate minus and plus buttons. Test values include 5, 31, 501 and 999. Width 20 appears as 21 in the summary. |
| Monster slots and messages | Examples with 0, 5 and 10 occupied slots. One shared area fits **HEIGHT MUST BE BETWEEN 5 AND 501.**, **MONSTERS MUST BE BETWEEN 0 AND 10.** and **COULD NOT CREATE MAZE. TRY A SMALLER SIZE.** individually. |
| In-game controls and status | Auto-solve on and off, Pause, start prompt, NORMAL / RELIEF / BACKSTAGE and quiet, searching, hunting and mixed states. **M100**, **RADIO 123** and **10 SEARCH** test label width. Text accompanies each color. |
| Color and type | Named swatches for surface, panel, text, muted text, focus, selection, success, warning and error. Heading, button, field, helper and HUD examples include font family, weight, size, line spacing, letter spacing and color. A long label appears at actual size. |

**Start button.** The Setup button measures **500 × 56** at **X 50, Y 658**. The designer centers **ENTER THE MAZE** inside the component and creates variants for the other states. The full rectangle is clickable. A contrasting outline on the review board shows the click area, with a note that Enter starts loading when all three numbers are valid. The final screen omits the annotation. A moved button needs an updated click area.

The table gives the current positions in Figma pixels. X starts at the left edge of the outer frame and Y starts at the top.

| Element | X, Y | Width × height |
|---|---|---|
| Low, Medium, High | 50, 158 · 272, 158 · 494, 158 | 206 × 116 each |
| Run summary | 730, 158 | 220 × 556 |
| Enter the Maze / Quit | 50, 658 · 568, 658 | 500 × 56 · 132 × 56 |
| Top status strip | 18, 16 | 964 × 62 |
| Auto-solve / Pause | 560, 22 · 836, 22 | 260 × 48 · 130 × 48 |
| Maze area at the design size | 0, 94 | 1000 × 608 |
| Bottom hints | 18, 711 | 964 × 35 |
| Pause / result panels | 284, 224 | 440 × 332 · 440 × 396 |

During play, text and controls stay outside the maze. Pause and result panels intentionally cover part of it. The current font uses a small block alphabet. A proposed replacement includes the family name and a source link. Individual glyph drawings are necessary only for a custom pixel alphabet.

### C. Draw the knight, exit and ten creatures

The characters in this version are small flat drawings that face the player. Each **master** is the one drawing the game uses. The designer paints the shading, shine, cloth, fur or stone markings directly into that drawing. One facing per character is enough. The game handles turning and hovering, and draws the blue player ring.

![The knight, exit and ten monsters together in the game](artifacts/screenshots/monsters.png)

| Exact filename | What should still read at a tiny size |
|---|---|
| `knight.png` | A clear helmet and plume, with a distinct shield side. The game adds the blue ring. |
| `exit.png` | A green doorway with an open center. The opening stays visible beside a gray wall. |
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

The **cast** board places the knight and exit above ten monster rows. Columns show roaming, searching and hunting. The designer shows each drawing at **actual size** and **8×** on light and near-black backgrounds. A flipped copy reveals any sideways jump. Setup uses the same drawings in its monster slots.

### SVG and local Figma handoffs

**SVG is optional.** The names in `editable` are case-sensitive. The letters after `material-` identify colors. A brown-to-blue edit requires both a new fill and the matching group name. The designer keeps **Eyes** together and includes layer IDs during export. Conflicting names and fills can produce the old color. Flattened, masked or styled shapes are better supplied as PNGs. The test folder contains one format per character.

**A local .fig copy is optional and has tighter limits.** The starter contains [a ten-monster example](art/MazeRunner-Monsters.fig) and [a version with a blue goblin](art/Examples/Blue-Goblin.fig). Both work in the game's optional reader. Opening and resaving these generated samples in Figma Desktop has yet to be verified. The SVGs in **editable** are the starting point if the local copy will not open.

1. The designer duplicates the artwork into a small handoff file. Each monster requires an ordinary frame named after its file without `.png`, such as `stone-golem`. A page, component, group or section alone cannot replace the frame.
2. Each of the ten frame names appears once in the entire document. Review copies have different names, such as `review-goblin`. The developer receives the knight and exit as separate exports.
3. Each transparent 20 × 20 frame contains groups and opaque, square-corner rectangles. The designer leaves gaps in the face for the eyes so no two rectangles overlap. Positions and dimensions use whole pixels, with sRGB at 100% opacity. The reader excludes rotations, flips, masks, strokes, effects, components, text and image fills.
4. Where available, **File → Save local copy** produces the `.fig` file. The designer sends a file under 32 MiB beside the PNG folder. A URL, renamed ZIP or screenshot cannot substitute for the file. When local export is unavailable, the PNGs and editable link are sufficient.

### D. Show the maze, textures and markers

![The game showing the different monster state cues](artifacts/screenshots/states.png)

The **world** board shows the status symbols on separate layers. **Roaming** has no mark, **searching** has an amber bar and **hunting** has a red upward chevron. The bottom strip pairs the shapes with SEARCH and HUNT. The directional diamond sits beside the monster. The game draws these marks and eye changes, so the master PNG excludes the overlays. The [HUD capture](artifacts/screenshots/hud.png) illustrates spacing.

The designer draws a short L-shaped wall beside a black passage in plan view and at the tilt in the [game screenshot](artifacts/screenshots/game.png). Swatches identify the top, bright rim and darker sides. The north edge is labeled. A smaller copy with simplified shading shows whether cracks could be mistaken for walkable passages.

A second scene contains the knight, one monster and the exit. The blue player ring, normal route, amber risk route and scan diamond occupy independent layers. Four examples place the diamond above, below, left and right of the same creature.

**If the assignment says “textures” or “models.”** In this version, character surface detail lives inside each 20 × 20 picture and walls use colored faces. The character files and world board cover that work. A proposed painted wall includes a **32 × 32** top tile, a side tile and a **3 × 3** repeat preview so seams are visible. A proposed 3D character includes front, side and back views at the same height on a common foot line, plus a three-quarter color view and material swatches. The designer should label these **Concept only**. A modeler can use the drawings to build the 3D object later. Neither extra is part of the 26-file handoff.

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

### Actual 3D walls and a fixed orthographic camera

Wall cells generate real three-dimensional triangles with height **0.38 grid units**. Exposed vertical faces and top caps use different gray brightness factors. Detailed maps add 0.035-cell inset bevels with a 0.045-cell shoulder drop. Faces between adjacent solid wall cells are omitted. Base stone color varies deterministically by cell-index hashing, so this cosmetic variation cannot alter maze generation or AI randomness. `build_wall_mesh` first counts the exposed faces so its vertex reservation matches the mesh exactly. V5.4.1 reserved by cell count, which over-allocated by about a third at 501×501.

The view is a fixed **25-degree orthographic tilt**. It exposes height while preserving familiar row/column directional controls. This is not a freely rotating perspective camera. The projection fits the complete map at 1×, preserves scale under aspect changes, and follows/clamps around the knight while zoomed. Zoom ranges from 1× to 64×. The world clears to black; there is no separate textured floor covering every corridor.

For grids above 15,000 total cells, the renderer omits small cap bevels while retaining top faces and exposed vertical walls. All three square presets are below that threshold; the maximum 501×501 case is not. This is a mesh-detail policy based on total area, not camera distance. There are no normal maps, shadow maps, physical lights, or physically based materials. The apparent illumination is authored RGB brightness on each face.

### Pixel actors are billboards, not 3D character models

The knight, exit, and ten monsters use **20×20** material grids. [MonsterArt](src/graphics/MonsterArt.hpp) exposes [compiled defaults](src/graphics/EmbeddedSprites.hpp) or validated replacements. [Sprites.hpp](src/graphics/Sprites.hpp) keeps spawn order and hover flags stable. Every opaque pixel becomes one quad, or six triangle vertices. Dots emit no geometry. A camera-facing plane keeps the pixel image legible in the tilted world. This construction supports depth occlusion against walls without loading a texture or using alpha blending.

One pixel is 0.044 cells wide, giving a sprite a nominal 0.88-cell width. Sprites are horizontally mirrored after left/right movement. The knight has a brief step bob and a blue octagonal ground ring. Wraith, Bat, and Evil eye receive a small sinusoidal hover. **Eye pixels show monster state: gold while roaming, red while hunting, orange while searching.** These animations are visual offsets based on simulation time; they do not interpolate actor collision positions or introduce animated sprite frames.

After the world pass the renderer projects a searching or hunting actor to screen space and draws an amber bar or red chevron with a dark edge. Its width is 5, 7 or 11 physical pixels according to projected cell size. Patrolling has no overhead mark. A searching investigator briefly draws an amber diamond 0.45 cells toward the inspected corridor arm. East and west scans also turn the sprite. The diamond disappears at the scan deadline. Its direction shows where the investigator looked. The amber route overlay separately indicates a potentially obstructed player route.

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

![Arranged rendering fixture displaying all ten monsters, knight, and exit](artifacts/screenshots/monsters.png)

The arranged gallery places every appearance where it can be inspected; it is not a naturally generated gameplay encounter. The render test also removes each monster in turn and checks that its absence changes visible pixels, helping detect hidden or missing variants.

### Palette and batching

The exact shared palette is below. Values are normalized RGB, not hexadecimal byte values. `E` is state-dependent; `.` is transparent. The same symbols are used in world art and setup illustrations.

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
| `E` | Roaming: 1.000, 0.830, 0.230; hunting: 1.000, 0.120, 0.080; searching: 1.000, 0.520, 0.100 | Monster eyes |

`Vertex` holds six floats: three position components and three color components. A static VAO/VBO contains maze walls. A second batch is regenerated for the route, exit, monsters, and knight. The UI has its own streaming batch. A normal gameplay frame therefore uses two world triangle draws plus one UI draw; setup needs only its UI batch. Buffer capacity can grow when a long full-map overlay requires more vertices than the initial reservation.

The shared GLSL 3.30 shader multiplies a vertex by `viewProjection` and forwards RGB. The fragment shader writes opaque alpha. Depth testing is enabled for the world and disabled for UI. Blending, multisampling, and dithering are disabled for crisp opaque rendering. The route's “glow” consists of a broad dark strip and narrow bright strip at slightly different heights, not bloom or a lighting effect.

## 2. UI structure and redesign boundaries

The UI is custom immediate geometry over a **1000×760 logical canvas**. `UiTransform` uniformly fits and centers that canvas in the framebuffer. Cursor conversion first accounts for window-to-framebuffer DPI scaling, then reverses the same letterbox transform. This is why widget rectangles must remain shared between drawing and hit testing.

`UiState::widgets` defines control IDs, rectangles, labels, selected flags, and enabled flags. Pointer presses store the hit control; release activates only the same enabled control. Tab/Shift+Tab traverse enabled widgets. Numeric fields hold strings while being edited, validate independently, and support replacement, deletion, and bounded stepping. Invalid input disables Start. Pressing Enter in a numeric field first focuses Start; confirming again starts the game. Control+A marks a numeric value for replacement; the current code does not map macOS Command+A.

**Esc never quits.** It pauses and resumes play, and on the result screen it returns to setup. On the setup screen it leaves a numeric field (focusing Start) and otherwise does nothing; during loading it is ignored. Quitting is explicit, through Q or the QUIT button. V5.4.1 quit immediately on Esc from setup, even while a field was being edited.

The HUD shows difficulty, elapsed time and steps, plus the Director phase, menace (`M0`–`M100`), cumulative radio count and radio footprint in rows × columns. During withdrawal, `BACKSTAGE` takes the place of the normal or relief label. A widened footprint can remain visible during backstage. Nonzero SEARCH and HUNT counts can appear together. The bottom strip pairs the words with their two shapes. Before the first input it shows “MOVE OR PRESS G TO START”. The developer should keep the phase and radio labels legible at the smallest supported viewport.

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

Generation runs on a worker that owns its captured configuration and creates only the CPU-side Maze. The loading screen is presented before that work starts. Once the future is ready, the main thread constructs the OpenGL renderer and installs both objects. Every GL object must be created and destroyed while its context remains current. A future designer change that loads GPU assets on the generation worker would violate the present threading model unless a deliberate shared-context strategy were added.

The embedded bitmap font stores seven five-bit rows per glyph. Most labels uppercase their input. The version passes a case-preserving option and supplies lowercase `a`, `b` and `c` glyphs, for historical suffixes. The current version string is `V5.4.6`. An unsupported character renders as a question mark. Advance is six pixels times scale and text positions are manually chosen. Test new labels at narrow and high-DPI sizes and keep them clear of the HUD controls.

## 3. Technical reference for the full art pipeline

The developer converts the approved Figma frames and PNGs into the values used by the game. These tables, masks and source edits are engineering tasks. The artist supplies the editable file and the exports listed in the brief.

| Asset | Full integration materials (developer prepares numeric formats) | Developer integration point |
|---|---|---|
| Knight, exit and ten monsters | Transparent PNGs or supported SVGs. Optional offline .fig for all ten monsters. | Check the set with `--check-art`, preview locally with `--art` and regenerate the embedded defaults after approval. |
| Stone cap, bevels and sides | Annotated tile drawing, neutral-color swatches and numeric material recipe in JSON or CSV | Apply the numbers in `build_wall_mesh` and `WALL_HEIGHT`. The mesh bakes colors into vertices. |
| Setup, HUD and dialogs | Editable logical-size frames, button/field state variants and a table of bounds, colors, text scale and alignment | Translate bounds to `UiState::widgets`, text/panels to `UiRenderer`, then replay input and render tests. |
| Bitmap font | 5×7 masters and seven row masks per character in a text or JSON table | Update `ui_glyph`; preserve the metrics used by the text measurement and drawing functions. |
| Proposed painted textures, animation sheets or models | Dimensions, pivots, sampling and target states | The importer creates material cells. Texture atlases, font files and 3D models still require new rendering features. |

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

The following examples assume a completed [Ubuntu desktop build](04-Build-Test-and-Reproduce.md#2-cmake-build-on-all-three-platforms). The developer runs them from the folder containing `CMakeLists.txt`. CMake places the executable under `build/cmake/bin` and direct GCC places it under `build`.

```bash
game=./build/cmake/bin/mazerunnerV5.4.6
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

### Specify stone and floor materials

The world board includes one annotated orthographic cap, four exposed sides and a three-tile corner viewed with the game camera. A second frame shows the simplified large-map version at fit zoom. The base gray follows a repeatable formula. In the shipping recipe the unsigned hash of the cell index contributes a four-bit value $h$ and base gray is $0.36+0.004h$. The top cap uses 1.18 times that gray. Small-map bevels use directional multipliers. Hidden shared sides emit no quads. A recommendation to change the north bevel should therefore identify the correct face and numeric value; a single baked lighting bitmap cannot describe that edit.

```json
{
  "height_cells": 0.38, "bevel_inset_cells": 0.035, "shoulder_drop_cells": 0.045,
  "detailed_max_board_cells": 15000,
  "gray_base": 0.36, "grain_step": 0.004, "cap_multiplier": 1.18,
  "bevel": {"north": 1.42, "east": 0.85, "south": 0.78, "west": 1.25},
  "side": {"north": 0.85, "east": 0.52, "south": 0.57, "west": 0.76}
}
```

This example records the current material. The developer can record proposed changes in `stone-style.json` using the annotated faces on the World board. The developer applies them in C++. For a future texture-loader proposal, a useful proof asset is a seamless 32×32 opaque sRGB PNG for the top, with separate side family, a 3×3 repeat preview and orientation labels. Those dimensions are a proposed design contract. Paint the tile edges to match, specify nearest-neighbor sampling, and decide with the renderer developer whether face tint multiplies the painted color. UVs, texture storage and sampler state are prerequisites for displaying it.

### Translate the interface and font into game data

The developer derives the control table from the approved 1000 × 760 frames and the Controls board. Each row records the widget ID, parent screen, logical bounds, text scale, alignment and focus order. Drawn and clickable bounds must match in every state. Test cases cover the pre-move prompt, both outcomes, invalid input, the longest radio footprint, counters and version label.

The developer should test the composition in an 800×600 minimum-size frame, a wide frame and a portrait frame. For a framebuffer of size $W,H$, UI scale is $s=\min(W/1000,H/760)$ and the content offset is $((W-1000s)/2,(H-760s)/2)$. The preview frames use centered, uniform scaling. At 1600×900, $s=900/760$ and the side margins are about 208 pixels each. The review also includes a 2× framebuffer preview of one button with the same logical hit target, plus a zoomed-out HUD over a 101×101 map. A HUD label that passes on a blank canvas may disappear over bright wall tops. [Setup](artifacts/screenshots/setup.png) · [Portrait](artifacts/screenshots/setup-portrait.png) · [High-zoom view](artifacts/screenshots/zoom.png)

If a font change is approved, the developer converts each glyph to five columns by seven rows. The sixth column stays empty for spacing. Each glyph occupies seven integers 0–31, top first, with the leftmost pixel as bit 4. For example the current capital A is `[14,17,17,31,17,17,17]`; its crossbar 31 fills all five columns. The required glyphs include A–Z, digits, the punctuation handled by `ui_glyph`, space, the question-mark fallback and the supported lowercase suffix letters. The proof shows `BACKSTAGE M100`, `V5.4.6` and `21X25`, at actual text scale. A TTF can accompany a concept board, but replacing the runtime font needs these masks or a separate font rasterization feature.

Before sign-off, the developer runs the build and offscreen render/app suites. The developer can compare the monster roster, zoom, setup-wide, setup-small and HUD captures. The developer can look for a mismatched eye role, trimmed pivot, white seam, invisible scan direction, clipped glyph, or control whose click area disagrees with its visible frame. For a purely visual edit, repeat a fixed headless run and compare its simulation outcome and counters. [Build, reproduction and screenshot catalogue](04-Build-Test-and-Reproduce.md)

## 4. Redesign path A: keep the embedded art pipeline

The registry order, palette and dimensions stay fixed. The developer can change the approved masters, regenerate the header and run the checks in section 3. The generated rows still pass `valid_sprite` at compile time. Never edit generated rows by hand.

At small sizes, wings, horns, eye shape, body mass, leg count and cap outlines distinguish the monsters. Transparent gaps between limbs help preserve the silhouette. The `E` material is reserved for eyes that change between roaming, searching and hunting. A change to `W` affects every drawing that uses it, including UI illustrations. A new color requires updates to `sprite_color` and the whitelist, plus a review of the palette tests.

The developer should edit theme colors in `UiRenderer` and stone brightness in `build_wall_mesh`. The developer should maintain contrast between black corridors, gray raised walls, the player's blue ring, exit art, and route overlay. At 101×101 fitted into one window, individual sprite pixels become very small; judge navigation readability at whole-map scale as well as at zoom. The existing ring is a useful player locator. A future exit beacon or an icon outline could improve readability, but neither is currently implemented.

For UI rearrangement, the developer changes rectangles in `UiState::widgets` and matching descriptive panel/text positions in `UiRenderer::setup`, `hud`, and `draw`. Background labels and panels are not generated automatically from the widget list, so moving only a button rectangle can create overlaps even though clicks remain correctly aligned to that button. Focus outlines, disabled states and pressed states must remain distinct. The developer should test the minimum 800×600 window, wide and tall windows, and a high-DPI transform. A portrait offscreen screenshot is a robustness check, not a promise the native minimum-size limits permit that exact window.

| Desired edit | Primary source location | Related constraints |
|---|---|---|
| Knight or exit drawing | [Knight](design/masters/knight.svg), [exit](design/masters/exit.svg) | Both are required for embedded generation |
| Ten monster drawings | [Approved masters](design/masters/) and [generator](scripts/import_art.py) | Keep registry references and stable IDs |
| Registry names/hover flags | [Appearance registry](src/graphics/Sprites.hpp#L13) | Hover is cosmetic; registry size must cover max count |
| Sprite validation | [Sprite validation](src/graphics/Sprites.hpp#L34) | Add new palette symbols here as well as color mapping |
| Wall style | [Wall mesh](src/graphics/Geometry.cpp#L24) | Static upload, exposed faces, large-map policy |
| Sprite and eye colors | [Palette](src/graphics/Geometry.cpp#L68) | Global effect across all art using a symbol |
| World sprite size/anchor | [Sprite placement](src/graphics/Geometry.cpp#L93) | Camera-facing construction and wall occlusion |
| Camera fit/tilt/zoom | [Projection](src/graphics/Geometry.cpp#L125) | Projection and sprite orientation must agree |
| Route colors/thickness | [Route overlay](src/graphics/Geometry.cpp#L156) | Preserve monster-free/amber semantics |
| Widget rectangles and labels | [Widgets](src/ui/UiState.cpp#L26) | Shared hit testing and keyboard order |
| Font shapes | [Bitmap glyphs](src/ui/Font.cpp#L4) | Seven rows, five bits; text metrics elsewhere |
| Menu palette and layout | [UI geometry](src/ui/UiRenderer.cpp#L14) | Labels, panels, and widgets need coordinated spacing |
| HUD text and counters | [HUD](src/ui/UiRenderer.cpp#L102) | Keep start prompt and counters clear of the HUD buttons |
| Junction scan diamond | [World drawing](src/graphics/Renderer.cpp#L112) | Keep its direction legible and let the scan deadline control visibility. |
| Difficulty balance | [Difficulty profiles](src/core/Difficulty.hpp#L26) | Re-run the calibration script after any change |

## 5. Redesign path B: external texture sprites and richer animation

V5.4.6 reads individual drawings into material grids. An atlas of textured animation frames would require a separate loader and sampling support. A concrete initial asset contract could preserve 20×20 logical frames, transparent RGBA backgrounds, a documented foot pivot, and named clips for idle, walk, hunting, and searching. A separate manifest would map the ten stable appearance IDs to sheet regions and frame timings. Larger source art is also possible, but the logical world footprint must be chosen explicitly rather than inferred from image dimensions.

Engineering work would include image decoding, texture lifetime ownership, UV coordinates in the vertex format, a texture sampler in the shader, atlas rectangles, and an asset-location policy. Nearest-neighbor sampling would preserve crisp pixel edges. Atlas gutters and careful UV boundaries would avoid neighboring-frame bleed. Transparent texels could be discarded for hard-edged pixel art while retaining depth writes; translucent effects would require an intentional blend/depth-order policy. Color-space handling should be consistent across images and vertex colors rather than relying on incidental driver defaults.

Animation should live in render state and be keyed to simulation events or timestamps. The developer should keep collision and AI on the existing grid unless the gameplay redesign explicitly changes them. Render interpolation can make movement smoother, but it should not determine whether capture occurs. Aesthetic random variations should use deterministic hashes or a separate visual PRNG, preserving the simulation RNG stream and its seeded tests. Asset failures should produce useful diagnostics and a visible fallback, and asset paths should work when launching from a different current directory.

A designer handoff should specify canvas/frame size, foot pivot, intended world size, transparent margin, palette/color-space policy, direction conventions, animation durations, and the three monster-state cues (roaming, hunting, searching). Deliver an overview sheet plus isolated frames and preview both at actual small in-game scale. Those deliverables are recommendations for a future art pass; the current package supplies the existing embedded-art screenshots and source, not a new texture pipeline.

## 6. Redesign path C: true 3D characters or a broader renderer change

Replacing billboard actors with real models is a larger change. It requires mesh/asset import, normals, material definitions, model transforms, animation data, and lighting if the models should appear shaded. A rigged knight also needs bone transforms or another explicit animation scheme. Merely extruding current pixel quads does not create articulated character animation.

The developer should preserve the tile-centered simulation as the authoritative gameplay representation while adding a render transform for each entity. Define a shared world scale, actor origin, feet-on-floor convention, and maximum silhouette footprint. Retain a readable player marker and distinct monster silhouettes under the fixed camera. If the camera becomes rotatable or perspective, update billboard handling, projection bounds, zoom behavior, and the relationship between input directions and screen directions together.

The current portable renderer targets OpenGL 3.3 core and uses GLSL 3.30. Any new shader or asset technique must fit the chosen supported platform baseline or introduce an explicitly documented alternative renderer. macOS's existing OpenGL route should be treated as a compatibility target when evaluating new effects. A backend migration would be a separate engineering project; there is no existing abstraction here that automatically converts GL draw calls to another graphics API.

## 7. Validation workflow for visual changes

A controlled comparison starts with a reproducible seed and unchanged dimensions, count, difficulty, compiler, and standard library. The developer can compare headless simulation outputs before and after edits, excluding measured host compute time. An art-only edit should not change the simulation state or consume additional simulation randomness. The portable regression suite checks sprite validity, geometry/camera invariants, all profiles, pack coordination, clue privacy, learned search choices, the release-label glyphs, and UI state. The EGL suite compares the horizontal positions of the scan diamond for left and right gazes and checks that the pixels disappear at expiry. On Linux with EGL, CTest runs the real-GL render and injected-application suites. The tester inspects the resulting PNGs. A gameplay or balance change should also re-run `scripts/run_calibration.py`.

The gallery lets the developer check that all ten appearances are distinct and visible, then inspect a naturally generated crowded map. The developer can review whole-map and zoomed views, amber and cycling routes, player overlap/occlusion, the green exit, the start prompt and hunting/searching counters, invalid setup fields, keyboard focus, pause, and results. The developer should rerun native-window checks on each intended release platform: offscreen rendering cannot establish native DPI behavior, compositor behavior, actual keyboard mappings, or macOS/Windows driver compatibility.

For new assets or shader effects, the developer extends tests around the changed contract rather than weakening old assertions until everything passes. A deliberate palette redesign may require updating pixel-color expectations, but depth ordering, missing actors, map aspect, input hit areas, source gameplay behavior, and GPU cleanup should remain verifiable. The developer should store the chosen screenshots with seed/configuration and capture method so they remain useful references rather than undocumented pictures.

## 8. Figma collaboration roadmap

### 8.1 Shipped in V5.4.6 · approved sources and generation

Twelve [masters](design/masters/), a [palette reference](design/palette.json) and [generator](scripts/import_art.py) make changes reviewable. CI runs `check-art` and checks for an obsolete header. The [designer pack](design/MazeRunner-v5.4.6-Figma-starter.zip) includes the ten layout guides, editable defaults, captured views and two local Figma examples.

### 8.2 Shipped · layer names and paint

The [SVG parser](src/art/Svg.cpp) reads material IDs and inherited paint. A mismatch gives precedence to the named layer in preview and fails strict checks. The PNG route relies on pixel values. The optional .fig route reads frame geometry and solid paint.

### 8.3 Shipped · rendered review

[Artwork CI](.github/workflows/art.yml) builds both configurations. With the direct reader enabled, [the comparison](scripts/check_art.py) renders the built-ins, approved SVGs, reference .fig, PNG and SVG sets, alternate drawings and edited goblin. A useful future addition would be a downloadable before-and-after contact sheet for each design review.

### 8.4 Shipped · state shapes

The [visibility test](tests/visibility.cpp) compares Searching with Hunting in a region around each projected monster. Across 100 seeds per size and resolution, [all 6,000 placements](validation/vision.log) produced changed pixels at 1280 × 960 and 1920 × 1080 on the three standard presets. This measures pixel differences. A designer should still check whether a player can identify the meaning of each mark at a glance.

### 8.5 Put the interface layout in one table

Before Figma can drive the menus, the developer would need to move the setup and HUD coordinates into a single layout table read by both `UiState::widgets` and `UiRenderer`. A 1000×760 Figma frame with layers named `widget/Start`, `label/Difficulty` and so on can then generate that table, and the existing pointer, keyboard and render tests protect the result. The minimum-size, wide and portrait frames from section 3 remain useful variants.

### 8.6 Optional: pull approved frames automatically

A manually triggered GitHub Action, with a Figma access token stored as a repository secret, could:

- read the **Handoff** page through the Figma REST API, taking each grid from node geometry rather than from a rasterized export;
- run the importer;
- record the Figma version ID in the generated region;
- open a pull request with the rendered screenshots attached.

Designers would not need git, and developers review an ordinary pull request.

### 8.7 Animation and models

- **Animation without a texture loader.** Allow several 20×20 frames per appearance and choose one at render time from simulation time. This stays deterministic and adds no dependency. In Figma, use component variants such as `goblin/walk/0` to `goblin/walk/3`.
- **Art larger than 20×20** needs path B (section 5). The same importer can validate an atlas and its manifest.
- **3D models.** Figma is not a 3D tool. For path C (section 6), model in Blender and export glTF with an agreed scale, a feet-centred origin and a fixed up axis. Keep Figma for concept sheets, turnarounds and the interface.

### 8.8 Optional: AI-assisted handoff

A future assistant could read approved frame names and compare exported geometry with the specification. The developer should keep the strict checker and human review before promoting any generated drawings. The current local workflow needs no Figma API token or remote access.
