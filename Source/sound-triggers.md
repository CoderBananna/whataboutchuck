# Flight Deck 6.9 sound trigger audit

## How to read this

The two editions share game events, but their drivers use different numbers. The tables use decimal effect numbers, hexadecimal sample IDs and hexadecimal offsets into the unpacked executable images. Addresses refer to these English VGA copies. The hosts check the instruction bytes and the code-to-data segment distance before trusting a live event.

* Retail sends a sound command at 29A5E or 29A2E. At those calls the four words on the stack are command, effect, pitch and level. Some calls supply fewer arguments. Commands 0, 2 and 4 start, stop and update an effect. Commands 6, 8, 10 and 12 service, clear, suspend and resume the driver. Command 18 initialises it. Commands 22 and 24 start and stop a song.
* The Gravis switch table starts at 2B8FA. Most one-shots call 37C54 on channel 9. The patch index is BANK0.PAT[128 + key], with a 20-byte record at 192 + 20 × index. Its second byte identifies a WAVE1.TIM entry. The card also plays engines and narration by separate paths.
* Flight Deck reads the original game's decisions. This keeps synchronisation with damage, restricted controls, ammunition, mission results and the sound switches. The DOS simulation continues to run. The Gravis option mixes imported recordings and sequences in software. It does not start the Gravis executable or emulate the sound card's circuitry.
* **Observed** below means the event appeared during a scripted flight. **Code** means the trigger was identified in the executable or tested with a driver input. Those checks cannot establish that every mission reaches it. An empty dispatch slot alone does not prove that every version of Air Combat left it unused.

## Flight and menu effects

| DOS ID | What calls it in this edition | GUS bank 1 / Flight Deck treatment | Evidence |
| --- | --- | --- | --- |
| 0 | Ordinary jet or jet target, 29E1B and 29F11 | 001E jet loop | Observed |
| 1 | Jet reheat at F0BC bit 0, also the special C320 = 15 view | 001E with a 2,000 Hz lift for reheat | Observed |
| 2 | Jet branch when F1DC is set, 29E14 | Same jet loop with the driver's current pitch | Code |
| 3 | Piston or tracked piston aircraft, 29E27 and 29F11 | 0020 propeller loop | Code |
| 4 | Piston branch when F1DC is set, 29E27 | Same propeller loop with the driver's current pitch | Code |
| 5–8 | No play call identified, Gravis dispatch returns | No invented effect | Code |
| 9 | Weapon cycle at 11F9 or menu confirmation via 29B8F | Selector key 9 plays 001A on jets. Menu key 12 plays 001D | Observed |
| 10 | Upward Mach 1 crossing at 2294A | Key 3, 0014 explosion. Flight Deck synthesises a double pulse | Code |
| 11 | No play call identified, Gravis dispatch returns | No assignment | Code |
| 12 | Weapon routine 29A79, weapon flag +24h bit 4 clear. Also replay at 3198B | Key 1, 0012 gun. Each accepted shot can start a report | Observed |
| 13 | Altitude/contact branch 22A2A, plus 465C | No GUS branch. Flight Deck uses the strike sample 0019 as a contact cue or a synthetic touchdown | Code, interpretation provisional |
| 14 | Radar search, seeker state 1 | Key 6, 0017 | Code |
| 15 | Radar lock, seeker state 2 | Key 5, 0016 | Observed |
| 16 | Infrared search, seeker state 1 | No dedicated GUS case. Spaced pulses from 001C | Observed |
| 17 | RWR with 60/50 for tracking or 92/100 for an incoming radar missile | Key 6, 0017. The host varies speed and cadence | Code |
| 18 | Gravis switch contains a route, no retail play caller confirmed | Key 11, 001C, also used for 33 | Code |
| 19 | Gear at 2A4EE and 31AA6, flaps at 2A4C9, brakes at 2A4B2. Retail timer BB3C lasts 256, 32 or 16 ticks | Key 13, 001F. The Gravis brake helper returns immediately. Flight Deck adds a quieter shared actuator for brakes | Observed |
| 20 | Local hit at BECD or nearby event at 29C14 | Key 8, 0019 | Code |
| 21 | Explosion at BEC6 or nearby blast selected at 29BE0 | Key 3, 0014 with per-event gain | Observed |
| 22 | Heavy impact, ejection and damage paths including 133D, BEB0, 2259A, 2267D and film events | Key 3, 0014. The visual crash edge supplies a fallback if no recent blast was heard | Code |
| 23 | Weapon routine 29A79 with flag +24h bit 4 set. Player at 350A, tracked object via 29AA8 and film at 3198B | Keys 7 and 14 share 0018. The two pans follow the rail toggle at 0348E | Observed |
| 24 | No retail play call identified, Gravis dispatch returns | No assignment. Command 24 is unrelated | Code |
| 25, 26, 27 | Gravis switch entries with no confirmed retail play calls | Key 8 at two levels and key 3 respectively, 0019 and 0014 | Code |
| 28 | Menu focus at 29B8F, also a nearby contact at 29C0D | Return address distinguishes impact 0019 from menu feedback. A burst of menu steps shares one click | Observed menu, contact by code |
| 29 | Gravis switch entry, no confirmed retail play call | Key 7, 0018 | Code |
| 30 | Stall state 2 | Key 0, 0011 horn | Code |
| 31 | Stall state 3 | No separate GUS branch. The host sustains the same horn | Code |
| 32 | Accepted chaff or flare deployment at AFC5 and B029 | Key 4, 0015 | Code |
| 33 | Infrared lock, seeker state 2 | Key 11, 001C | Observed |

The proximity helper at 29BA3 rejects distances of 10,000 game units and above. The weapon routine runs after the projectile allocation succeeds. In a target view the game can route another aircraft's fire through it. This does not make every missile anywhere in the world audible.

The two raw samples **0013** and **001B** have no confirmed play call. They remain available in Samples. The other 14 non-speech bank 1 records are covered above. The explorer's raw sample buttons play the SHDR rate once. The effects buttons apply the patch pitch and pan.

### Continuous sounds and switches

The dispatcher at 29D2E checks DS:E483. Bit 0 is master, bit 1 engine, bit 2 RWR, bit 3 stall and bit 4 lock sounds. The selected engine ID is BB2E, pitch BB2C and level BB3A. BB34, BB30 and BB32 carry the selected warning and its parameters. Stall has priority over radar threats, which take priority over the seeker. A missing target or an inactive warning clears the matching sound. The engine gate and warning gate remain separate.

The pitch calculation at 29C20 combines speed, throttle and motion. The Gravis port selects programs 126 and 127 at 2B793 and sets the playback frequency at 2B98D to 4,000 + 34 × pitch, with an extra 2,000 for reheat. The flight mix follows that pitch and smooths level changes. The explorer fixes speed at 300 mph to isolate throttle. It lets you audition the six flyable aircraft and twelve opponents. Both original families share recordings. In the Flight Deck bank, opponents borrow a flyable engine. The Me 163 uses a jet approximation. Reheat on the F-105 and MiG-17F is a preview option. F8 follows the game's target sound branch, which uses a 75% reference setting and does not supply the other pilot's actual throttle.

## Spoken cues

Retail selects a group at 25493 and looks up the name in its null-separated table at 3F30A. Flight Deck recognises the actual Sound Blaster transfer using its first 64 sample bytes. All 25 SND recordings in 4A.LIB are unsigned 8-bit mono at 7,168 Hz.

The Gravis edition picks one of five entries at 2722B, using the table at 3AB20. It adds 10 to the selected value to get the WAVE file number. Flight Deck reads a copy of DOS's random state at 07A8 on entry to the retail selector and makes the Gravis draw locally. This preserves the weighting without altering gameplay. For a direct line outside the group selector the host matches the recording by name. These 22 Gravis clips are signed 8-bit mono at 22,050 Hz.

| Group | Trigger | Retail choices | Gravis file numbers in draw order |
| --- | --- | --- | --- |
| 0 | Opening greeting, 257FE | WELCOME1, GREAT1 | 11, 12, 11, 12, 11 |
| 1 | Briefing with scenario field +5 set to 1 | FAIR1, CINCH2, MILK1, SWEAT1, OVERCON2 | 18, 19, 20, 21, 18 |
| 2 | Briefing with field +5 set to 2 | SIX2, TAIL2, LUCK1 | 13, 14, 15, 13, 14 |
| 3 | Briefing with field +5 set to 3 | CONFID2, LUCK1, ODDS2, MAN1 | 17, 14, 16, 28, 17 |
| 4 | Debrief success group | CONGRAT1, GOOD2, FLYING4 | 22, 23, 24, 25, 24 |
| 5 | Debrief below the success threshold | NEXT1, AGAIN1, MISSION2 | 26, 27, 30, 27, 26 |
| 6 | Debrief with EE58 set | AGAIN1, SIM1, NEXT1, MISSION2 | 29, 30, 27, 26, 30 |
| 7 | Scenario-selected alternate debrief | MISS1, MAN1 | 31, 32, 31, 32, 31 |

Briefing passes EE30 at 25B60. The results branch at 2620B uses BC31 for a scenario-defined group, or EE58 and the relationship between F106 and half of F292 for a generated mission. The two editions can legitimately say different things on the same screen. File 24 is a separate mission-accomplished recording, even though retail has no equivalent SND.

**BRENT**, **CYNTHIA** and **MOM** are direct activity-menu references at 257C2, 257D4 and 257C8. **PAUL** is present in the retail archive. No named call was found in the checked executable. All four stay available for preview. There are no matching Gravis recordings for them.

### Extra Gravis wingman warnings

With the Gravis files installed, **Chuck’s spoken warnings** works with any sound bank. Shift+4 controls the game's advice window. Switch spoken warnings off for text and portraits alone. The launcher speech level and the game's master switch still apply.

The retail wingman routine at EFF1 selects a message after checking the advice setting, priority and repeat interval. Flight Deck reads BCBA when that routine accepts a message at F32D. It also checks the window title call at E672, using BCB8 and BCBA to recognise a redraw of the same card. These ten warning recordings come from WAVE1.TIM.

| GUS ID | Retail BCBA | Trigger |
| --- | --- | --- |
| 0021 | 0068 | Bandit behind you |
| 0022 | 0085 | Low fuel |
| 0023 | — | Standalone incoming missile line. Present in the bank, no confirmed direct call |
| 0024 | 00BA | Missile warning with chaff advice |
| 0025 | 00D6 | Missile warning with flare advice |
| 0026 | 003A | Bail out |
| 0027 | 013B | Lower gear |
| 0028 | 0173 | Approach too fast |
| 0029 | 022C | Pull back |
| 002A | 010D | Ease up |
| 002B | 01B1 | Lower flaps |

The original Gravis branches at 10CD8 through 10F80 use percussion keys 22–32 for this group. The two countermeasure warnings call their own clips directly. The separate missile line stays in the explorer. The congratulations card (0000) uses WAVE25 and the mission accomplished card (0200) uses WAVE24. Other cards, including low ammo and engine damage, stay visual where there's no matching recording.

Only one call plays at a time. Bailout takes priority over missile warnings, which in turn take priority over a bandit behind you, pull back, routine flying advice and congratulations. A change from chaff to flares can interrupt the first warning. The same recording has a 1.5 second repeat interval. Flight Deck drops superseded advice instead of queueing it.

## Music

| Track | Trigger and stop |
| --- | --- |
| YEAGADL.SNG / TITLE.KMS | Retail driver commands 22 and 24. The Gravis arrangement has an introduction followed by a loop |
| SCREENS.KMS | Start on the activity screen at A41. Stop when the flight is committed at AA4 |
| WIN.KMS | The Gravis test at 32F3 compares F2E8 with half of F468 rounded up. The retail equivalent at BE2 reads F106 and F292. The cue plays once or ends on return to the activity menu |

The explorer also plays all 14 raw WAVE0.TIM instrument entries at their stored rates. The IDs are 0000, 0001, 0003 through 000D and 001D. Arrangement details are in Gravis music.md.

## Auditioning the original sounds

The Original DOS comparison uses the AdLib driver and original sequence in 1B.LIB. Flight Deck runs a short player in a separate DOSBox instance and calls the driver with the game’s effect numbers. The player uses the original timer divisor 1233h. Airspeed is fixed at 300 mph for the throttle comparison. The effect previews use representative pitch, volume and duration values. In flight the original program supplies those arguments. The title audition covers the first 52 seconds. Menu and victory music are available in the Gravis bank. The explorer does not include separate PC speaker, Tandy or CMS driver comparisons.

## Checks and remaining limits

* Two 5,050-frame F-4 flights used the same inputs with Original DOS sound and stereo rendering. With spoken warnings enabled, the flare recording played once at frame 4,802. The two captured mixes differed for 0.78 seconds. The pilot traces matched throughout. A separate Flight Deck sound run in the MiG-21 produced chaff advice at frames 4,663 and 4,961.
* Controlled mixer checks played the ten warning and two congratulatory recordings with each of the three sound banks. They also checked redraws, competing warnings, master mute, zero speech level and the launcher switch.
* Two private F-4 verification runs reached tick 3,200 and tick 3,270. The traces covered title, activity music, speech transfer, transition to the jet loop, weapon selection, gun bursts, gear, flaps, brakes, reheat, Ctrl+S mute and restore, radar lock, heat search and lock, a missile release and an explosion. The test used a dummy audio device and captured PCM.
* A separate event harness checked both sides of the victory threshold, all three score paths, 10 wingman messages, all 22 weighted Gravis lines and 25 retail DMA matches. It exercised 11 driver effects and three actuator calls, including rejection with master off or a mismatched code signature. These were controlled inputs, not 22 different mission playthroughs.
* The explorer harness checked non-silent stereo output for the sample banks, native effects and Gravis cues. It compared throttle settings at 0, 25, 50, 75 and 100 percent and reheat where offered. Playback levels, panning and warning rhythms are software approximations. The checks do not establish a bit-exact hardware match, headset spatial audio or the meaning of every dormant sound.

