# Flight Deck for Chuck Yeager’s Air Combat 7.6.0

The Windows x64 launcher runs the original DOS program in DOSBox-core. The original game supplies the flight model, missions, scoring, damage and timing. A new profile starts in the 3D cockpit with Hangar 47, the studio and the projector. The launcher also offers separate VGA, Upscaled, Redrawn and Photo cockpit sessions.

You’ll need your own English DOS copy. `Disks.txt` lists the seven supported files, their sizes and SHA-256 hashes. The launcher can import them from a ZIP or from the directory containing `YEAGER.EXE`. It keeps the original aircraft question. Both the installed and portable launchers use `%LOCALAPPDATA%\Air Combat - Flight Deck` for game files, saves and settings. The supplied Startup quiz PDF transcribes the questions and answers from this edition. The packages omit the DOS program and libraries, replay scripts, captures and private profiles.

## New flight passes

See [Traffic](Traffic.md) for the animated stores and ground projection. The two new aircraft headers `heritage.h` and `airpage.h` cover the inspection models and the rotating aircraft data page, respectively. `bailout.h` tracks the active pilot. `silk.h` builds the harness, suspended body and canopy. With `--verify` and `--trace`, check `startup.csv`, `rails.csv`, `shadows.csv` and `descent.csv` in the test directory. Each appears only when its feature runs. In `pilot.csv` view 4 identifies the pilot under the parachute and during the jump.

## Historic campaign

Press C at the Hangar 47 board to enrol. The classic CAMPAIGN command line resets the DOS mission table at launch, so the host selects the historic activity and loads a separate 50-byte journal when you choose this entry. See [Briefing](Briefing.md). There is no campaign setting in the launcher. The release does not include the private simulated mission tests.

## What the host draws

The launcher selects the modern route with `--style 4 --hangar`. This keeps the 3D presentation active from the title screen to the end of the session. In flight F11 hides or shows target labels. F12 has no role on this route. To test the earlier comparison controls, launch with a flat style. F12 then switches between the original VGA frame and the enhanced picture. F11 cycles the enhanced styles. The game keeps running during a comparison.

| Host setting | Presentation |
|---|---|
| `--classic` | Start with original VGA |
| `--style 1` | Apply the Scale2x rules twice |
| `--style 2` | Use the redrawn cockpit and additional rendering passes |
| `--style 3` | Use the photographic cockpit artwork with the same live instruments |
| `--style 4` | Select the six live 3D cockpits. Add `--hangar` for the launcher’s modern presentation. |
| `--hangar` | Use the title picture, board, studio and projector with style 4. Aircraft geometry and long-range scenery are enabled automatically. |
| `--tour` | Alternate hangar switch for testing with style 4 |
| `--short-range` | Use the earlier terrain pass in flat views |
| `--skip-quiz` | The launcher supplies this unless **Show startup quiz** is ticked. The host reads the question directly, enters the reference answer via the keyboard and queues any skip request until the titles. The hangar advances automatically after a short pause with this flag. Run the host without this flag to answer by hand. |
| `--no-labels` | Start 3D flights with **Target labels** off. New launcher profiles leave them on. |
| `--native-audio` | Enable the optional aircraft sound bank. It starts off in a fresh profile. |
| `--speech 100 --effects 85` | Set speech and aircraft bank levels from 0 to 100. |
| `--mix-trace` | Write audio event names and ticks to `Sound.csv` in the test profile. |
| `--record-pcm` | With `--verify`, save the mixed stereo stream to `Sound.s16` in the test profile. |
| `--hz 120` | Set the desktop target to 60, 90 or 120 Hz. The default is 120. OpenXR can request 90 or 120 Hz when supported. |
| `--compat` | Use the synchronous SDL desktop path for diagnosis |
| `--xr` | Request experimental OpenXR for the hangar and 3D cockpit |
| `--stereo` | Show a diagnostic side-by-side pair with a 64 mm baseline |

The enhanced drawing surface is 1280 × 800 for the 320 × 200 game. Flight Deck presents the result at the selected 4∶3 size, such as 1024 × 768. With styles 2–4, `--geometry` enables aircraft redraw in exterior views. The long-range cockpit renderer includes its own aircraft. Use `--livery` for optional paint.

[World.md](World.md) and [Traffic.md](Traffic.md) explain how the host obtains the map and live aircraft before clipping. [Mustang.md](Mustang.md) covers the cabin. [XR.md](XR.md) covers head tracking, the tests with simulated equipment and the checks still needed on hardware. The 3D desktop pass uses Direct3D 11 and reversed depth with a 32-bit floating point buffer and up to 4× MSAA. The eye renderer uses the headset’s projection for both the cabin and the outside world, with up to 4× MSAA. Desktop zoom changes the outside lens while keeping the cockpit scale fixed. If 3D initialisation fails, check `Graphics.log` beside the game folder. A separate session in Original VGA is useful for diagnosis. OpenXR has been exercised with simulated devices and software rendering. Physical headset, controller and refresh testing is still outstanding.

The detailed map ends where the supplied records run out. The ground shader adds subtle colour variation between features and blends towards haze in the distance. It adds no collision surfaces. The P-51’s pink tracer marks use the angles seen in the original VGA view inside the forward windscreen. Their stereo depth is an estimate of 150 metres. The active object list supplies the jet missiles, smoke and bullet segments. Smoke opacity and exhaust glow are approximations. Some effects and messages have no 3D representation. Launch a separate VGA session to check them.

The replacement layers depend on the tested DOS build, the normal CPU interpreter, valid drawing data and a recognised view. Parts of a panel, distant aircraft, text or scenery can retain their VGA appearance. In the modern hangar route an unrecognised menu can leave the last recognised page visible briefly, then a blank screen. The gallery shows static instrument faces. The moving needles and attitude instruments require a live flight. The photographic panels are interpretations of the DOS layouts.

See [Rendering.md](Rendering.md) and [Aircraft.md](Aircraft.md) for the earlier aircraft work, [Terrain.md](Terrain.md) for ground rendering, [Instruments.md](Instruments.md) for the 57 moving hands and horizon instruments, and [Livery.md](Livery.md) for paint layouts. The measurements in those notes describe the development builds and test flights identified there.

The launcher passes `--record` to the flight host. The last 4,096 valid Mustang instrument updates are kept in memory. On exit the host saves `P-51 instruments.csv` beside the Game folder when there are at least two samples. The profile copy of the 3D study embeds a validated table of angles when opened via the launcher. This viewer uses the bundled Three.js r160 and its MIT licence. It is separate from the DOS simulation.

## Title, hangar, studio and projector

`station.h` recognises the activity screen by its borders, dividers and highlighted row. `apron.h` builds the room. `departure.h` presents the title still from `Art\Hangar\title.png`, the operations board and the projection screen. `briefing.h` reads glyphs and menu states from the tested English edition and draws the recognised text and controls with GDI. The aircraft question still comes from the DOS game and needs the normal answer. Allow for an incomplete page or an unrecognised dialogue, particularly on routes outside the recorded checks.

At the board, press 3 for Test flight or 6 for Inspect aircraft. `studio.h` uses the [display models](Showplanes.md). Test flight offers the six flyable types. Inspection adds the Bell X-1 and twelve more aircraft. Left and right select an aircraft, Home restores the view, and Esc returns to the board. The host selects the DOS test flight row and checks the aircraft card before confirming a launch. For the other activities it sends arrow keys and Enter as the original menu acknowledges the selection. Press 7 for the title still or 8 to exit. There’s no automatic X-1 scene.

Both in-flight playback and Review Film use a 256 × 127 viewport at (32, 8). `film.h` checks the viewport record and reads the mode from the red VIEW MODE legend. Only the forward film camera can supply a passenger view. The sky and traffic come from playback. The panel uses unpowered gallery faces and the flight controls are inactive. A paused film can keep a valid camera long after the last update. The recorder desk in `projector.h` displays elapsed time, progress and camera selection. It sends the corresponding original transport and file commands. Tab toggles the forward passenger camera. In other views the projection can still depend on the original film viewport.

To check the route, open a saved film through the hangar, start playback with Right, then try F3, Shift + F9 and F1. Press Tab to enter the seat, look around, and press Tab again to check the projection and controls. Also check the original file dialogue and F9 box view remain usable.

## Crashes and fades

The game emits target text and symbols in separate passes. `flighttext.h` exchanges a complete list at the end of a draw. `combatdrawing.h` uses the original object handles for the selected box and missile seeker. Their positions can differ. The drawing code and the aircraft share the same interpolation. When no match is available, the original projection is the fallback. The edge cue is relative to the view. The shader masks the collimated aim point and bars to the actual glass on each model. Peripheral figures are on a separate head-relative display. The ammunition reader follows the original weapon index, count and live rounds for up to three banks. It uses the type table for the names. Each displayed count must agree with the selected weapon text before the HUD can add the other banks. The game supplies the hit percentage. The trace keeps reading the inventory when the pilot hides Flight Info.

The reconstructed windscreen fractures still use the `BULLETM.MSK` silhouette in `combatsight.h`. Partial bullet marks may be missed.

`chart.h` projects the game's terrain records onto F9. `assistance.h` builds the four Help windows for the same stereo compositor. The Target preview uses a range match and can choose a neighbouring track. `wingwake.h` follows wing tips and load, using estimated curvature for opponents. The eject handle in `interact.h` sends the original Shift + E command after a deliberate pull. See [the audit](../Controls%20and%20audit.html) and [flight checks](Flight%20checks.md) for test details.

`fragments.h` compares successive aircraft samples. Damage at DS:F1CC rises for the player. The AI aircraft records we observed lost points at byte +28. A change in those readings can release metal chips from that aircraft. The initial motion follows the measured displacement between updates. For damage below 60, each burst starts with 66 fragments and 38 tapered embers. For heavier damage those counts rise to 100 and 59. Up to 12 recent bursts occupy fixed slots. Fragments expire within 34 observed world updates and sparks cool sooner. Sustained flames need a fresh smoke object within nine metres of a recently damaged or already burning aircraft. Up to eight such trails can be drawn per update. Each trail fades if the game stops emitting smoke nearby. Damage and smoke proximity are evidence for a fire, so the location and intensity can be wrong. The shapes, release points, tumble, drag and fall are cosmetic estimates. A missing sample or a disappearing aircraft can hide a hit. Explosions use the original object positions independently, so flak alone leaves the aircraft intact.

`impact.h` samples the same main world call at offset `498C` as the scenery pass. It checks the player object and active list for a matching crater or explosion at the aircraft’s east and north coordinates. `traffic.h` reads `CRATER.PNT` from the local archive and draws the game’s own smoke. The original `EXPLOSIO.PNT` contains one point. Flight Deck places a short burst of flame, smoke, 132 embers and 82 metal fragments around the active explosion. The plume follows the original 35-update limit. It has no effect on damage or collision detection.

When white and the three primary VGA ramps dim together, the observer retains the undimmed model colours. The renderer applies the observed fade once to the world, panel and overlays. The last clear panel can be held while the palette changes. A short black interval can outlast the last world update. A newly visible results page releases the impact view. Check both the last dark frames and the first debrief page. Other kinds of damage, palette effects and uncommon views still need testing.

## Display, controls and audio

`monitor.inc` owns the D3D11 window and reads the latest complete scene from a single shared slot. It uses a two-buffer DXGI flip chain with maximum frame latency set to one. The desktop target controls the time between submissions. Windows, GPU load and the display determine how many reach the screen. `motion.inc` interpolates the outside camera from its last displayed position towards the latest measured position. The interval adapts to the cadence of changes in the game. Duplicate positions leave the interpolation alone. The vertex shader also interpolates the centres of aircraft, missiles and bullets between matched samples. Model and object slot identify the track. The latest game tick supplies attitude and animation. A gap holds the last known position, and a large jump resets the interpolation. This adds a small visual delay. The flight model, panel readings and switches still change on game updates. With a repeated VGA frame and unchanged unrounded gauge sample, the renderer can reuse the panel and HUD textures. During audio recovery the host can also hold the dials for an extra frame. The desktop still submits fresh camera, control and world data. The two render threads share immutable images. When both release one of the 1280 × 800 buffers, a small pool can keep it for the next update. The eight spare slots have a combined capacity of about 31 MiB. The headset runs its own wait and pose cycle.

`interact.h` maps the mouse and controller rays to the controls in `fleet.h`. The G, F and B switches share commands with their larger handles. Keyboard taps and joystick axes go through the emulated input path. The pedal command shares the roll axis. The DOS program supplies the gear, brake, flap and throttle readings. The animated angles are estimates.

`audio.h` feeds the SDL callback from a single-producer, single-consumer stereo buffer. The normal initial fill is 90 ms or four device blocks, whichever is longer. A small pacing adjustment limited to 0.5% compensates for differences between the device and host clocks. Below the initial fill by one block, the host can also cut its wait. It may defer alternate scene updates below two thirds of the fill, or three out of four below three blocks. The desktop renderer can keep drawing the last complete scene meanwhile. In the active native 3D seat the host keeps submitting fresh camera readings even when the audio queue is low. If the queue runs dry, the device fades out and refills before fading in again. Close normally to finish `Flight timing.log` in the profile folder. See the [flight checks](Flight%20checks.md) for measurements and test limits.

### Optional native sound

`soundbank.h` runs on the emulation thread. The callback still receives finished stereo frames. By default the game plays its own sounds. Choose **Display and sound → Sound bank** for Original DOS, Flight Deck or Gravis UltraSound playback. The bank has separate speech and effects levels, **Open sound folder** and **File names**. A matching speech WAV can substitute for one line in Original DOS mode. The core calls `retro_flight_sample`’s registered listener as an 8-bit mono Sound Blaster transfer begins. The host compares the opening bytes with the samples in `4A.LIB`. It converts accepted recordings to mono floating point at the device rate. Stereo input is downmixed.

`synth.h` prepares finite gun, missile, gear, flap and crash effects and generates the prop and jet engine sounds as the throttle changes. A recognised engine or effect WAV in the profile’s `Sounds` folder activates the aircraft bank for that flight, even without `--native-audio`. Synthesis supplies the remaining aircraft sounds. The host infers some events from the active object counts and switch states. In a dogfight those records can include other aircraft’s weapons. Timing, attribution and timbre are approximate. See the [sound bank guide](Sound%20bank.md) for file names and formats.

`DOSBox/Sound.patch` exports `retro_flight_sample` for the listener and `retro_flight_gain` for the emulated Sound Blaster, FM and speaker mixer channels. It works alongside `Graphics.patch`. The release `Engine\test.dll` includes both patches. For a baseline run, leave the sound folder empty, use default gain settings and omit native audio. `--parity` hashes the audio supplied by the core before the host adds its own effects. Core channel gains can still change that signal. Use a separate test profile for recordings and compare the mixed output separately.

## Build on Windows x64

Start with a working copy of the unpacked portable folder. Open PowerShell at the folder containing `Flight Deck.exe`, `Engine`, `Art` and `Source`. Use the .NET Framework 4.8 compiler and WPF assemblies, plus MSYS2 UCRT64 GCC, binutils and SDL2 compatibility headers and libraries.

1. Keep the supplied `Engine\test.dll` or rebuild it by following [DOSBox/BUILD.md](DOSBox/BUILD.md). The supplied `Build-Core.ps1` applies both `Graphics.patch` and `Sound.patch`. The host needs the aircraft, terrain and instrument observers and both sound exports. Copy the rebuilt `test.dll` into `Engine` and keep the matching runtime libraries there, including `SDL.dll`, `SDL2.dll` and `SDL3.dll`. The compatibility layers load some libraries dynamically.

2. Compile the host and launcher. Adjust the toolchain path to suit your installation.

~~~powershell
$ucrt = 'C:\msys64\ucrt64'
& .\Source\Build.ps1 -Toolchain $ucrt
~~~

`Build.ps1` runs `windres.exe` for the flight icon and manifest, then compiles `AirCombat.cpp`, `formation_net.cpp`, `Art.cpp`, `visor.cpp` and `headset.cpp` as GNU C++17. The release defines `VECTOR_PASS`, `NEW_GROUND`, `NEW_GAUGES`, `NEW_SKIN`, `NEW_ATTITUDE`, `NEW_LETTERS` and `WORLD3`. It links the patched core, SDL2, Windows Imaging Component, Direct3D 11, DXGI, D3DCompiler 47, the x64 OpenXR loader, OLE and GDI into `Engine\Sortie.exe`. The WPF build compiles `Deck.cs` and `Library.cs`, embedding the XAML, Sabre illustration and disk inventory. Pass `-OnlyLauncher` to rebuild just the WPF application.

3. Keep the supplied `Art\Hangar`, `Art\Photo`, `Art\Redraw`, `Art\Materials` and `Art\Skins` folders. The build uses the finished PNGs. It doesn’t run the artwork tools. During normal play Flight Deck checks the corresponding subfolders of `%LOCALAPPDATA%\Air Combat - Flight Deck\ArtOverrides` before the bundled art. Check that profile for overrides if two builds look different.

## Check the launcher and controller

Choose a fresh folder outside the release. The launcher check uses it as a profile and writes files there. It needs the recognised ZIP at `%USERPROFILE%\Downloads\Chuck-Yeagers-Air-Combat_DOS_EN.zip` or an already prepared test profile with the seven files in `Game`. Keep this separate from your usual save directory.

~~~powershell
$testProfile = Join-Path (Split-Path $PWD.Path -Parent) ('CheckProfile-' + [guid]::NewGuid().ToString('N'))
& '.\Flight Deck.exe' --check $testProfile | Out-Host
if ($LASTEXITCODE) { throw 'Launcher check failed.' }
~~~

The check verifies the quiz button and PDF header, captures the launcher, display options, sound bank, comparison, photographic gallery and controller views, requests seven gallery entries and runs a 170-frame boot check with dummy SDL audio and video. It won’t reach a mission in that time.

For the separate SDL controller check, compile the fixture outside the release and make sure the UCRT64 runtime is on the path.

~~~powershell
$env:Path = "$PWD\Engine;$ucrt\bin;$env:Path"
g++.exe -std=gnu++17 -O2 -fno-use-linker-plugin -ISource Source/controls_test.cpp -lSDL2 -o ../controls_test.exe
if ($LASTEXITCODE) { throw 'Controller fixture compilation failed.' }
& ..\controls_test.exe
if ($LASTEXITCODE) { throw 'Controller check failed.' }
~~~

The fixture uses virtual devices. A live check with physical controls should include a centre hold, a full diagonal, the two buttons and a disconnect. Air Combat tries the second stick first when it sees both gameports. The host mirrors the selected controller to both. In flight, press Esc and choose **System → Joystick** to run the original calibration.

## Package the release

Use a clean distribution folder with `Flight Deck.exe`, `Engine`, `Art`, `Source`, `Startup quiz.pdf` and the supplied HTML guides at its root. Leave out test profiles, captures, game files and previous installers. Create the ZIP and installer alongside the folder. Choose new output filenames if they already exist.

~~~powershell
Add-Type -AssemblyName System.IO.Compression.FileSystem
$parent = Split-Path $PWD.Path -Parent
$zip = Join-Path $parent 'Air Combat - Flight Deck 7.6 Portable.zip'
$setup = Join-Path $parent 'Air Combat - Flight Deck 7.6 Setup.exe'
[IO.Compression.ZipFile]::CreateFromDirectory($PWD.Path, $zip)
& .\Source\BuildSetup.ps1 -Payload $zip -Output $setup -Version 7.6.0 -Check
~~~

The setup builder rejects the known DOS filenames, generates a file inventory and embeds the portable ZIP with a small removal helper. The `-Check` runner creates temporary shortcuts in a sandbox, simulates registration, forces a failure, checks rollback, then verifies an update and removal. It leaves the real Start menu, desktop and Windows Installed apps registration alone. A regular install goes into `%LOCALAPPDATA%\Programs\Air Combat - Flight Deck`. Removal leaves your game, saved flights and settings in the separate profile.

## Compare a repeatable flight

Use a disposable test profile with its own `Game` folder, original game files and `AIR.conf`. From the portable root, save the absolute path to the host before changing into the test game directory.

~~~powershell
$hostExe = Join-Path $PWD.Path 'Engine\Sortie.exe'
Push-Location -LiteralPath (Join-Path $testProfile 'Game')
try {
    & $hostExe --verify 4250 --style 4 --hangar --geometry --livery --parity --shots 225 --output --width 1024 | Out-Host
    if ($LASTEXITCODE) { throw 'Flight check failed.' }
} finally {
    Pop-Location
}
~~~

The hidden test driver runs for the requested frame count without display pacing. It writes `flight.csv` and periodic bitmaps of the original VGA frame and drawing surface. `--output` adds the aspect-corrected image. The log includes the active style, recognised aircraft panel, instrument count and attitude redraw flag. `--parity` adds a cumulative PCM checksum, a count of nonzero channel samples and a checksum of guest RAM from `0x10000` through `0x9FFFF`. This mode is for comparing runs. Its elapsed time won’t tell you the normal frame rate.

A private `keys.txt` in the game directory can supply three integers per line giving the frame number starting at 1, the libretro key number, and 1 for press or 0 for release. Tab is 9, F11 is 292 and F12 is 293. Tab and the function keys pass through the SDL event handler. In 3D flight F11 changes label visibility. F12 has no effect. For a guest state comparison with an unassisted run, use `--no-labels`, omit `--skip-quiz` and leave F11 alone so that the guest sees the same key events. While the 3D seat is active F1 to F6 move the pilot’s view. Use the same input route in both runs when comparing guest state. Without an input script the game will still wait for the usual answers and menu choices. Regular flights use the ordinary DOS clock.

For comparisons keep the starting files, emulated time, mount path, cycle settings and game input identical. Save the first log outside the test directory before the next run. For an upstream comparison use `-Vanilla` with a separate libretro control host that has no Flight Deck observer or sound gain dependencies. Keep the control DLL with its matching host. The 6.4 release host needs both patch sets even when launched in VGA.

With a timed hidden verification run, add `--compare-pixels` to sample the composited window just before Present. A five-slot readback queue compares neighbouring frames byte for byte. The comparison resets when a read misses, the display resizes or the game leaves 3D. The final queued pictures are excluded. Leave this off for clean timing measurements. For private stills use `--shots N --from-frame M --output --display-only` in an unpaced run.

An optional private `views.txt` can drive the 3D head pose in verification mode. Each row contains the frame, yaw in degrees to the right, pitch in degrees up, then right, up and forward displacement in metres. Normal play ignores this file. Verification mode does not start OpenXR. The `view3` column records 0 for the earlier presentation, 1 for a long-range flat view, 2 for the virtual seat and 3 for the title, hangar, studio or projector. `land3` and `air3` count input faces and strokes, including those outside the field of view.

With `--verify`, add `--trace` to record `pilot.csv` in the disposable game directory. It reports camera, inputs, switches, queue depth, weapon counts and hangar selections. During flight stores.csv records the active bank, available rounds and the original and enhanced text. In Historic campaign, campaign.csv records the controls, the Help flags, the game's result, current mark, Ace count and any save error. Add a private `pointer.txt` with one event per line in the form `frame action x y dx dy`. Use 1 for left down, −1 for left up and 0 for motion. Use the 1024 × 768 test area for an unpaced replay. For native presentation use client coordinates.

For a timed desktop replay, add `--pace-from 2440 --hz 120 --trace` and omit the periodic captures. Adjust 2440 to suit the boot script. From that point the hidden test exercises normal deadlines, D3D11 presentation and a dummy audio device. A capture can stall the GPU while the host reads back the window. The desktop timing line counts consecutive 3D submissions and flags gaps longer than 1.6 target periods. Check the mean, longest gap and approximate 99th percentile. The camera line counts changed and held camera positions, including movement drawn between successive game updates. A high presentation rate alone doesn’t establish that the view moved on every frame. The log cannot measure what the monitor scanned out or how the sound card behaved.

## Historical verification

The following figures come from the **1.0 P-51 test**. They describe that build and flight. See the [flight checks](Flight%20checks.md) for this release.

All 4,250 frames of the earlier P-51 flight agreed on the underlying VGA checksums, cumulative PCM checksums, audio counts and guest RAM checksums. The comparison shortcut was active in that build. This included a comparison with the unmodified emulator and F12 at frames 2410, 2650, 2900, 3200, 3410, 3610, 3850 and 4140. Each of the 18 sampled 1024 × 768 outputs matched the selected independent rendering. The enhanced run redrew aircraft on 1,270 frames and the switching run on 500. There were 1,659,986 nonzero audio channel samples. The saved pair matched the last switch.

The virtual stick also changed roll and pitch inside the DOS program, delivered both button values and completed the original calibration. This didn’t establish physical controller compatibility or speaker performance. Matching one recorded flight can’t certify every scenario, host timing or vintage hardware combination.

## Source and credits

The OpenXR headers and x64 loader come from the [Khronos Group 1.1.65 SDK release](https://github.com/KhronosGroup/OpenXR-SDK-Source/releases/tag/release-1.1.65). Keep the [licence](openxr/LICENSE), headers and DLL in the distribution. The source archive for these files was `openxr_loader_windows-1.1.65.zip`, SHA-256 `859d7de35b7a968112db770b09ed8bddeed3cb16fd8ae070643a857676bea6fd`.

The startup reference uses the 204 alternating question and answer strings in the English library’s second string table. The game selects from 102 pairs. The button opens a local PDF and leaves the original question screen intact.

The flight host descends from the Flight Deck scenery host for Strike Commander. The controls use the Flight Deck steering filter in `steering.h`. The application icon and visual style come from the same project. The Sabre launcher illustration, photographic cockpit artwork and six cockpit material sheets are AI-generated. The two-pass pixel filter implements the Scale2x rules devised by Andrea Mazzoleni.

The DOS game credits Chuck Yeager and Brent Iverson. Its credits page lists Brent Iverson for programming, Ken Hurley for additional programming, Cynthia Hamilton for graphics, Mike Sanders and Dave Warhol for sound, George Sanger for music, Scott Cronce as technical director, Paul Grace as producer and Jeff Haas as lead tester. The game remains the property of its respective owners.

The Flight Deck host and launcher code are provided under GPL-2.0-or-later. See [DOSBox/COPYING.txt](DOSBox/COPYING.txt). The DOSBox team and the libretro DOSBox-core contributors wrote the emulator. The upstream snapshot, observer and sound patches, build instructions and third-party notices are in `DOSBox`. The runtime components retain their respective licences. The game, its assets and the Flight Deck artwork are separate from the GPL source.

## Checking direct clicks in 6.4.1

Use a disposable game profile and add `--verify 2200 --trace --hangar --style 4 --geometry --mix-trace --record-pcm` to the normal test arguments. Use a pointer script at the default test size or the hangar shortcut 2. The `buttons.csv` trace logs changed menu states and every held left-button sample. One click is a rising edge, three consecutive down samples and a release. Check that navKey stays zero during pointing. Match the down and up sounds to the PCM stream in the test profile. Actual timing varies with the original machine. The simulated pointer is applied around retro_run only. No preference, audio gain or flight axes are changed by the picker.

## 6.9 checks

Build.ps1 compiles the catalogue with BuildCatalog.ps1. The launcher embeds Explorer.xaml. Use --check with an empty disposable profile to import and verify the sources and produce screenshots. Run the executables from the imported Game directory. Catalog.exe --list and Sortie.exe --audio-list emit TSV. The explorer keeps its previews in a per-window temporary directory. See adlib.h for the short DOS driver client. It generates the COM file locally with verified resources from 1B.LIB, runs it in a separate DOSBox process and collects the audio output.

--gus-audio selects the software UltraSound bank in ../Gravis. See [the audio audit](sound-triggers.md). --trace adds trails.csv in flight. A non-rack motor is a live missile which has no match in the pilot's release list. Shooter IDs require a separate launch trace. See [exhaust and missile trails](Trails.md).

## 6.8 checks

1. Leave SAM launches off and confirm the Vietnam scenery is unchanged. Reopen Display and sound in 3D cockpit mode, enable SAM launches and close and reopen the launcher. Check that the option persists. Switch to Photo cockpit and check that the option is unavailable.
2. Use a Phantom in Vietnam. On approach to a site, watch for the flash from an outer rail. Press Alt + J to switch the pass off and back on. In the flight menu the Vietnam SAMs button does the same thing. Change camera during the climb and check that the smoke stays over the same ground.
3. Check the absence of new DOS shots and radar warnings. Try Korea, ejection, pause and a replay. See World.md for the DOS code trace and the conditions that control this visual effect.

## 6.7 checks

1. Choose the 3D cockpit and leave Scenery textures and Sun glare on. In a Phantom test flight, look into the sun through clear glass at normal zoom. Try Alt + G with the disc still in view. Check that the glare disappears and that the sun remains. Move the frame across the sun and check for a gradual recovery.
2. Press F9, zoom with the wheel and pan away from your aircraft. Check the arrow and press Home to centre the map again. The full chart shows your heading. Press F1, then Shift + 1. The small chart keeps your nose pointing up. Repeat with the other five aircraft.
3. Compare a low pass over an airfield, bridge and town with Scenery textures on and off. Check the markings, road crossings, bridge underside and shadows. For a moving supply truck, try the Korean Ground Attack mission dated 11-4-50. Look for the canvas and tyres as you close in.
4. High detail keeps the solid SAM shapes in Vietnam. Low uses the original line symbols. Check that changing detail or disabling the new materials has no effect on the mission.

The textures and aircraft sprites are built locally from source and the existing models. No download is needed. The 3D cockpit and the two map views own these changes. The DOS and 2D cockpit modes retain their previous rendering paths.

## 6.5 checks

Use a disposable game directory. Pass --verify and a frame count with --trace for systems.csv. It reports the active scenery switches, G effects, inventory, movie clock, zoom and exposure to the moving objects. Use --reference-grid for the ground points and --period-shadows for the older silhouette slots. The default uses 32 dynamic silhouettes. The test switches have no effect on real campaign saves if you run from a separate game directory.

The optional .F.stores companion is created beside a new film. It carries a version marker, a checksum of the DOS bytes, a bounded count, then little-endian simulation time, actor, three position coordinates and a bit mask per record. The checksum detects mix-ups between recordings. Leave the .F file intact. The player and AI are matched separately. An AI loadout reports totals, including possible reserves. Never infer a particular release rail from those counts.

## 7.0 checks

1. Start with the 3D cockpit. In Display and sound enable **Destructible buildings and bridges**. Relaunch and check the setting persists. Compare with the same flight with the option off. See [Ground damage](Ground%20damage.md) for the hook and the limits of the effect.
2. Enable tracing. Check structures.csv against the mesh struck. Follow a damaged enemy in airloss.csv. A fall in strength can shed paint and metal. A fatal hit can detach entire sections. Craters require actual ground conversion, not a camera cut. The 24 loss records and 36 debris bursts are bounded.
3. For a wing launch, select AIM9 on the F-4. Check port, starboard, inner port and inner starboard. AIM7 drops below the aircraft. Check all four K-13s on the MiG-21. Compare the starting locations and handover to DOS with rails.csv. The optional Vietnam SAM fly-by should produce a burst at burst_s in sam-effects.csv.
4. Use the local Gravis bank for the extra Chuck recordings. The recorded warnings can run with all three sound banks. The --no-chuck flag disables additional clips. Test Shift+4, the recorded speech level and the game master switch. See [the audio audit](sound-triggers.md).
5. Check both headset views. The compact readouts use a shared plane 2.5 metres out. Verify the corners remain visible on asymmetric projections, check the sight against the aircraft, then turn away and check the world target stays behind. Physical headset comfort and performance still require a live flight.

## 7.2 checks

1. Look down on the Fw 190 in a fast turn. The short streak should travel aft over the wing. A separate trail should start at each yellow tip, with a clear gap between the two effects. Roll out and check the mist clears before the old wake disperses.
2. Check both wings of the six flyable aircraft in both banks. Inspect the Phantom’s fold, the Fishbed’s pointed tips and the rounded propeller fighters. Deflect the ailerons. Check three external detail levels and a distant camera. Only the long trail should be visible at 1,500 m.
3. In the cockpit, change zoom, lean and look straight along the trailing cone. Check for spikes or a second trail in either eye. Repeat samples should leave the wake unchanged. See [Trails](Trails.md) for the geometry checks. A physical headset is still needed to judge comfort in motion.

## 7.3 checks

1. Roll a B-29 in the outside view at all three detail levels. The original mesh pairs each 18h polygon with a 10h polygon on the same vertices. The two-sided renderer keeps one winding before clipping the wreck into pieces. Watch the wing markings from above and below.
2. In a fall, interrupt observation for one sample and return to the same zero-health actor. The existing loss must keep its schedule and detached pieces. Check a fresh healthy actor in the same slot and a change of mission. Neither should inherit a previous wreck. A disappearing aircraft alone must leave no crater.
3. Check both the B-29 and B-52 on level terrain and a hillside. Check direct conversion in the original slot and a spiral ending in one of the five shared ground impacts. A direct conversion should also work after just one sample. For a spiral, the inactive actor must still hold the original model, its own slot and zero health. Its final fixed-point east and north coordinates must match an active crater created since the last tracked sample. Reject older craters and nearby misses. The trace reports a pooled event or a conversion followed by one crater event. Measure the rim after allowing for its random roughness. Both use a nominal radius of 44.4048 game metres before the rim multiplier. Their actual half-spans for cutting sections remain 82.296 and 109.728 game metres.
4. In Vietnam, follow a visual SAM past the aircraft. Its sparks should taper off, the smoke should thin and the last part of its trail should disappear within seven seconds of the burst. Watch from both ends of the trail and pause during the burst. The same simulation time should produce the same result. The option has no effect on DOS weapon slots, hits or the damage model.

## 7.4 aircraft checks

Compile `airpanels_test.cpp` with the UCRT64 compiler using `g++ -std=gnu++17 -O2 -fno-use-linker-plugin airpanels_test.cpp -o panels.exe`. Run that test executable with the game directory as the working directory. It reads your supported English disk files, checks the complete list of detail meshes and tests the join between the fixed wing and each aileron at three stick positions. It needs no headset.

1. Follow a P-47D and a Yak-9 in F8. Watch both sides through a roll and a fatal hit. The canopy can catch the light. The tail and the underside of the wings should keep their paint.
2. Check the B-29 in a spiral, the F-4 belly and the Me 110 tail. Try each detail level, then switch off paint for a second pass. Check the crosses and fin stars with and without the skin.
3. Check each of the six pilot views with both ailerons at the stops. There should be a fixed strip of wing immediately outboard of the aileron.
4. Open the Target window at low detail. An aircraft with only one two-sided polygon and a line should still get a preview when that polygon is visible.

## 7.6 shared test flights

Use the launcher’s Multiplayer button and the steps in Pilot’s notes. For automation use the usual game directory and profile. Add `--hangar --style 4 --geometry --livery` and one of the following options.

* `--formation demo` adds 32 simulated wingmen to Test Flight without opening a socket.
* `--formation host --formation-ip 127.0.0.1 --formation-port 47547` listens on loopback. The launcher can bind a specific adapter or all local IPv4 adapters.
* `--formation join --formation-ip 127.0.0.1 --formation-port 47547` connects to the host. Use a separate profile for each instance.

* Replace `host` and `join` with `duel-host` and `duel-join` for a two-seat room restricted to the P-51D. Choose the same mode on both machines. The two modes use separate packet identifiers. Earlier versions cannot join.

For either network option set the child process environment variable `FLIGHT_DECK_ROOM` to the same 4–16 ASCII letters or digits. Never use a password as the room name. The unencrypted session belongs on a trusted LAN or private VPN. Ports, code and network mode are not written to the user’s preferences. The room name is not logged.

The observer reads only the local aircraft. It creates a map identifier from fixed landmarks, exports position in metres, orientation in radians, normalised controls and a rack mask. It applies a fixed per-slot visual offset to separate identical runway starts. Peers on a different map, in menus or in films are excluded. The independent network protocol carries no memory locations, artwork or commands. A 20 Hz non-blocking IPv4 relay sends two roster halves per client, at most 1,200 bytes per datagram. FDF v2 sends simulation ticks. The client buffers up to seven previous samples. It advances on the local simulation clock, slews towards a 52 ms delay and projects short gaps up to 48 ms and 40 m. A stopped aircraft settles back to its last report. The duel uses FDD v1 at 40 Hz, targets 31 ms and includes a 96-byte snapshot. These are scheduling targets. End-to-end delay also depends on the simulation, network and display. A stale peer vanishes after 800 ms and a disconnected slot expires after 4 seconds. IDs change when a slot is reallocated.

`formation_draw.h` builds each contact from the local aircraft tables and paint. Stores and landing gear use cheaper meshes at range. A new pose track belongs to the multiplayer slot and generation. The display and OpenXR compositor consume the same scene. The 32-plane exercise uses scripted offsets. It tests the renderer independently of the network. Formation mode shares visual state. Duel mode adds a referee on the host.
 
`duel_game.h` consumes poses and trigger states. The sender repeats a press counter so a short tap can cross an ordinary packet gap. Every host snapshot repeats both pilots’ total volleys, hits and hulls. The guest accepts results only for its current sortie. Holding a trigger consumes one six-round volley every 19 game ticks. At 820 game metres per second plus the firing aircraft’s velocity, swept segments are tested against moving body, wing and tail ellipsoids for 346 ticks. Hits cost one hull point per bullet. Both streams resolve before scoring. Both pilots have to ask for a rematch. The referee trusts movement input and uses the poses available on the host. No rewind, cheat prevention or persistent scoreboard is included.
 
`duel_session.h` connects the referee to the host and guest. `duel_fx.h` builds visual effects from confirmed counters. Holding the right OpenXR trigger while gripping the virtual stick is supported in an active duel. The shared game has no headset pose packets. Head and hand presentation remain local. A future native simulator can produce the same Pose interface, while a standalone game would need its own model data, maps, sounds, missions and content rights.

For a diagnostic recording use `--verify 5440 --pace-from 1100 --from-frame 4220 --reel --width 800` in a private QA profile with scripted input. Only the hidden Direct3D test window enables this capture. It samples the presented back buffer at a target of 30 Hz and writes display1.bmp onwards. Allow about 58 MB per second for each window. Readback and disk writes can stall the display. Use a separate run with capture off for timing measurements.

For the loopback regression tests open a separate scratch output directory with the UCRT64 toolchain and Python 3 on PATH. Point `$src` at the absolute path to this Source folder. These commands build the fixtures outside the application folder.

```powershell
g++ -std=gnu++17 -O2 -fno-use-linker-plugin "$src/FormationTests/duel.cpp" -o duel.exe
& .\duel.exe
g++ -std=gnu++17 -O2 -fno-use-linker-plugin "$src/FormationTests/tests.cpp" -lws2_32 -o tests.exe
& .\tests.exe
g++ -std=gnu++17 -O2 -fno-use-linker-plugin "$src/FormationTests/process.cpp" "$src/formation_net.cpp" -lws2_32 -o process.exe
py "$src/FormationTests/processes.py"
g++ -std=gnu++17 -O2 -fno-use-linker-plugin "$src/FormationTests/wingload.cpp" -lws2_32 -o wingload.exe
```

The duel fixture checks shots, damage, timers, cooldown, isolation and rematches. The transport fixture checks room capacity, interpolation, map filtering, rejoin and expiry. The process test runs one host and 31 clients as Windows processes. To exercise the renderer with the load generator, host an F-4 Test Flight on 127.0.0.1, port 47547, room TEST47. From the scratch folder run `.\wingload.exe 47547 90`. This sends 31 synthetic pilots for up to 90 seconds. The host’s Flight timing.log records peak aircraft, desktop intervals and audio counters. Only a real headset test can measure runtime reprojection, motion latency and comfort.
