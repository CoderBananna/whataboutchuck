# Ground damage in the retail DOS game

**Finding.** A truck can take damage and become a crater. The hangars, towers, industrial buildings, bridges, revetments and SAM installations in the two recorded flights have no corresponding damage state. A burst or scorch mark on the ground by a hangar is quite possible while the hangar stays intact.

This is a read-only trace of the retail program in `work/image.raw`. Code addresses below are hexadecimal offsets in that unpacked image. The data segment begins at 3BD60. The Gravis executable has a different layout.

## Object checks

The retail object table at 34FA2 assigns 19 actor types, including the Truck. The fixed scenery entries begin at 34FDE. I checked the descriptors and flags in `v6/impact/trace/objs.dat` and `v5/traffic/fly/objs.dat`, with their corresponding `ds.dat` snapshots. Counts below are descriptor matches with plausible object flags.

| DOS model | DS descriptor | Mustang | MiG-21 | Flags at object +2 |
| --- | --- | ---: | ---: | --- |
| BUILD | 4F70 | 1 | 1 | 0013 |
| BRIDGE | 4F20 | 23 | 28 | 0211, 0251, 0253 |
| HANGAR | 740E | 24 | 24 | 0211, 0213, 0251 |
| TOWER | 9FBC | 11 | 7 | 0211, 0213, 0251, 0253 |
| REVET | 97DC | 29 | 21 | 0215, 0217, 0255, 0257 |
| SAM | 9AAA | 0 | 25 | 0011, 0051 |
| MOUNT2 and MOUNTAIN | 8E22, 8EF6 | 109 | 81 | 1111, 1113, 1119, 1151, 1153 |

The archive also contains FACTORY.PNT. I found its descriptor at DS:6AE4 and the name at 38039. The descriptor has no literal reference in the unpacked image, including the model list at 35730 and the scenery table. The model called BUILD is the industrial group in these snapshots.

## What happens when a round hits

1. At 02942–02955 the projectile update requests collision mask 0100. The routine at 28540 adds the active bit at 2857C. Its cell and linked-list scans at 28F93–28FA1 and 29047–29055 require all bits in 0101. Both mountain models qualify. None of the six structure types above qualifies. A separate test at 28791–2879F returns FFFF on a ground intersection.
2. Contact reaches 0BD57 via 02A14. At 0BDBA an object needs flag 0800 to enter actor damage. The actor extension starts at object +18 or +24 bytes, depending on flag 0002, per 0225A–02275. Its type pointer is at +0 and remaining strength at +4. At 0BDD8 the handler excludes types with FF at type +9. Otherwise weapon power and armour are checked before subtracting strength at 0BF42–0BF50 and writing the result at 0C082.
3. Truck type DS:2512 points to A0FE and has 5A (90) at +9. The low two bits of its type flags at +12 are 1. A fatal hit therefore takes 0C020 to 0C06B. The converter at 0C36B writes model 52A2 (CRATER) at 0C3B9, clears flags at 0C3E0 and changes the actor type to DS:2540 at 0C3EA.
4. A ground hit on the missile branch calls 2DB69 at 0BDA6. Five crater slots at DS:BD18 through BD30 use template DS:4720 and reuse the oldest slot when full. The shared effects branch at 0C097–0C0C2 can produce visible effects even when there was no actor damage.
5. Detail changes are a different source of disappearance. At 2335F–23388 the scenery callback changes the active bit of objects whose descriptor has flag 1000, according to DS:F108. This includes BUILD, HANGAR, BRIDGE, TOWER and SAM. Treating an inactive object as a kill would produce false wrecks.

## Flight Deck 7.0

The optional **Destructible buildings and bridges** setting passes `--destruction` to the live 3D host. Leaving it off avoids the extra projectile hook and retains the normal detail settings. Film viewing is excluded.

The retail projectile step saves the old position at SS:BP−14h. At 0295A, after the game’s intersection call, the observer checks the segment relationship and instruction signature before reading the new position at object +6. Each coordinate is a signed 32-bit number in 1/256 ft. Model 4FC0 is a bullet, 74AE a missile. Neither a muzzle flash nor a nearby DOS crater counts as a direct hit.

The optional pass keeps the detailed structural meshes available across view changes. A segment first checks the bounds of each building and then the actual double-sided triangles. Only the nearest crossing counts. A continuous track cannot take out several buildings. BUILD, URBAN and URBAN2 each have three separate buildings. The layer underneath stays put. Flat city artwork, revetments, SAM pads and vegetation are excluded. Trucks retain the retail damage rules.

Gun hits accumulate per building for that sortie. Houses and industrial buildings take three, towers four, hangars five and bridges eight. One missile is enough. These are Flight Deck tuning choices. A revision invalidates the terrain cache on collapse. Detached panels, metal, fire and dust follow the original simulation clock. The site remains in the wreck table until the map changes or the simulation clock restarts. The engine never writes an aircraft hit, removes a game projectile or changes the ground collision mesh. A collapsed structure is still present to DOS logic. Films and campaign saves have no extra damage records.

For a diagnostic flight add `--trace`. The file structures.csv contains an initial tracking row with the number of sites and then the individual gun contacts, missile hits and collapses in map metres. Only geometry with a matching decoded mesh can be struck.

## Aircraft impact handoff in 7.3

A B-29 spiralling into the ground can leave its own slot inactive and create a separate ground impact. In an F-4 mission, slot 21729 held the inactive B-29 at frame 3460. The fifth crater entry at DS:BD30 referred to slot 1553 with the same east and north coordinates and a creation time of 3417 game ticks. The explosion above it was a separate object.

The aircraft renderer checks both impact paths in airloss.h. For the shared pool it verifies the actor identity and inactivity, damage, object segment, exact horizontal coordinates, age of the entry and proximity to the last observed aircraft. Ground strikes by unrelated weapons and ordinary gaps in observation must leave the wreck unconfirmed. Once confirmed, the visual scar and large pieces survive reuse of the ground-effect slot for the rest of the mission, subject to the existing 24-loss budget. The B-29 and B-52 share a crater size. The meshes and breakup cuts still use their own dimensions. The cockpit scenery option has no bearing on aircraft losses.
