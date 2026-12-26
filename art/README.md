# Drawing MazeRunner characters in Figma

For menus, walls, paths and gates, see [the six maze themes](Themes/README.md). The V5.4.6 Figma starter remains an archive for character work.

The designer can replace one character at a time. A first handoff consists of a transparent PNG and a link to its editable Figma frame. No programming is required.

![The default monster roster](Roster.png)

## Starting files

The [full designer brief](../03-Graphics-Design.md#figma-brief-for-a-complete-redraw) covers screens and characters. The [starter pack](../design/MazeRunner-v5.4.6-Figma-starter.zip) opens through **OPEN-FIRST.html** after extraction. The designer keeps masters under **Characters**, places the three-state board under **Review** and edits a duplicate of the selected character.

In a checkout, each SVG in **design/masters** provides a 20 × 20 drawing that the designer can drag into Figma. **art/PNG** contains the matching color references. The game can read the generated **MazeRunner-Monsters.fig** sample with the optional reader enabled. A Figma Desktop save and reopen cycle remains unverified.

## Goblin replacement

1. The designer duplicates the goblin master on a working page and names the frame **goblin**. Each name appears only once in a submitted .fig file.
2. The outer frame measures **20 × 20** with no fill. A dark review background stays outside the frame.
3. At 1600% zoom or higher, the designer aligns opaque rectangles to the pixel grid. X, Y, W and H are whole numbers. One square measures 1 × 1. The drawing excludes strokes, rounding, shadows, gradients, blur and partial opacity.
4. The lowest painted squares belong on row 18, leaving one blank row below the feet. A mirrored copy helps the designer check centering.
5. The **Eyes** group uses **#FFD43B**. The game recolors these squares as the monster changes state. Permanent yellow trim uses **#FFD46E**.
6. The designer checks the silhouette at actual size on black and medium gray. The ears should distinguish the goblin even when all ten characters appear in one color.
7. The designer exports the **outer frame** as **goblin.png** in sRGB at **1×**. The result should be a transparent 20 × 20 PNG.
8. The developer receives the PNG, the editable frame link and a brief change note. Screenshots and alternatives stay in separate folders. The game supplies the eye changes and status marks.

## Frame names and placement

Rows run from 0 at the top to 19 at the bottom. The last painted row is the lowest row containing a visible square. Floating characters also need consistent placement.

| Frame name | Last painted row | Empty rows below | Recognition cue |
|---|---:|---:|---|
| goblin | 18 | 1 | Long ears |
| demon | 18 | 1 | Paired horns |
| wraith | 19 | 0 | Pointed hood and trailing wisps |
| skeleton | 18 | 1 | Skull and ribs |
| slime | 18 | 1 | Rounded translucent-looking dome drawn with opaque colors |
| bat | 15 | 4 | Raised wings |
| spider | 16 | 3 | Splayed legs |
| stone-golem | 18 | 1 | Heavy shoulders and core |
| evil-eye | 18 | 1 | Single central pupil |
| mushroom | 18 | 1 | Wide spotted cap |
| knight | 19 | 0 | Helmet and shield, no state eyes |
| exit | 18 | 1 | Green portal, no state eyes |

## Color swatches

The designer can create local paint styles from these sRGB values or sample the matching master. The two yellow entries serve different purposes.

| Material | Hex | Material | Hex |
|---|---|---|---|
| K · Ink | #0B0D11 | S · Steel | #4A596E |
| L · Shine | #DBEBF7 | W · Bone | #F0DEAB |
| Y · Yellow trim | #FFD46E | A · Ochre | #D19430 |
| B · Blue | #3066DE | T · Brown | #733B1F |
| R · Red | #F53036 | r · Dark red | #8C0F1F |
| G · Green | #66C745 | g · Dark green | #2B6321 |
| P · Purple | #B54AC4 | p · Dark purple | #5C1C6E |
| C · Cyan | #52BAD6 | D · Dark cyan | #245782 |
| E · Eyes | #FFD43B | Empty | Transparent |

## Optional SVG handoff

SVG preserves editable shapes with material names. The designer keeps the master’s group names and includes layer IDs at export. A brown tunic belongs to **material-T**. A blue replacement needs the fill **#3066DE** and the group name **material-B**. Capitalization matters. All changing eye pixels belong in **Eyes**.

When a name and fill disagree, preview follows the name and reports a warning. Strict validation rejects the mismatch. A 1× PNG uses the visible fill alone. Each test folder contains one format per character.

Only simple rectangular frame clips are supported. PNG is the fallback for masks, rounded shapes, complex clips, diagonal outlines, effects or CSS styling.

## How it appears in play

![State and color reference](Cast.png)

The game draws the amber bar, red chevron and temporary scan diamond separately. The master excludes these marks. The historical roster under **art/Alternate** has different bottom rows. The placement table applies to new work.

A local .fig handoff contains ten uniquely named, transparent monster frames in one sRGB document. Each frame uses plain groups and separate, fully opaque, square-corner rectangles on whole pixels. Review copies need different names. The optional reader accepts the full set. PNG supports both individual edits and a complete cast.
