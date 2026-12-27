# Looking over the wing

There's a good reason the airfield can disappear when you look left in the Mustang. At the start of our 10,000 ft test flight, the nearest one is 13.25 km away, almost directly under the left wingtip from the pilot's point of view. Bank left a little and you can pick out the runways, hangars and perimeter over the wing.

The game already has enough information in memory to draw the country behind you. The DOS renderer quite sensibly leaves out anything it reckons you can't see. It also swaps a broad stretch of river for a blue line once you're far enough away. A headset or a second camera needs to make those decisions from a different spot.

Flight Deck reads the landscape at the start of the main world drawing pass. It takes the positions of the scenery from the game's map, looks up the original three-dimensional points in your copy of `1A.LIB`, then uses the game's own face records, colours and camera orientation. The display can turn or lean independently of the simulation. Even a field behind your seat is available to draw that frame.

## Scenery in 6.7

The 3D renderer takes its material assignments from the model descriptor, face and detail level. See 'scenery.h' for the mappings and 'groundart.h' for the 27 original surface patterns. The render device builds them locally as separate slices of a mipmapped texture array. Adjacent map pieces use the same world coordinates. The road and runway markings follow local coordinates. When two ground polygons overlap, the cut pieces retain the UV gradient and shadow receiver of the source face.

Scenery textures is on by default. The launch argument '--plain-scenery' uses the flat mesh colours. The map sprites in 'mapplane.h' come from the six hangar models, cached separately from the land and rendered over the other map features.

Vietnam has 25 SAM placements. Each has an 11-byte record starting between 0x1884 and 0x198C in the unpacked VIETNAM.W. The 25 coordinates and headings match the live scenery pool. Germany and Korea have none. The DOS routine at CS 6A18 uses a distance estimate formed by adding the absolute east, north and height differences. At normal zoom the SAM descriptor at DS 9AAA gives a coarse cutoff of 113 × 256 ft and a solid-model cutoff of 31 × 256 ft. Neither value is a firing range. Flight Deck reads the active scenery before this camera test. High retains full detail, Medium changes detail with distance and Low uses the simple site symbol. This is still the default. See the optional 6.8 fly-by below.

TRUCK is a moving object. Its descriptor is DS A0FE. The scenery code consumes the stock actor via the paged model path in 'traffic.h'. With textures enabled we prefer its 24 polygons at all distances because its 15-polygon mesh leaves the wheels out. The simpler record remains a fallback if the detailed record is unavailable. The truck stays out of aircraft tracking.

## What's in the map

In our Mustang test the 25 cells held 746 active scenery objects. These included 180 stretches of river, 177 road sections, 109 hills, seven airport outlines, 16 runways, 29 revetments, 24 hangars, 11 towers and 23 bridges. There were 4,179 polygons and lines in all. The F-4 test had another map with 5,826 polygons and lines.

The airport model gave us a lovely little puzzle. There are 12 records in it, but only 11 lines. The twelfth sends a projected point to a routine which immediately returns. The strips are separate objects and each detailed strip carries eight white markings. Looking for the rest of the airport inside that twelfth record would have been a long afternoon.

Clouds have a different trick. The game positions nine groups of seven discs. Each disc has a centre in space, a radius and a palette colour. The DOS version dithers them. Flight Deck passes the original centres, radii and colours to the new renderer, sorted from far to near. Turning off Clouds in the game clears them from the scene. The display tracks each puff in map coordinates, fades new and retired puffs over about 0.87 seconds, and blends into mist when the pilot passes through one. These are soft discs and a density estimate. They can still overlap, and they don’t model a full 3D weather volume.

Watch the fields either side of the canopy at low level. Small variations in the ground colour move past much faster than the more distant hills. Several scales of detail stay fixed to the map and fade below pixel size. The design draws on [NASA’s research on motion parallax in low-level flight](https://hsi.arc.nasa.gov/groups/HCSL/publications/Foyle_AHS92.pdf#page=2). There’s no added head shake, artificial field-of-view change or speed multiplier.

## For the curious

Offsets here apply to the supplied DOS release. `world.h` checks the code signature and the relationship between the code and data segments. It ignores the little 32 × 25 instrument view that uses the same drawing call in the F-4.

| Place in the game | What we read |
|---|---|
| CS 498C | Main drawing pass, just before the sky |
| DS E820 | Map pointer. Width, height and cell table offset at +4, +6 and +8. Cell segment at +14 decimal |
| DS E840 | Object segment. Each four-byte cell entry starts with an offset into this segment |
| Object +0, +2, +4 | Model descriptor, flags and link to the next object |
| Object +6, +10, +14 | Signed 32-bit east, altitude and north positions, 256 units per foot |
| Object +18 | Heading rotation in eighths of a degree, omitted when flag bit 1 is set |
| Descriptor +12, +20, +22 | Local scale exponent and model pointers for the two landscape detail levels |
| Descriptor +36, +38 | Original model offset and segment for buildings that share a temporary drawing buffer |
| DS E822 and E842 | Camera position and nine signed matrix entries. The three rows use divisors of 16,384, 14,244 and 16,384 |
| DS E634, E636 and E836 | Projection centre and focal length exponent. At normal zoom the horizontal and vertical focal lengths are 256 and 222.5625 VGA pixels |
| DS 00B6 and BC1E | Clouds setting and the first of nine object offsets |

The engine loads vertex triples from the uncompressed PNT members of the user's library. Polygon and line records start 14 bytes into the corresponding live mesh. Some objects share one scratch area when the game draws them. Reading their original resident records lets us draw all the hangars and towers at once.

The new view keeps the most detailed available scenery at all distances. We raise the runway surface by eight centimetres and flat lines by twelve centimetres in the display so the depth buffer can tell the paint from the ground. The original positions in DOS stay put. The landscape has a finite extent. Sky colour, haze and the subtle colour changes in the flat ground between the modelled fields are display choices. The observer covers the identified scenery and clouds. Other effects can remain exclusive to the DOS view.

## Checks

We replayed the Mustang at 2,500 ft and 10,000 ft, a bank and roll, and an F-4 flight. The 12,200 underlying VGA frame hashes matched the preceding observer build in the same four test folders. In a separate comparison with the earlier Flight Deck host, the launch screens differed between folders on frames 3 to 59. All compared frames from 60 onwards matched. In the high Mustang run all seven visible cloud discs agreed with the DOS projection to within roughly a pixel.

## The Vietnam SAM sites in 6.8

### What we found in the English DOS release

The executable has a scenery table and a separate actor table. The 25 placements in VIETNAM.W use scenery descriptor DS 9AAA. Its two literal references in the unpacked image are the scenery catalogue and the model table. The actor table contains 18 aircraft and the truck.

In the code segment at DS minus 3B48 hex, the projectile allocator at IP 1B43 has two direct callers. The player call at 2BF7 passes the selected weapon. The AI call at 7AEB passes a weapon from the current actor and the shooter handle in DS ED56. Of the actor weapon slots, only the F-4 and MiG-21 have entries that use missile model 74AE. The three weapon records are 1466, 1494 and 14C2. We found no route from a scenery record to this allocator, nor another ground launcher in the supplied edition.

We checked the weapon list against 51 mission files. Briefings and historical notes can mention SAMs. In five Vietnam runs, including Linebacker, 6,687 observed world updates yielded no launch from a site. An F-4 flight with deliberate launches verified the observer by detecting four Sparrows and a Sidewinder. This check applies to this DOS edition.

### What Flight Deck adds

Choose the 3D cockpit and enable SAM launches (visual only), or use Alt + J. The launcher passes '--sam-pass'. With the switch off, the ordinary scenery cache and DOS projectile handling remain in use. With it on, 'world.h' reads the site positions and headings. The bases and ends of the three rails come from the original SAM.PNT vertex pairs 15/14, 28/27 and 41/40, with the instance's scale and rotation. 'samrail.h' replaces just those three guide lines with steelwork. The 3D rails stay visible at all detail levels while this option is selected. The centre missile is part of the scenery.

'samfx.h' chooses a rail and fixes a visual fly-by curve. Its time base is the game's 256 Hz simulation counter. The US aircraft check covers F-4E, P-51D and F-86E. A site needs a second within 4,300 m of the nearest rail, at least 55 m of height above the site and 360 m of separation at launch. A 24-second global rest follows each shot before another one-second check. These are presentation choices. They say nothing about real missile performance or the original DOS rules.

'samart.h' draws the rocket, exhaust and dust. A camera-facing ribbon and expanding puffs follow timed samples of the same path. The smoke thins over seven simulation seconds. The missile has a private interpolation identifier excluded from target selection. No DOS projectile, threat alert or hit is generated. The effect is excluded from film playback and stops on ejection, disabling the option, losing the active site or starting another sortie. Under '--verify' with '--trace', 'sam-effects.csv' records the visual pass separately from actual game missile counts.
