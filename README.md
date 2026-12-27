# What About Chuck

This is the completed Flight Deck hybrid for Chuck Yeager’s Air Combat. The baseline preserves version 7.6 with the engine, wing vapour and gunfire updates delivered with the 7.9.1 package. The original DOS game supplies the simulation and missions. Flight Deck supplies the Windows launcher, enhanced rendering, controls and OpenXR support.

## Fly

1. Keep the checkout together and open `Flight Deck.exe` on Windows x64.
2. Point the launcher at your own supported English DOS game directory or ZIP. [Disks.txt](Source/Disks.txt) lists the required files. The original game, personal profiles and saved flights are excluded.
3. Choose the 3D cockpit for the enhanced view. For VR, start the headset's OpenXR runtime before launching.

[Pilot’s notes](Pilot's%20notes.html) · [Controls and audit](Controls%20and%20audit.html) · [Virtual cockpit](Virtual%20cockpit.html) · [Gun smoke](Gun%20smoke.md) · [Wing vapour](Wing%20vapour.md)

## Build and preserve

See [build instructions](Source/BUILD.md) and [DOSBox core notes](Source/DOSBox/BUILD.md). The checkout includes the launcher, artwork, runtime libraries, DOSBox core source archive, patches and notices. Keep `Engine/test.dll` in place. It is the emulator core used by this build.

The standalone Wingroot engine has its own repository and history. This snapshot can be rebuilt without a Wingroot checkout.
