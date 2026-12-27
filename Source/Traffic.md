# Looking for aircraft out the side window

In the P-51 test flight, the B-17 was just off the right edge of the original screen. As we flew past it, the bomber ended up behind the right wing. If we used only the triangles sent to the VGA display, there would usually be nothing there when you turned your head.

The observer in `traffic.h` takes a snapshot before the game's visibility tests. It reads the active object list, the camera position, the camera matrix and the attitude of each aircraft. It leaves the DOS visibility flags alone. If the game has hidden your own aircraft for the cockpit view, the observer respects that too.

## Following the data

1. Call `traffic::load()` once in the game folder. This reads the original vertex lists from your copy of `1A.LIB`. The 18 aircraft names are in the source. The vertices and the paint colours come from the game.
2. Register `traffic::watch` with the DOSBox observer. The code at offset `498C` has a byte signature and the expected difference between the code and data segments. On each match, the world pointer at `DS:E820` and the object segment at `DS:E840` lead to the linked list. The observer follows the pointer at world offset 12, then the link at object offset 4. It skips inactive objects. It recognises both the main display and the 256 by 127 Review Film window. Smaller insets, including the Phantom's radar, have separate lists and are ignored.
3. For each aircraft, the descriptor points to face records for up to three levels of detail. The observer matches the model name and the vertex and face counts. An unnamed model needs a unique match across at least two levels. It tries the most detailed mesh first. An invalid record discards that level. The observer also walks both branches of the draw tree used by the routine at `A6D8`. Bit 1 of a leaf controls whether a group of faces is visible. The 3D pass replaces the original wheel and strut groups with a moving assembly. It leaves the engine and exhaust groups in place. Flight Deck uses the live VGA palette and approximates stippled surfaces such as spinning propellers with transparency.
4. The position fields count 256 units per foot. The scale byte at descriptor offset 12 applies a power of two to each local coordinate. The game's angles run to 2,880 counts per turn. Apply roll, pitch and heading, subtract the camera position, then multiply by the camera matrix at `DS:E842`. The middle row includes the game's pixel aspect correction. We move that factor to the vertical focal length so all three axes are in metres.
5. Read `traffic::scene()` once emulation has returned to the host. The renderer can turn or translate the view independently of the DOS camera. A separate rendering thread needs its own copy of the snapshot.

## Aircraft paint

The same PNG can cover a plane in the old clipped renderer and the free-look view. Both use the original model coordinates to choose between the upper plan view and the side strip of the paint sheet. The new renderer does the perspective interpolation on the GPU. Texture numbers 10 to 16 are the P-51, Fw 190, F-86, MiG-15, F-4, MiG-21 and B-17 in that order. The mesh stores UV coordinates in the same 320 by 200 units as the other Flight Deck surfaces. Cyan glass, bright red markings, lines and translucent surfaces keep the original colours. The P-51 uses VGA colour 99 on both the canopy and the wings. Its older EGA colour assignments helped identify which faces were glass.

## Watching the controls move from outside

The pointer at `DS:00C0` identifies the aircraft you're flying. On its detailed exterior model, `surfaces.h` divides the original polygons along the hinges of the ailerons, flaps, elevators and rudder. The six flyable aircraft each have their own hinge positions. On the Phantom, for example, the outer wing stays at its original angle while the controls on the inner wing move.

Flight Deck keeps the paint coordinates attached to each moving piece. It rotates the piece about its hinge before placing the aircraft in the world. The stick and pedal commands drive the movement, and the flap lever follows the game. The hinge positions and angles are visual approximations. They don't feed back into the DOS flight model. Other aircraft retain their own geometry.

## Why the wings flickered

The MiG-21 has a light face and a dark face occupying the same bit of wing. The game picks the one facing you. Drawing both in 3D gave the depth buffer two answers for the same pixel. As the aircraft went past, the two colours took turns winning.

The P-47 made the problem particularly easy to spot. With an F-4 following one down, bright cyan triangles flashed across the stripes on the underside. Two things were happening. The metal and the glass shared part of the VGA colour range, and both sides of the same sheet were being drawn together.

In 7.4, `airpanels.h` compares complete outlines in the original model, allowing a different starting corner or direction. There are 269 pairs across 53 meshes. A lone reverse-facing polygon can be genuine, as it is under the Phantom. One two-sided panel now goes through the control, damage and shadow passes. With a skin loaded, paired panels share a single shade averaged from both materials. This keeps the colour steady through a roll at the cost of the original difference in brightness between upper and lower surfaces. The model viewer and the original DOS renderer still have the source records.

The PNT table supplies a stable VGA material for each face, even when DOS swaps the drawing page. The Thunderbolt and Yak-9 now reserve glass for their actual windows. Where a skin includes the insignia, the renderer leaves out the extra polygons that drew the same marking. With no skin loaded it keeps the coloured marks, with a small depth offset. The L-5 has two detail meshes. The other 17 aircraft each have three.

Once the aircraft gets small enough, DOS can stop sending wing polygons to the screen altogether. The active list still tells us where the aircraft is. The renderer can check `traffic::counts().player` to see whether the observer recovered your exterior mesh on that pass.

## Following a missile

The F-4 and MiG-21 both draw their missiles with a model called `HELL.PNT` in `1A.LIB`. Each missile has its own position and attitude. We follow that entry in the active list and use the draw tree for the little red and yellow exhaust polygons. Bit 15 in the object's flag word appears to mark the motor burn. The observer leaves the exhaust out when that bit is clear and softens the edges when it's set.

The smoke has its own place in the list too. Each `SMOKE.PNT` object has three centres. The DOS drawing records supply the radii, colours and stipple patterns. In 3D each circle gets a soft edge and fades as you fly through it. The opacity is an approximation. The position and lifetime come from the game. The same observer picks up `BULLET.PNT` line segments during gunfire.

The three descriptors in this copy of the game are at data offsets `74AE`, `9AFA` and `4FC0` respectively. The observer checks their model names and table sizes. Holding the trigger with no ammunition left can't create a missile or a trail in this pass.

## What we checked

In a 4,250-frame replay, the game entered the world renderer 795 times. We recovered the bomber's 92-face mesh on every pass. Its centre was outside the original forward view on all 202 cockpit passes. In external views we compared the first triangle of the detailed Mustang against the game's transformed vertices. Across 1,524 vertex samples, the largest differences were 0.34 horizontal and 0.19 vertical pixels at 320 by 200.

We checked the paint coordinates against the earlier renderer across the three detail levels of all seven supported aircraft. The 2,517 vertex samples agreed to within 0.001 of a texel on the 512-pixel paint sheet. Shorter flights in the other five flyable aircraft also picked up the correct paint mappings and the bomber. The remaining 11 model sets passed the archive checks but haven't all been seen in flight.

We applied each control separately to all six exterior models and checked the direction of travel and the fixed points outside the moving sections. We also compared neutral and fully deflected models in 289 exterior snapshots. The vertices of all 92 faces on the nearby B-17 were identical in both versions.

In a MiG-21 fly-by, all 94 wing-face choices we could compare with the original polygon calls agreed. The observer kept one face per wing through all 864 exterior updates, including the distant part of the pass after DOS had stopped drawing those polygons.

We replayed missile launches from both jets and gunfire from the Phantom. We saw up to four active missiles and 15 smoke objects at once. Across the four flights, the observer's missile, smoke and bullet counts agreed with the live object list on all 2,106 updates. We checked the pictures in the desktop renderer. These tests didn't involve a physical headset.

Two more runs used in-flight playback and the Review Film menu. The observer picked up the bomber in all 222 film updates and our own aircraft in the 108 exterior views.

The observer follows the main active list. The game can still remove an aircraft, omit a model or change its detail. Scenery, shadows, debris and explosions sit outside this pass.

## Undercarriage and wingtip vapour in 6.3

The host reads the simulator’s gear switch for the pilot. The six flyable models have their own pivots, wheels, struts and folding panels. The motion between the two positions is visual. Air Combat still handles the drag, ground contact and damage.

There is no separate gear switch for each aircraft in the world list. Other aircraft therefore use an estimate based on height and speed. All 18 aircraft have fittings. The L-5 keeps its fixed wheels, the Me 163 has a skid and the B-52 has four body trucks and two outriggers. Positions for the extra types come from the wing, fuselage and nacelle vertices. These are approximations.

The renderer keeps a short history of wing positions to draw vapour in a turn. It uses the pilot’s measured load or the curvature of another aircraft’s track. The first part of each trail follows its interpolated wing. After 0.18 seconds the older sections stay in world space and gradually fade.


## Stores and shadows in 6.4

The player’s F-4 carries up to four AIM-9s on two twin rails and four AIM-7s under the fuselage. The MiG-21 carries up to four K-13s. `rack.h` reads the live weapons and the original allocation event for a successful shot. The current launcher side decides which visible station empties. With unlimited ammunition a used station reloads after one simulated second. The visual launch blends onto the game’s trajectory over the first few dozen metres. The original program determines speed, guidance, hits and scoring. The host uses the original missile mesh for unassociated launches. Saved films and opposing aircraft lack a reliable live inventory.

`shadowsource.h` reads twelve dedicated shadow outlines, 53 polygons in all. The pilot has a separate slot. The remaining five slots point to nearby aircraft or the jumper. The game can reuse a single shadow type for several aeroplanes. `groundshade.h` fills the union of the source polygons once per type, keeps the atlas in memory and filters the outlines at distance. Each shadow follows its DOS position and heading with the same presentation timing as its owner. The stipple has half black pixels, so the new terrain shader halves the surface colour once, even where masks overlap. The projection falls vertically on the ground, runway lines, hills, walls and roofs. A metre of tolerance covers painted markings and rounding at contact. Clouds remain separate.

`airpage.h` fetches the correct model data for aircraft sharing a single DOS drawing page. The Target window can use the remaining two-sided panel even at the lowest detail level. It falls back to the original silhouette if no part of the model covers a pixel. These changes leave the simulation and its visibility flags alone.
