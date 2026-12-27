# Painting your own aircraft

Try the Mustang first. Choose **Redrawn**, tick **Redraw aircraft polygons** and **Apply aircraft paint**, then take a look from outside. You’ll see aluminium panels, navy stripes and red wingtips. For a second example, fly against a P-47D and look for the chequered cowling and broad black and white stripes.

## Make a copy

1. Choose **Open custom art folder** in the launcher. Open the `Skins` folder and copy `Art/Skins/p51.png` into it from the installation. You can use any of the files below.
2. Open the copy in a paint program that preserves PNG transparency. Keep the canvas at 512 × 512 pixels and save as an RGBA PNG.
3. Close the flight window and start another flight to load the change. Move the override out of Skins to get the supplied paint back. Switching the paint option off restores the original aircraft colours.

Flight Deck tries your custom file first, then the installed artwork. If neither loads, that aircraft keeps its original colours. There’s one sheet per type. A change to the Mustang shows up on every Mustang in the flight, including your wingman’s. The separate inspection models in the hangar have their own paint.

The colours and markings take their cues from the period and the inspection models in `heritage.h`. The codes are illustrative. They don’t identify a particular aircraft on the day of a mission.

| Flyable aircraft | Paint file |
| --- | --- |
| P-51 Mustang | p51.png |
| Fw 190 | fw190.png |
| F-86 Sabre | f86.png |
| MiG-15 | mig15.png |
| F-4 Phantom | f4.png |
| MiG-21 | mig21.png |

| Other aircraft | Paint file | What to look for |
| --- | --- | --- |
| Me-109E | me109.png | Yellow cowling, rudder and tips |
| Me-110B | me110.png | Dark green splinter camouflage and a pale tail band |
| Me-163B | me163.png | Red nose, swept wings and large crosses |
| Me-262 | me262.png | Twin jet nacelles and a red band aft of the wings |
| P-47D | p47.png | Aluminium, invasion stripes and a chequered cowling |
| B-17E | b17.png | Olive drab, gold tips and a white star on blue |
| B-29C | b29.png | Bare metal panels, red fin cap and post-war stars and bars |
| Yak-9 | yak9.png | Blue-grey camouflage and Korean red-star roundels |
| MiG-17F | mig17.png | Green camouflage, wing fences and yellow stars on red |
| F-105D | f105.png | Tan and green camouflage with a dark radome |
| B-52 | b52.png | Dark flanks, swept lettering and paired engine pods |
| L-5 Sentinel | l5.png | Olive high wing with black and white bands |

## Where the paint goes

The picture is a pair of projections. The top three quarters cover both horizontal surfaces. The lower quarter wraps over the sides. Leave a few pixels of spare paint around each edge.

| Surface | Horizontal pixels | Vertical pixels |
| --- | --- | --- |
| Plan view | Wingtip at 8, centreline at 256, opposite tip at 504 | Nose at 8, tail at 376 |
| Side view | Tail at 8, nose at 504 | Highest point at 392, lowest at 504 |

On the Mustang, try a stripe through the plan view between x=410 and x=440, then mirror it between x=72 and x=102. You can see both wings in a bank. The fin uses the left end of the lower strip. Both sides share the same paint, so lettering will appear reversed on one side. The top and underside also share their paint.

Transparent pixels preserve the game’s colour. Opaque pixels take the paint colour, shaded by the brightness of the original face. Partly transparent paint lets some of the original colour show through. Thin details fade with distance as the renderer filters the texture. Keep important markings broad.

## How the mapping works

At launch, `livery.h` reads the original aircraft vertices from the uncompressed `.PNT` entries in your own `1a.lib`. The L-5 has two levels of detail and the other 17 aircraft have three each. The renderer uses the full dimensions across all available levels to align the projections, then chooses the larger projected area for each face.

In 3D, the observer attaches paint coordinates to the aircraft mesh and the GPU filters the paint. In the older clipped view, ten aircraft share a block of DOS memory starting at `DS:CE34`. The paint code checks the name and the vertex and face counts at every available detail level before choosing a sheet. This matters when the game draws two different aircraft in succession and an old name is still sitting at the end of the block.

The clipped renderer checks the vertex numbers, screen positions and camera depths against the DOS draw. It interpolates u/z, v/z and 1/z across each scanline, then divides to recover the paint coordinates. That keeps the rivet lines attached in a bank. A clipped face without matching vertices keeps its old colour. Glass, bright red emblems, lines and stippled propellers also keep the original treatment. Paint never changes the flight model or writes to DOS memory.

## Rebuilding the supplied sheets

From a Windows command prompt with the .NET Framework C# compiler on the path, run these commands in the source folder. Choose an empty output folder so you keep your hand-painted copies.

```bat
csc /nologo /r:System.Drawing.dll Paint.cs
Paint.exe SampleSkins --ai-only
```

That makes the twelve sheets in the second table. Omit `--ai-only` to generate those and the five flyable types drawn by `Paint.cs`. Keep the separate Mustang sheet from `Art/Skins`. To try a new scheme, copy just that PNG to the `Skins` folder in your custom art folder and restart the flight.
