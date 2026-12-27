# Rebuilding DOSBox-core for Air Combat on Windows

The DOSBox Team and the libretro DOSBox-core contributors wrote the emulator. The source snapshot in this folder comes from [commit d38fcb5](https://github.com/libretro/dosbox-core/tree/d38fcb5013e4dca8d119a9786279cf41465757f2). The build uses the UCRT64 settings from Flight Deck. See COPYING.txt for the GNU GPL v2 terms, the upstream source for each file's licence and Notices for the runtime libraries. `Graphics.patch`, `Sound.patch` and the build script are GPL-2.0-or-later.

## Build the DLL

1. Install Git for Windows and the MSYS2 UCRT64 toolchain. Packages.txt lists the MSYS2 package versions and SHA-256 checksums recorded for the toolchain and libraries. From the MSYS2 UCRT64 shell, these are the main build dependencies.

    ~~~sh
    pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,make,binutils,dlfcn,sdl12-compat,sdl-net,sdl2-compat,sdl3,munt-mt32emu,mpg123,opus,opusfile,libogg,libvorbis,zlib}
    ~~~

2. Open PowerShell in this folder. Pick a fresh directory outside any Git checkout. Change the UCRT64 path if you installed MSYS2 elsewhere.

    ~~~powershell
    .\Build-Core.ps1 -BuildDir "$env:TEMP\AirCombat-core" -Ucrt64 C:\msys64\ucrt64
    ~~~

3. The script verifies and expands the snapshot, applies `Graphics.patch` to the normal CPU interpreter and `Sound.patch` to the mixer and Sound Blaster, builds with `local.mk` and checks the exported functions. It leaves test.dll and compile.log in the build directory. The host links to the internal name test.dll. Use that name beside the host executable in your private build. The included libretro.h comes from source/libretro/deps/common/include.

4. Keep the engine's matching UCRT64 runtime libraries with the executable. Runtime.sha256 lists the reference DLLs for this build. If you change library versions, copy the corresponding dependencies from your UCRT64 bin folder. Include SDL.dll, SDL2.dll and SDL3.dll, as the compatibility layers load libraries at runtime. Rebuild the frontend and refresh any package manifests before testing a modified kit.

## Check the original rendering path

For a control build, add `-Vanilla` to the command and choose a second empty location. Both patches are omitted. Use a separate libretro frontend that depends only on upstream exports. The 6.0 host requires the sound exports even with the rendering defines removed. Keep the matching patched `test.dll` next to the release host, including when selecting Original VGA.

The aircraft observer checks four real-mode instruction offsets. At 0xb132 and 0xb286 it checks for a far call. At 0xe266 and 0xe0ec it checks for a particular function epilogue. The callback receives read-only pointers into conventional RAM and the current 256-colour XRGB8888 lookup table, with CS, IP and DS. It runs on the emulator thread. Register it while emulation is idle. Copy any data needed after the callback returns. The frontend checks the game-specific signatures and model records before drawing.

## Watching terrain and instrument drawing

Two additional observers share the same interpreter. The host selects their instruction offsets after loading the game. The patch checks a byte table indexed by IP before each instruction. It looks up the register values only when a registered observer needs them. Aircraft, terrain and instruments can all observe the same instruction.

~~~cpp
using RenderFn = void (*)(const uint8_t* ram, const uint16_t* registers,
                          const uint32_t* palette);
extern "C" void retro_yterrain_watch(const uint16_t* ips, unsigned count);
extern "C" void retro_yterrain_set(RenderFn callback);
extern "C" void retro_yinstruments_watch(const uint16_t* ips, unsigned count);
extern "C" void retro_yinstruments_set(RenderFn callback);
~~~

Use the matching watch and set functions while the emulator is idle. Each watch call replaces only its own list. Passing an empty list clears that observer’s sites. The lists initially contain no offsets. Passing a null callback to set removes the listener. The frontend keeps the instruction lists with the code that interprets each game structure.

The callbacks run before the guest instruction executes. Register slots 0 through 12 hold CS, IP, DS, ES, SS, SP, AX, BX, CX, DX, SI, DI and BP in that order. Slot 13 is reserved and zero. The palette contains 256 XRGB8888 colours. Treat every pointer as read-only and valid only during the call. The interpreter supplies real-mode instructions in conventional RAM below 0xa0000. Other modules can use the same offsets, so validate the segment, signature and bounds of each access before copying data. Render on the host after retro_run returns.

## Observing Sound Blaster playback and setting levels

`Sound.patch` adds two exports used by the host’s [sound bank](../Sound%20bank.md). The supplied release DLL already contains them.

~~~cpp
using FlightSample = void (*)(const unsigned char* start, unsigned size, unsigned frequency);
extern "C" void retro_flight_sample(FlightSample listener);
extern "C" void retro_flight_gain(unsigned bus, int percent);
~~~

Register the listener on the emulator thread. A null listener removes it. At the beginning of an 8-bit mono Sound Blaster DMA block the listener receives the address of the opening samples, the DMA count in bytes and the frequency. The core checks that the first 64 bytes fit in conventional memory. Use the pointer only during the call and treat it as read-only. The host uses the opening bytes to match a recording in the player’s `4A.LIB`.

The gain control accepts 0 to 100 per cent. Bus 0 is the Sound Blaster digital channel, 1 is FM and 2 is the PC speaker. Each gain starts at 100. The host adjusts the mixer on the emulator thread and restores the levels when the bank closes. Keep the bank off and remove custom WAVs from the test profile for a baseline audio comparison.

## Comparing replays

The observer and mixer patches leave DOS memory, registers, emulated cycle accounting and guest instructions alone. The CPU still executes the original graphics routines. If no known model matches, the frontend can continue using the VGA frame. A dynamic recompiler bypasses these interpreter checks, so use core=normal in the DOSBox configuration.

For a repeatable comparison use the same mount directory, starting files, DOS clock, fixed cycle count and frame-indexed input in both runs. The emulator prints the mount directory during startup, so even a different path changes the first few screen hashes. Compare the source VGA frame before any display scaling. An exact match on one replay gives evidence for that sequence of inputs and settings. It does not cover every aircraft, scenario or hardware timing.
