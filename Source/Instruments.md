# How Flight Deck reads the instruments

On the Mustang the oil and fuel needles sit two pixels apart. They look like one red line at a glance. On the Sabre it’s the compass that gets a second hand. The giveaway is a little table in the game called `DIALINIT.BIN`. Its 4,320 bytes split neatly into six sets of ten 72-byte records.

## Getting the angle before the rounding

The game loads the selected aircraft’s 720-byte block at image offset `01DAAh`. It copies each instrument to a separate record in its data segment. The records hold the pivot, range, phase, colour, length, number of hands, whether the needle runs backwards, and how often to update it. The two propeller aircraft leave two of the ten slots disabled.

There’s a useful shortcut at `021C8h`. By this point the game has clamped the reading, applied the instrument’s scale and direction and wrapped the result into one turn. AX still holds the angle in eighths of a degree. A few instructions later, sine and cosine turn it into an integer endpoint for a needle that can be only six pixels long.

Flight Deck reads AX there, checks which instrument SI and DI refer to, and waits for the end of the instrument update at `0215Eh`. It also reads the game’s horizontal correction at `DS:0672h`, the altimeter’s thousands display at `DS:B164h` and the original line endpoints. The drawing code uses the game’s angle on the 1280 × 800 surface, including when the reading has moved too little to change the VGA endpoint. It respects the original update schedule. There’s no extra smoothing between readings.

These are offsets into the expanded DOS load image of the tested copy. The code segment starts at `008E0h` and the data segment at `3BD60h`. The observer watches IP `18E8h` and `187Eh`, then checks the segment relationship and instruction bytes. It only reads emulated memory. The display can lag the simulated CPU by a frame, so the renderer keeps twelve recent updates and checks the line colours and endpoints against the visible VGA page before drawing. A cached instrument without a matching angle can still use the original endpoint. A needle can be hidden behind a number or another hand, so the renderer picks a complete set of readings for the panel. If fewer than half the hands match the visible page, it uses the most recent checked set for that aircraft. Until it has one, the dials stay unpowered. The gallery also shows unpowered faces.

| Cockpit | Circular faces | Moving hands | Attitude display |
|---|---:|---:|---|
| P-51 | 7 | 8 | Red line and fixed index |
| Fw 190 | 7 | 8 | Red line and fixed index |
| F-86 | 10 | 11 | Blue and brown ball |
| MiG-15 | 10 | 10 | Blue and brown ball |
| F-4 | 10 | 10 | Blue and brown ball |
| MiG-21 | 10 | 10 | Blue and brown ball |

The bezels, lettering, graduations and pointers are new artwork. Their styling is an interpretation of the DOS panels. The angles follow the game’s calibration. Several labels on the tiny originals are abbreviated, and the markings here are for the simulator.

## Getting the needles inside the bezels

On the Mustang I could line the pointer up with the middle of the DOS instrument and still miss the middle of the brass ring in Photo. The illustrated and photographic panels each need their own centres and radii. The table called `glass` in `gauges.h` gives the Photo measurements in pixels on the 1280 × 800 artwork, before the 4∶3 correction. It includes the little scrolling compass and the attitude indicator.

For an identified panel, Flight Deck first covers each instrument opening with its artwork and a dark backing. It draws the new faces and then the moving parts on that surface. The 3D cockpit takes its live instruments from the finished surface. If a frame is missing a reading, the old pixelated face can’t flash through the glass. Classic still shows the original page.

## The rolling compass

The Mustang and Fw 190 use the same 21 × 8 opening for a scrolling compass. At image offset `0F5D2h` the game converts the aircraft’s heading to a position on the tape. It puts the cardinal letters 16 VGA pixels apart and draws a tick every four pixels. A complete turn therefore has 64 possible tape positions. Two small lamps beneath the tape are drawn separately.

Flight Deck checks the whole opening against those 64 positions, including partial letters crossing the edge. A match gives it the exact letter and tick positions to redraw at four times the size. The two lights follow the game’s two separate lamp patches. If the tape is obscured, Flight Deck uses the camera heading from the same instrument update to place the card. An unrecognised lamp stays dark. The heading readout above the windscreen can change by several degrees between steps on the tape, just as it can in DOS.

## Bank, pitch and the switches

The horizon instruments have their own drawing code. On the jets the renderer checks the exact number of blue and brown pixels in the ball. For example, the F-86 uses 489 pixels centred on (201, 179). It fits a line through the transitions between the two colours and checks which side is sky. That last step matters when you roll the aircraft upside down. The propeller aircraft show a red line, part of which disappears behind a fixed metal index at steep bank. The renderer fits a line to the remaining red pixels. Both methods keep the precision limits of the VGA instrument. If the line disappears, Flight Deck holds the last measured angle for that aircraft until the next good reading. An instrument with no reading yet stays unpowered.

The levers were a handy check on the lamps. Lowering the gear on the Sabre moves the right handle. On the MiG-15 it moves the rightmost of three red knobs. Both changes follow bit 2 of the same byte, `DS:F0BCh`. Bit 1 operates the flaps and bit 3 operates the brake indicator. The Phantom’s little throttle lamp uses bit 0. Flight Deck reads all four together. It also takes the throttle percentage from `DS:F035h`, where the game reads it to drive the throttle needle. These are the game’s indicator states. They don’t give us the travel of a wheel halfway through retraction.

## The small windows

The ammunition strip has its own copy of the figures, separate from the yellow figures outside the cockpit. Reading the strip directly means you can lose the yellow readout and still see how many rounds you’ve got. Flight Deck matches the original 4 × 6 font from `2a.lib` before lettering the new glass. The two later jets have separate chaff and flare counters. An unreadable strip stays blank.

The radar glass uses the game’s colours and return positions inside each round opening. There’s no extra target detection. The little coloured marks in the Mustang’s sight base and the two small instruments above the MiG-21 panel come from the artwork on the DOS page. They stayed still throughout these checks. They aren’t extra flight readings.

## Checks on this copy

I used the same mission setup on each aircraft, then operated the gear, brakes and flaps. All 57 hands across the six cockpits matched live angle records at frame 2,550. Across the six runs, every underlying VGA frame hash matched the baseline for 3,400 frames per aircraft. Each aircraft retained its full hand count from frame 2,550 to 3,400 inclusive.

A separate virtual joystick test put each aircraft into a bank. I checked six frames per aircraft from frame 2,550 to 3,300, including inverted jet displays. The attitude renderer accepted all 36 examples. These checks cover the recorded flights and this game build. They don't establish how every damage state, palette change, menu overlay or other edition will behave.

For the compass I checked all 64 positions against the game’s font and tick spacing. The detector accepted all 64 and rejected a deliberately altered sample for each position. It also matched 32 cockpit captures, including the Mustang at 280° and 337°. The Fw 190’s three lights below the main dials are labelled FLP, BRK and GRS from left to right.

For version 4 I repeated the gear, flap and brake checks and put each aircraft into a bank. The six runs lasted 3,699 frames apiece. All 22,194 source VGA hashes agreed with the previous renderer. Each cockpit was visible from frame 2,508 to 3,699. All 7,152 of those frames had the full complement of hands and an attitude display. The Mustang held its last bank reading for 15 frames in total and the Fw 190 for 30.

I also filled the output buffer with a test colour and replayed every fourth cockpit frame through Photo and Redrawn. I checked the instrument openings immediately after the panel art went on, before any needles or lettering. No test colour remained in any of the 3,576 panels. All ammunition and countermeasure strips in these samples were readable. This checks the panel texture itself. It doesn’t test every viewing angle or a physical headset.

## What happened at Mach 1

The hills gave away the problem with the little gauge above the MiG-21’s panel. A sliver of the passing landscape came along for the ride on the edge of the gauge. The housing was picking up a strip of the DOS page outside the edge of the artwork. In version 5 the upper panel texture has a solid backing and the housing sits inside the painted edge.

The brief switch back to the old cockpit took a bit more finding. At 753 mph in our MiG-21 flight the whole DOS picture jumped up by one scanline. The lettering moved with it. We were looking for the panel in its usual place and missed it nine times between frames 3,168 and 3,191. Flight Deck now checks the panel against the artwork up to two rows either side of its usual position. It lines up a copy before reading the dials and lettering. Press F12 and you can still see the original shake.

There’s another trap outside the aircraft. Watch the throttle percentage as you light the afterburner. The letters in front of it change from `THR` to `AFT`. We’d been using `THR` to help recognise an outside view. That could lose the whole 3D scene before you’d even reached the sound barrier. The new check accepts both labels and looks for two complete readings out of zoom, power and vertical speed at the foot of the screen.

We replayed two 4,650-frame MiG-21 flights. The first kept the cockpit from frame 2,506 through 4,650, including all nine frames we’d missed. The second kept the exterior view from frame 2,607 to the end. All 9,300 source VGA frame hashes matched the previous build. A pair of 3,800-frame Phantom runs also held their views, including a switch out of afterburner and back in. These checks used the English DOS copy and the test flights described here.
