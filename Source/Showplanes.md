# The hangar aircraft

The 19 display models in `showplanes.h` and `heritage.h` are original low-poly artwork. The P-51 sits nose-up on its tailwheel, the MiG-15 carries its tailplane high on the fin and the Phantom has separate intakes, upswept wingtips and a drooping tailplane. A separate removable door fits the orange X-1.

The shapes and paint schemes are artistic approximations. The serials, unit markings and stores are there to give each machine its own character. They don't establish the identity or configuration of a particular airframe. These models appear in the studio, Tactics and briefing cards. The first seven also appear in the hangar. The DOS simulation still decides how the aircraft fly.

## Aircraft 8 to 19

Use the left and right arrows in Inspect aircraft. The twelve additional models load on demand. The local IDs in order are Me-109E (109), Me-110B (110), Me-163B (163), Me-262 (262), P-47D (47), B-17E (17), Yak-9 (9), B-29C (29), MiG-17F (117), F-105D (105), B-52 (52) and L-5 (5). The model dimensions and period paint are approximations. The serials are illustrative. These aircraft remain under game control during flight.

## Adding an aircraft

Include `showplanes.h` in a C++17 translation unit and call `showplanes::build(faces, id)`. It appends to a `std::vector<vc::Face>`. Use one of the IDs below. Build each model once and apply the hangar's placement transform to its vertices.

Each local origin is on the floor beneath the wing centre. The pilot faces −Z, starboard is +X and up is +Y. Coordinates are in metres. The lowest tyre point on each aircraft sits at Y = 0.

| ID | Aircraft | Faces | Triangles | Width | Height | Nose to tail along Z |
|---:|---|---:|---:|---:|---:|---:|
| 51 | P-51 Mustang | 3,322 | 7,534 | 11.31 | 3.88 | −3.96 to +5.64 |
| 90 | Fw 190 | 3,182 | 7,330 | 10.53 | 3.72 | −3.25 to +5.21 |
| 86 | F-86 Sabre | 3,516 | 7,852 | 11.35 | 4.25 | −5.51 to +5.78 |
| 15 | MiG-15 | 3,335 | 7,430 | 10.11 | 3.79 | −5.04 to +5.45 |
| 4 | F-4 Phantom II | 4,161 | 9,250 | 11.73 | 5.03 | −11.00 to +8.06 |
| 21 | MiG-21 | 3,317 | 7,454 | 7.20 | 4.56 | −8.66 to +6.78 |
| 1 | Bell X-1 with door removed | 3,299 | 7,308 | 8.55 | 3.19 | −5.44 to +4.30 |

These are measured mesh bounds, including probes, propellers and navigation lights. Allow a little extra room for the open door.

## Fitting the X-1 door

Call `showplanes::hatch(door)` on a separate vector. Its 94 faces and 204 triangles are already in the closed position in aircraft coordinates. Apply the door animation first, then the same aircraft transform used for the fuselage. To display a stationary closed aircraft, append the door directly to the aircraft vector.

The starboard opening runs from Z = −2.85 to −1.85. It follows the cylindrical skin with X = 0.73 cos θ and Y = 1.65 + 0.73 sin θ, from −30° to +45°. The inner latch starts near (0.672, 1.780, −2.730). The seat cushion centres on X = 0, Z = −2.27 with its top at Y = 1.625. The display model supplies the empty seat and panel. There is no animated pilot in the hangar.

## Drawing and editing

Each fuselage uses a series of elliptical cross-sections. Wing stations define the sweep, chord, camber and dihedral. The small polygon letters, national markings, identification bands, walkways, panel seams and filler caps travel with the airframe. All faces use solid RGB colours with some shading baked in. No external texture files or game assets are required by this header.

Draw the faces as two-sided triangle fans with a depth buffer. Draw the translucent canopy panes after the opaque geometry. Fine details can shimmer at very small screen sizes. Keep the camera's near and far planes reasonably close to the visible hangar to preserve depth precision.

A stand-alone C++ fixture checked the first seven meshes and the door for finite coordinates, valid face sizes, alpha ranges and degenerate triangles. It also rendered side, overhead and front-quarter views for inspection. Its measurements are for the local meshes before hangar lighting and placement.
