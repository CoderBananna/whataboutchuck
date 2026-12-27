# Engine exhaust, vapour and missile smoke

The full 3D flight renderer reads the DOS object list at the world callback. The game owns all positions, damage and weapon releases. Emission follows the 1/256-second flight clock. No trail is advanced by an extra desktop frame or a second headset eye.

* B-17E, B-29 and B-52D each have four outlets. The B-52 uses the centre of each paired pod. The Me 110B and Me 262A have two. The F-105D uses its tailpipe. The coordinates in plumes.h follow the PNT meshes. Exhaust blends to white between 4,600 and 6,500 metres. Visibility fades before 15 km. This altitude rule is an artistic approximation.
* For enemy turns, wingwake.h takes the stronger of the sustained acceleration estimate and a smooth bank cue above about 22 degrees, then weights by speed. The pilot keeps the original g-based effect. Paged aircraft use the same backing data as traffic.h.
* A live 74AE projectile with its motor flag set deposits a trail at its actual position. The pilot’s hardpoint animation supplies the first few positions. The opponent’s trail follows the game projectile directly. Both use the same soft ribbon shader as the optional Vietnam fly-by. The trail hangs in the air after burnout. The camera does not aim the projectile.
* The renderer stores bounded histories, drops discontinuities and resets on mission changes. It reserves 12 histories for missiles and 20 for exhaust. The newest vertices inherit the visible model’s interpolation. Older samples stay in world space. Long-range trails use fewer segments and the shared plume budget is 2,600 ribbon faces. These effects are for live flight. They do not retrofit the old film format.

## Wing vapour in 7.1 (previous version)

The cockpit wing and the PNT wing have different shapes, sizes and origins. A wingtip from the outside model sits well away from the visible surface inside the cockpit. For example, the loaded Phantom PNT half-span is 25.6 game metres. The pilot sees a 5.85 metre half-span. The two views also have separate lenses on a monitor.

* wingwake.h keeps up to 192 timestamped poses per aircraft. Each pose stores position and the three orientation axes. The live load and time always come from the current game data segment, including when a model is paged. Neither the display refresh rate nor the second eye generates samples.
* wingflow.h uses the upper surface function in fleet.h in the cockpit. It follows camber, sweep, taper, the Phantom’s dihedral break and the propeller fighters’ rounded tips. The pilot’s trail points are reconstructed in the current aircraft frame and drawn in visor.cpp after opaque airframe geometry with the same lens and eye position as the wing.
* The external view uses the level actually submitted by traffic.h. The edge table covers the six flyable PNT models at all three detail levels. The medium-detail MiG-21 has different left and right tips. The two Phantom panels meet at a change in dihedral. Other aircraft retain their earlier tip trails.
* The narrow stream, curling strand and translucent pressure patch are tuned for visibility. The local arc and the historical trail meet at one point. The wake strength increases with airspeed and load. Above 3.05 g the effect builds towards full strength at 6.55 g. Atmospheric humidity and circulation are not simulated.
* The projected tangent is averaged over the width of the stream. This avoids the bright spikes caused by folding a translucent strip back across itself when looking along the wing.

## Separate wing condensation and tip wakes in 7.2

The old continuous curve joined the middle of the wing to the outer edge. This put a bright hook across the markings when viewed from above. The new renderer keeps two independent sets of vertices.

* Materials 40 and 41 form a rippled translucent patch and a short arched stream. The stream travels from 1.8% to 76.6% of the local chord. It fades before a raised aileron can cut through it. Its centre is at 62%, 60%, 56%, 57%, 53% or 44% of the half-span for the Mustang, Fw 190, Sabre, MiG-15, Phantom and MiG-21 respectively.
* Material 39 starts at the outer trailing edge. The cockpit uses the skin at 99.3% of the half-span. The external model uses the tip cap of the visible level of detail. Reprojecting that point through the stored poses gives the long wake. The curl grows from zero radius and winds in opposite directions behind the two wings. It blends back into the core sooner from the cockpit to avoid bright folds when looking along the trail.
* Both the short stream and the extra spiral fade with camera distance between 620 and 850 metres. Other aircraft types keep their previous tip treatment. The original simulation still drives the aircraft. The width, brightness, curl and persistence are artistic choices.
* For a regression check, measure each stream along its local chord and its sideways travel as a fraction of the half-span. Expect less than 1.5% lateral travel, at least 35% of the half-span separating the two origins and less than 0.5% of the half-span between the wake centre at release and the external tip edge. The point is deliberately lifted 0.4% to clear the mesh. Check material 41 independently of the pressure patch and both material 39 strips.
