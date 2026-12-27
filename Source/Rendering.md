# How Air Combat draws a Mustang

> These notes describe Flight Deck 1.0. For the new rendering passes and options see [BUILD.md](BUILD.md).

One of the best little tricks in this copy is a stretch of zeroes in the middle of the graphics code. The aircraft renderer keeps calling the start of it. The reason becomes clear when the game sets up the camera. **It writes a small projection routine of its own, tailored to the current zoom.**

## The trick with the zoom

At image offset `19524h` the game checks the new zoom against the last one it used. If they match, it returns. Otherwise, it copies three blocks of instructions into the empty space at `19366h`. In between them it inserts the instructions to scale each axis before dividing by depth.

With a small shift count the game emits repeated shift and rotate pairs. For larger counts it shuffles three bytes between registers, then shifts the result a little either way. That lets it do most of the work of a shift by eight in three instructions. The low byte survives the shuffle, so the shortcut can give a slightly different result from an exact multiply. A separate path at `196A6h` uses both halves of each coordinate.

I ran the setup routine on its own in a 16-bit emulator and measured what it wrote.

| Shift count | Generated code size |
|---:|---:|
| 5 | 92 bytes |
| 6 | 80 bytes |
| 7 | 72 bytes |
| 8 | 64 bytes |
| 9 | 72 bytes |
| 10 | 80 bytes |

Those are controlled test inputs. They don't imply that every count appears in the cockpit controls.

There's another shortcut at `1A71Ah`. The game marks projected vertices as unknown by writing `7FFEh` into each screen X field. It can clear twenty of them in one run through a block of store instructions. If it only needs a handful, a table lets it jump straight into the tail of that block. When two faces share a vertex, the first one pays for the perspective division and the second can pick up the answer.

## Where Flight Deck gets the geometry

These offsets refer to the expanded load image, with the first byte of the DOS load module at zero. They are specific to the copy tested. The renderer's code segment starts at image offset `101D0h` and its data segment at `3BD60h`. Both move when DOS loads the program.

| Image offset | Render CS offset | What happens |
|---|---|---|
| `1A8A8h` | `A6D8h` | Walk the model's binary draw-order tree. A face test decides which branch goes first. |
| `1A8FEh` | `A72Eh` | Dispatch a visible primitive. DS:DI points to its record. BX is twice the type number. |
| `1A896h` | `A6C6h` | Dispatch a primitive from an already prepared list. |
| `1B302h` | `B132h` | Call the polygon filler after clipping and projection. |
| `1B456h` | `B286h` | Call the line drawer with two screen endpoints. |
| `1E436h`, `1E2BCh` | `E266h`, `E0ECh` | Return from drawing a model by either route. |

Flight Deck observes the final four call and return sites. It reads the polygon point count at DS:`0C7Ah` and signed 16-bit X and Y pairs starting at DS:`0A50h`. The word at DS:`0C78h` points to the primitive. For a line the endpoints start at DS:`0C7Ch` and the pointer is at DS:`0C9Eh`. Byte 3 of the record is the live colour index. Byte 4 controls the fill pattern. Reading the colour from a static model gives the wrong answer once the game has adjusted its shading.

Each transformed vertex occupies 16 bytes. The base pointer lives at DS:`06A4h`. Three signed 32-bit camera coordinates occupy the first twelve bytes. Two cached screen coordinates follow. Where the camera coordinates project to within about a pixel of the game's own answer, Flight Deck can use the extra fractional detail. Otherwise it uses the game's screen coordinates.

## What the comparison shows

In a 4,250-frame Mustang test, the first usable batch of aircraft geometry arrived on frame 2,608. The matching VGA page appeared on frame 2,609. That one-frame difference is why Flight Deck keeps a short history and compares the aircraft's position and colours with the visible page. The run produced 591 model batches. Across 1,270 display frames Flight Deck could redraw solid aircraft faces. One model batch can stay on screen for several frames.

For a matched model, the renderer samples four positions per output pixel on a 1280 × 800 surface before the final 4:3 display correction. It keeps the original draw order. The chequered propeller, lines, shadows, terrain, instruments and menus use the normal image scaler. Colour matching around silhouettes is an estimate. An occasional seam can show, particularly where very thin faces meet. A small, obscured or unrecognised aircraft can stay entirely on the scaler.

The DOS program continues to run its own flight model and draw its own VGA page in both views. No observer writes to the game's memory. The aircraft tables cover the three detail levels found for each of the seven aircraft in this copy. I checked all seven in isolation with a synthetic camera. The replay quoted here used the P-51. The accompanying aircraft checks cover all six flyable types in the game.

