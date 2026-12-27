# Six aircraft, one test flight

> These notes describe Flight Deck 1.0. For the new rendering passes and options see [BUILD.md](BUILD.md).

I ran the same Create Mission sequence for all six flyable aircraft. The player started at 2,500 feet against a B-17. I checked the aircraft name on the briefing screen, then the cockpit and gunsight at display frame 2,550. Shift+F9 switched to the orbiting view. I checked the aircraft profile and on-screen readouts at frame 2,700 and used Shift+F1 for the rear view at frame 3,150. The test captured the 320 × 200 VGA page, the 1280 × 800 drawing surface and the final 1024 × 768 display.

These are counts of solid polygon draws in the matched model at the specified frame. They exclude the propeller pattern and line records. Some faces overlap or extend beyond the edge of the screen.

| Aircraft | Cockpit, 2,550 | Orbit, 2,700 | Rear view, 3,150 | Frames with a matched model through 3,150 |
|---|---:|---:|---:|---:|
| P-51 | 0 | 28 | 30 | 542 |
| Fw 190 | 0 | 33 | 43 | 543 |
| F-86 | 0 | 36 | 37 | 544 |
| MiG-15 | 0 | 23 | 24 | 544 |
| F-4 | 0 | 22 | 28 | 542 |
| MiG-21 | 0 | 23 | 27 | 544 |

The first matched model arrived between frames 2,607 and 2,609, depending on the aircraft. All six stayed matched through frame 3,150. The cockpit counts are deliberately zero. The flight instruments, text, terrain and distant B-17 were still drawn by the original program.

The F-4 turned up a lovely little snag. During a very close orbit, the game's perspective division put one vertex at X = 12,442 on a 320-pixel screen. Our first check treated anything beyond ±4,096 as suspect and fell back to the scaled original image for 59 frames. Accepting coordinates out to ±16,384 brought all 59 back. The renderer still clips the result to the screen.

I repeated the F-4 flight to catch frame 2,646, where the tail almost fills the screen. The outline and both exhausts followed the original image, and the speed and altitude readouts remained visible across the tail. There are still occasional small flecks where a fine edge meets the scaled background.

All 18,900 hashes of the underlying VGA pages matched the previous build, frame for frame, across the six runs. This checks the effect of the renderer change in these particular flights. It doesn't establish timing on every PC or every possible manoeuvre.

## Tested build

The six runs used a fixed DOS clock, the normal CPU core and a fixed setting of 12,000 cycles. Frame numbers describe this replay.

| File | SHA-256 |
|---|---|
| Sortie.exe | `3eedf529411070d1df3fc07b4c8d2fb8b049a01ed68ac9e6f841dec6909ade83` |
| vector.h | `0d792169ad992b726af6a0ca2ed696eee3705d8d959b44b773ce1859407a2edf` |
