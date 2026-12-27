# Wing vapour in Flight Deck 7.6

Extract the whole Hybrid 7.6 folder if you downloaded the ZIP. Open Flight Deck.exe in that folder and use your original game data. This copy already includes the new renderer. Leave the folder with your earlier build where it is.

Choose the 3D cockpit. Pull a hard turn at speed and look out over the wing. From an outside view, watch where the two trails start. The short streaks above the upper surface fade before they reach the trailing edge.

This update changes the visuals only. The flight model, mission logic and network protocol are unchanged. Keep the native 7.9 build in its own folder.

## Engine pass for Phase 6

This is the 7.6 hybrid game with the Phase 6 aircraft effects. The launcher still identifies itself as 7.6. It uses your local game data and the original mission logic. You can keep the previous hybrid installation.

All 18 aircraft now use exhaust stations in the coordinate system of their own model. They stay put when the game switches to a simpler mesh. The B-52 emits eight streams under the wings. They spread into four pod trails and drift sideways as they age. There is a separate blast effect at low speed. Cold contrails and wing condensation remain separate. Piston engines give a short flash at the stacks under high power. The Phantom and Fishbed use the original afterburner flag and throttle in the player's aircraft. Computer pilots use speed to estimate power where the game supplies no throttle. Remote aircraft use their transmitted throttle.

The effects are visual approximations. Neither wind drift nor flames change the flight model. Small differences in colour, scale and haze between the two builds reflect their different meshes and cameras.

## Wing vapour

The twelve aircraft flown only by the computer now use the same separate over-wing mist, short fore-and-aft stream and curling wingtip trails as the six flyable types. Each trail starts at the outside edge of the wing drawn at the current detail level. The L-5 gets a lower speed threshold. The 7.6 formation and duel modes now draw vapour for remote aircraft too.

The old ten-trail display limit is gone. The observer still tracks up to 64 local aircraft, with separate history for up to 32 formation slots. The pilot's load drives the cockpit effect. For other aircraft, the renderer estimates the effect from speed, bank and the changing flight path. The effect fades as the turn eases. Close-up mist fades out between 620 and 850 metres. The paired trails can remain visible out to 6.3 km if the aircraft is drawn.

## Checks

The production Windows x64 host built with UCRT64 GCC 16.2. The full source is included. The changes are in power.h, hybrid_power.h, plumes.h, wingflow.h, wingwake.h, formation_draw.h, formation_session.h, formation_wake.h and FormationTests\wakes.cpp.

The two text files record CPU checks. The numbers beside each detail level count vapour faces, not frames per second. The tests cover 53 detail meshes for all 18 aircraft, all six cockpit views, level flight, long range, repeated frames, time jumps and replacement of a multiplayer pilot. The formation test uses generated poses. It does not measure headset frame rate or simulate a 32-person online session.

To repeat the standalone check, open UCRT64 PowerShell in the Source folder, put g++.exe on the path and run the following with the folder containing your 1A.LIB.

    g++.exe -std=gnu++17 -O1 -fno-use-linker-plugin -I. FormationTests/wakes.cpp -o wakes.exe
    .\wakes.exe "C:\Path\To\Game"

The second check uses the same source with -DWAKES_CAPTURED and a private development capture of the original game's object tables. It feeds banked poses through the observer, model paging and draw-list code. The game and memory capture are excluded from the patch.
