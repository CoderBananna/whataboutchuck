# What About Chuck

[Download Flight Deck 7.6 for Windows x64](https://github.com/CoderBananna/whataboutchuck/releases/download/v7.6-community/Flight-Deck-7.6-Windows-x64.zip) · [Flight Deck](https://coderbananna.github.io/air-combat-flight-deck/) · [FAQ and disclaimer](https://coderbananna.github.io/air-combat-flight-deck/faq.html#disclaimer)

Flight Deck is an unofficial community patch. Bring your own supported English DOS copy of Chuck Yeager’s Air Combat. The ZIP contains the Windows launcher, engine, artwork, documentation, build sources and licences. It contains no original game executable or game libraries.

This is the completed Flight Deck hybrid for Chuck Yeager’s Air Combat. The baseline preserves version 7.6 with the engine, wing vapour and gunfire updates delivered with the 7.9.1 package. The original DOS game supplies the simulation and missions. Flight Deck supplies the Windows launcher, enhanced rendering, controls and OpenXR support.

## Fly

1. Extract the entire ZIP to a new folder. Open `Flight Deck 7.6` and run `Flight Deck.exe`. Keep the `Art`, `Engine` and `Source` folders beside the launcher.
2. Point the launcher at your own supported English DOS game directory or ZIP. [Disks.txt](Source/Disks.txt) lists the required files. The original game, personal profiles and saved flights are excluded.
3. Choose the 3D cockpit for the enhanced view. For VR, start the headset's OpenXR runtime before launching.

[Pilot’s notes](Pilot's%20notes.html) · [Controls and audit](Controls%20and%20audit.html) · [Virtual cockpit](Virtual%20cockpit.html) · [Gun smoke](Gun%20smoke.md) · [Wing vapour](Wing%20vapour.md)

## Build and preserve

See [build instructions](Source/BUILD.md) and [DOSBox core notes](Source/DOSBox/BUILD.md). The checkout includes the launcher, artwork, runtime libraries, DOSBox core source archive, patches and notices. Keep `Engine/test.dll` in place. It is the emulator core used by this build.

This snapshot builds independently. See [the release notes](https://github.com/CoderBananna/whataboutchuck/releases/tag/v7.6-community) for the ZIP checksum.

This project is not endorsed by or affiliated with EA or its licensors.
