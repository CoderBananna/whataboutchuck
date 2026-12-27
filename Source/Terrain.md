# How the scenery is drawn

The field beside the Mustang, the little building and the roads across the paddocks all go through the game's aircraft renderer. A narrow river uses a line. A wider stretch uses a four-sided polygon. The sky gets a separate pass.

Flight Deck takes a copy of the visible points just before the DOS drawing routines use them. It draws supported land features in the original order on a 1280 × 800 surface, using four samples per output pixel. The display then corrects the aspect ratio to 4:3. A road or river that narrows to less than a VGA pixel can still have a fine stroke. That minimum width is a presentation choice.

The F-4 gives a good view of two types of hill. The small green one ahead is made of triangular faces. The larger one on the right uses a mixture of triangles and larger polygons. Flight Deck draws the same faces, in the same order and with their original shading.

The narrow sections of river turned up another little trick. The game can project the ends of two neighbouring sections a pixel apart. Flight Deck checks that the colours match and that the two sections run away from the join in opposite directions. If the ends differ by at most one VGA pixel on each axis, it meets them halfway. It then measures each output pixel's distance from the line to smooth the edges of the blue ribbon. Wider stretches keep their polygon outlines.

The game also projects a pair of points on the horizon. The renderer measures the spacing of the original VGA colour bands along the perpendicular to that line and interpolates between the colours. That keeps the haze aligned with the view as the aircraft rolls, including when the ground is above the pilot.

## Places to look in this copy

These are hexadecimal offsets within the game's rendering code segment. The observer checks the segment relationship and instruction bytes before reading any coordinates.

| IP | What Flight Deck observes |
|---|---|
| 498C | Start of the world view and the current viewport bounds |
| 8AF6 | Projected horizon points at BP − 1B2, − 1B0, − 1AE and − 1AC |
| B132 | Polygon point list at DS offset 0A50, count at 0C7A |
| B286 | Line endpoints at DS offset 0C7C |
| 49B0 | End of the world object loop |

The model pointer at DS offset EA14 distinguishes the road grid at 5140, hills at 8E82 and 8F56, waterways at 98AC and 98C5, individual roads at 9938 and 9951, and groups of fields and buildings. A separate list of supported record ranges keeps unrelated models out of this pass.

The game can be building the next view while the current VGA page is still visible. Flight Deck keeps five recent views and checks samples along their projected edges against the page on display. It masks other models and checks the local colours before painting. Cockpit art, instruments and aircraft have their own passes. Unrecognised scenery, dots, effects and cloud patterns can retain their original pixel edges. Thin edges and objects sharing a colour can still leave the occasional fleck.

## Replay checks

The P-51 replay reached the first complete world view at frame 2,507. The pass drew scenery on 1,638 of the next 1,744 display frames through frame 4,250. It sat out a 106-frame stretch during the upward-looking fly-by. A separate cockpit replay used the numeric keypad to bank and roll. All 544 world frames in that run matched. Neither replay applied terrain in the preceding menus.

The 4,250 underlying VGA frame hashes matched between the first and final terrain builds. I also checked the hills and river changes on all six flyable aircraft. In the F-4 run, frame 2,550 picked up seven extra hill faces. These tests covered the supplied copy in the normal DOSBox CPU core. The observer only reads game data.
