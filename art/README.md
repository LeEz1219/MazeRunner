# Drawing MazeRunner characters in Figma

You can replace one character at a time. For your first handoff, send a transparent PNG of one character and a link to its editable Figma frame. No coding is needed.

![The default monster roster](Roster.png)

## Find your starting point

Start with the [full designer brief](../03-Graphics-Design.md#figma-brief-for-a-complete-redraw) or [download the starter pack](../design/MazeRunner-v5.4.6-Figma-starter.zip) and open **OPEN-FIRST.html**. Keep the editable originals under **Characters** and the three-state board under **Review**. Edit a duplicate of a character frame. Leave the review board alone.

From a checkout, drag a file from **design/masters** into a blank Figma Design page. Each SVG is one complete 20 × 20 frame. The original PNGs in **art/PNG** show the expected colors. You can also try **MazeRunner-Monsters.fig** if your editor accepts it. That offline copy was generated from the original geometry. The game can read it, but a round trip through Figma Desktop has not been verified.

## Draw a replacement goblin

1. Select the outer goblin frame and duplicate it on a working page. Call the new frame **goblin**. Keep only one of each named master in a .fig file submitted to the game.
2. In the Design panel set W and H to **20**. Keep the background transparent by removing the frame fill. A dark backdrop for review belongs outside the exported frame.
3. Zoom to 1600% or higher. Turn on the pixel grid. Use filled rectangles with whole-number X, Y, W and H. For a single pixel use a 1 × 1 rectangle. Turn off strokes, corner rounding, shadows, gradients, blur and partial opacity.
4. Start with the silhouette. The goblin's bottom painted pixels belong on row 18, leaving one transparent row below the feet. Balance the painted area around the middle of the frame. Preview a horizontally flipped duplicate to check that the creature stays centered.
5. Group the eye rectangles together as **Eyes**. Set their fill to **#FFD43B**. Use **#FFD46E** for decorative yellow. The game recolors the first yellow when the monster changes state. Keep it out of clothing, jewelry and trim.
6. Preview the sprite at actual size on black and medium gray. It must still look different from the other nine monsters when you hide the colors. Check the ears, horns or other defining feature at this size.
7. Select the **outer frame**. In Export, choose **PNG**, **1×**, and export **goblin.png**. Use sRGB. Check that the PNG is 20 × 20 with transparent corners. Exporting the painted shapes alone can crop the frame.
8. Send the single PNG, a link to its editable Figma frame and a short note describing the change. Keep screenshots, review boards and alternate versions in a separate folder. No need to draw additional eye colors or status symbols.

## Frame names and placement

Count rows from 0 at the top to 19 at the bottom. The last painted row is the lowest row containing any visible square. A floating character still needs a consistent position inside its frame.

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

Create local Figma paint styles from these sRGB values or sample the matching master. The two yellow entries have deliberately different jobs.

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

Use this route if the developer needs editable shapes with material names. Keep the names from the master and include the **id** attribute in SVG export settings. A group called **material-T** means brown. To turn the tunic blue, change the fill to **#3066DE** and rename that group **material-B**. A lowercase letter can refer to a different color. Keep all changing eye pixels in **Eyes**.

When a name and fill disagree, preview follows the layer name and gives a warning. Release validation rejects the mismatch. If you want the visible fill alone to determine color, send a 1× PNG. Send one format per character in each folder.

Keep rectangular frame clips simple. Masks, rounded shapes, complex clips, diagonal outlines, effects and CSS styling are unsupported. Use PNG if the SVG export changes the appearance.

## How it appears in play

![State and color reference](Cast.png)

The game draws the amber bar, red chevron and temporary scan diamond in addition to the eye colors. Leave them out of the master. The alternate roster under **art/Alternate** is a preview reference. Its original drawings have different bottom rows. Use the table above for new work.

For a local .fig handoff, send ten uniquely named transparent monster frames together in one sRGB document. Inside the frames use plain groups and disjoint, fully opaque, square-corner rectangles on whole pixels. Keep review copies under other names. Direct import requires a build with the optional reader. The PNG route covers individual edits as well as a full cast.
