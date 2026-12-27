# Flight Deck 6.9 sound bank

## Pick a sound bank

1. Open **Display and sound** in the launcher, then **Sound bank**.
2. Select **Original DOS**, **Flight Deck** or **Gravis UltraSound**. If the Gravis bank is missing, choose **Find Gravis disks** and select the ZIP or the first of the four disk images. The import leaves the original game files alone.
3. Set **Recorded speech** and **Aircraft and effects**. The second slider also controls the Gravis music.
4. Open **Asset explorer** to audition a bank. Try a Phantom at full dry thrust, then switch on reheat. The explorer uses the stock sounds, so a personal WAV in the sound folder will not affect the comparison.
5. Select **Fly now** and take the same aircraft for a test flight.

**Original DOS** uses the game driver. **Flight Deck** synthesises the aircraft and effects, with speech from 4A.LIB. **Gravis UltraSound** uses the imported PCM and music files through the Flight Deck mixer. All four jets share one Gravis jet loop and both piston fighters share a prop loop. The driver changes their pitch as you fly.

For the event-by-event audit, see **sound-triggers.md** in this folder. It lists each known trigger, which features are approximations and which recordings have no confirmed caller.

## Use your own recordings

Select **Open sound folder** and put one of your recordings there. Try a seamless Mustang loop named p51.wav. To go back, close the flight, move the WAV out of that folder and relaunch.

Use an uncompressed PCM WAV, preferably 16-bit at 44.1 or 48 kHz. Stereo recordings are mixed down to mono. Keep files under 32 MiB and up to 60 seconds. The bank loads before the flight and ignores WAVs it cannot convert.

## Aircraft and effects

**Flight Deck** supplies throttle-responsive engines and action sounds in 3D flight. A valid aircraft or effect WAV switches this bank on for the session. The old driver mixes several sounds together, so replacing one effect uses the native bank for the others as well. Use original aircraft audio in the older display modes.

### What to listen for in flight

* Press **Ctrl+S** to silence the game and again to bring it back. In the System menu, **Engine Sounds** controls the engine alone. Switch it off and you can still hear guns, gear and warnings.
* **RWR Sounds** gives a slower, lower beep when radar tracks you and a quicker, higher one for an incoming radar missile. **Stall Sounds** covers both the approach to a stall and the stall itself. **Lock Sounds** covers your own missile seeker. The game decides which warning takes priority.
* Select another aircraft and press **F8** for Target to Plane. Listen for its engine. Press **F1** to come back. The six flyable types have individual sounds in the Flight Deck bank. Other aircraft use the prop or jet family loop. The target uses the game's 75% reference power setting. Its actual throttle and distance are not modelled in the mix.
* In the Phantom or MiG-21, try **5** for full dry thrust and **6** for afterburner. Watch THR change to AFT. Both can show 100%. The afterburner switch now drives the change in engine sound, including a lift in level for custom loops.

| File | Sound |
| --- | --- |
| p51.wav | P-51D Mustang loop |
| fw190.wav | Fw 190 loop |
| f86.wav | F-86 Sabre loop |
| mig15.wav | MiG-15 loop |
| f4.wav | F-4 Phantom loop |
| mig21.wav | MiG-21 loop |
| prop.wav | Fallback loop for the two piston aircraft |
| jet.wav | Fallback loop for the four jets |
| guns.wav | Short burst of gunfire |
| missile.wav | Missile launch |
| gear.wav | Undercarriage travel |
| flaps.wav | Flap movement |
| crash.wav | Impact |
| damage.wav | Hit |
| decoy.wav | Flare or chaff |
| boom.wav | Sonic boom |
| touchdown.wav | Ground contact |
| click.wav | Button |
| blast.wav | Nearby explosion |

An aircraft’s own file takes precedence over the family loop. Without a WAV the native bank synthesises its sound. The host follows accepted controls and driver events, with a fallback for crashes. Other aircraft’s gunfire and missiles can trigger sounds as well. Effects play through stereo output without spatial positioning in OpenXR.

## Speech

Replace one line with a WAV of the same name. With **Flight Deck** selected, Flight Deck plays the other recordings straight from your copy of `4A.LIB`. A replacement can be a different length. It leaves the mission timing alone and the next voice cue may cut it short.

```
AGAIN1.wav    BRENT.wav     CINCH2.wav    CONFID2.wav   CONGRAT1.wav
CYNTHIA.wav   FAIR1.wav     FLYING4.wav   GOOD2.wav     GREAT1.wav
LUCK1.wav     MAN1.wav      MILK1.wav     MISS1.wav     MISSION2.wav
MOM.wav       NEXT1.wav     ODDS2.wav     OVERCON2.wav  PAUL.wav
SIM1.wav      SIX2.wav      SWEAT1.wav    TAIL2.wav     WELCOME1.wav
```

## How it works

The Sound Blaster listener compares the opening 64 bytes of a digital transfer with the unsigned mono samples from the archive. On a match the mixer can silence the digital channel while Flight Deck plays a clip. The game still handles completion and timing. The FM and PC speaker channels yield to the native effects in flight. No original recordings ship with Flight Deck.

In Flight Deck mode the original driver shares one FM channel group between the engine and warnings. Flight Deck reads the warning chosen by the DOS game and synthesises it while the replacement bank is active. It follows the game's starts, changes and cancellations. Pitch, timbre and the rhythm within each warning are approximations measured against the original audio. For a direct comparison, select **Original DOS** and move any aircraft and effect WAVs out of the sound folder before relaunching.

In this DOS edition, the System menu writes five bits at DS:E483. The original sound routine selects the engine at BB2E and the warning at BB34. BB30 and BB32 distinguish the two radar threats. Flight Deck reads the selected aircraft at BE for the target view and the afterburner bit at F0BC for the player's aircraft. These reads do not change flight or weapon state.

Use `--gus-audio` for Gravis playback with an imported bank. If the effects files fail validation the host falls back to the Flight Deck bank.

For a log of loaded or rejected WAVs, named samples and effects use `--mix-trace`. It writes Sound.csv beside the Game folder. To reproduce the native settings use `--native-audio --speech 100 --effects 85`. With `--verify`, `--record-pcm` captures signed 16-bit stereo to Sound.s16. The log includes the sample rate.
