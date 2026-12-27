# Flight Deck 6.4 flight checks

The [DOS feature audit](../Controls%20and%20audit.html) lists each observation and the outstanding work. Results here are from desktop replays and input scripts with the English game. They apply to the scenarios tested.

## 6.4 desktop checks

* **Startup**. The English table matched all 102 prompts with normal input, a dropped first key and a prefilled response. Those were 306 fixture checks. Separate starts of the game covered immediate Space, Enter while the question was active, later input, repeated Escape, digits, full stops and mouse clicks. With Show startup quiz off and no input, the final hangar run reached the activity screen at frame 578. With the box ticked the question stayed interactive. The observer reads the prompt before the original program draws it, then enters the reference answer via normal keys. The original program and libraries stay intact.
* **Recognition**. The Mustang and Me-109E appeared on the same Tactics card. Checked the original comparison headings and all nineteen positions in Inspect aircraft, including the wrap back to the Mustang. The additional twelve are display models. The six flyable types have the same flight logic as before.
* **Missiles**. In the Phantom two launches at frames 2910 and 3241 left different wings. The AIM-9 count went from four to three to two. Separate flights used four Sparrows, four K-13s and unlimited ammunition. A gun burst and an enemy launch left the player’s missile counts alone. The player’s visual store follows the original projectile after a short transition. The saved film has no independent loadout reconstruction.
* **Target window**. On 58 small changes of camera the number of unstable pixels in the controlled MiG-17 preview dropped from 12,673 to zero above the wing and from 20,850 to zero below it. This test covers the coincident faces, not all possible motion artefacts.
* **Bailout**. In three successful runs, the view stayed with the pilot from the first confirmed jump through touchdown. P-51 at frames 2149 to 7083, F-86 at 2910 to 7035, F-4 at 3550 to 7633. The aircraft disappeared before its pilot in all three. No cockpit frames appeared while the pilot camera owned the view. The mission results followed. The game still ended an unsafe high-speed ejection early. A subsequent flight began in its own cockpit.
* **Shadows**. Compared the parked P-51 against the original checkerboard and followed a moving P-51 from the runway onto the grass. The receiver test used two views and 24 samples including a slope, runway paint, a low roof and a tower above the caster. The white stripe darkened from 255 to 128. Higher surfaces stayed unchanged. Overlapping silhouettes gave the same result as a single shadow. Checked the twelve original models and 53 polygons against the game records.
* **Timing**. A separate 1024 × 768 desktop run with 4× MSAA targeted 120 Hz. It averaged 120.1 presentations per second, with a 9.5 ms 99th percentile and a 13.83 ms maximum interval. The game supplied 407 world updates across 1,556 intervals. The host changed the pose between updates 1,142 times and held it seven times. Of 1,551 adjacent image pairs, 1,550 differed. The dummy audio device had zero underruns and no overflow. No physical headset or audio hardware was involved.

## Historic campaign in 6.3

The English DOS copy contains 50 historic missions. Each original mission script gave distinct success and failure debriefs in controlled tests. All 100 results were repeated. Three objectives required an aircraft position as well as mission events.

A private test build drove the actual hangar, mission list, briefings, debriefs and score table. The harness simulated combat by supplying mission counters, and positioned the aircraft at the airfield for the landing test. It never wrote a victory, an Ace mark or the Help-used flag. Air Combat evaluated the objectives and scored each flight. None of those simulated inputs or test saves ship with the game.

The first pass used three clean profiles. A second pass carried one record through all three wars. The tests check 17, 33 and 50 marks at the end of each war, including the previous backup and a return to the hangar. This exercises progression and saving. Flying every engagement and landing by hand remains an open check.

A separate run used ordinary game controls, starting with scoring aids enabled. The pilot tried Ctrl+I, U, L, B and T, F11 and Shift+1 to Shift+4. In each of the four DOS input modes the game’s Help-used flag stayed clear on all 1,776 monitored ticks. Easy Aiming remained on for keyboard and both mouse modes. It switched off for the joystick. One damaged save recovered all 17 marks from backup. With both files damaged, the host refused entry and left them intact. An unsuccessful repeat preserved the earlier mark.

## Weapons, head movement and the windows

The 3D readout agreed with the selected weapon and ammunition in 4,086 desktop samples across the six flyable fighters. The samples include consecutive frames of the same game state. The MiG-21 fired a K-13 and the F-4 fired a Sparrow. Follow-up tests fired a Sidewinder and the Mustang’s guns, switched through all three Phantom banks and toggled Flight Info. The FW 190’s two 20 mm banks moved independently.

Desktop tests covered the glass aperture, a sideways lean, a rear view and a high view. The target cue uses the active aircraft’s motion. The four windows support mouse dragging and simulated grip rays. A physical headset and tracked controllers still need testing, particularly when a target crosses the sight frame or disappears behind the panel.

## Frame timing and wake tests

In a 1024 × 768 desktop replay with a 120 Hz target and 4× MSAA, the mean was 120.0 presentations per second. Of 2,708 adjacent back-buffer comparisons, 2,699 changed. Of 2,713 flight intervals, 724 received a new world packet and 1,964 changed the pose between packets. The 99th percentile flight interval was 9.5 ms and the longest presentation interval was 12.46 ms. The dummy audio device reported zero underruns. Repeat with a headset and physical sound hardware before drawing conclusions about either.

The wake test used a recorded F-4 turn. Across 175 poses the start of each ribbon shared the wing’s displacement and progressively stopped moving over 0.18 seconds. The test checked 348 roots, 1,320 transition quads and 13,375 older quads. Some steps in the vapour fade can still be visible. The original close orbit camera can cut into the Phantom’s tail.

## Landing gear

The six flyable models responded to G in flight tests. The travel tests also covered extension and retraction on the other twelve models, with 154 simulated samples apiece. The L-5 keeps fixed gear. All twelve used the actual vertex sets. The B-17, Bf 109 and Yak-9 used captured face records and the other nine used stand-in face tables. These checks cover the geometry and its travel. Other aircraft still use an estimate for when to lower the gear. There was no live landing check for every AI type.

## Checks carried over from 6.2

* During a Phantom intercept the simulator drew the Sparrow lock diamond 156 times. The renderer keeps the sight, selection, acquisition and lock symbols separate from the aircraft names. The repeat separated the labels over a formation of five MiGs.
* A Mustang combat run showed Map, Envelope and Target together in the seat and the tracking views. A second run showed Yeager warning about the aircraft behind. The Target model uses slant range to select a matching live aircraft. Near-equal ranges still need a stronger identity check.
* Checked the camera keys, F1 after a scan, F5 from F9 and the fly-by height settings. Backspace kept the panel hidden for 117 consecutive frames. A map test used six chart scales and four heading-up inset scales.
* Ctrl + P now holds the outside scene and all three open panels until the resume key. In the side-by-side seat diagnostic the Phantom lock, instrument panel and Mustang windows appeared in both halves.
* Esc advanced through historic debrief, historic statistics and custom results. A simulated completion glyph checked the rendering of the Ace mark. See the new campaign checks above.

## Film, controls and effects

* A live save wrote PFLY.F. The saved copy of QQTEST.F matched all 986 bytes. Checked play, stop, step, skip, orbit, file browser and passenger entry and exit. Long recordings, unusual file lists and every box-view symbol still need checking.
* A click and an upward drag of 83 pixels left the pilot in the seat. An 84-pixel drag triggered the game’s eject sequence at frame 2662. A real headset and tracked hands were unavailable.
* The effects test sampled a 9 g Phantom turn and a level-flight control. The turn generated condensation and the control did not. Thirteen replay scenarios included 35 ground flashes and four matched craters. Fragment motion and opponent load are visual estimates.

## Desktop timing

A 1024 × 768 hidden replay with 4× MSAA, the native sound bank and a dummy output device averaged 120.0 submissions per second. There were 724 new world packets across 2,726 flight camera intervals. 1,975 pose changes occurred between packets and 27 poses held. The 99th percentile interval was 9.5 ms, the longest was 10.09 ms and 11 of 2,721 adjacent readback pairs were identical. There were zero audio underruns in that run. This measures the development machine’s render path before the last pause change. It cannot establish headset frame rate, actual monitor refresh or audible sound quality.

## Earlier 6.1 checks


## Create mission

The full stop ends the aircraft list. Choose **and** to add another group. The test first moved the selection to **and**, then clicked the full stop. That brought up the pilot skill list. Clicking **good** and **Done** put the Mustang into flight against one B-17. A second run selected **and**, displayed the aircraft counts and used **Back Up** to return to the two choices. The full-stop key and number pad decimal both reached pilot skill. The quiz still accepted 40.8 in the test profile.

The controller test used 108 simulated rays across four buttons at three different origins. A separate check covered a ray facing away from the panel and a change of page with a selection pending. A physical headset and controllers remain untested.

## Phantom radar

The original 320 × 200 image at frame 1320 had the same hash in both builds. In 6.0, part of the cockpit padding crossed the top of the powered display. The centre of that roll now sits behind the housing. The circular backing carries the live returns and the small reference mark. The test switched the radar on, moved the head left and right, switched it off and powered it up again.

## Fire and fragments

Replays covered hits on the player and a B-17, near misses and a crash. Two flak and missile runs produced no false aircraft fires or fragment bursts. In the recorded Mustang encounter, smoke sustained the fire for 296 world updates in total. The busiest recorded sample added 582 faces and 305 motion tracks. A 161-update ground impact recording retained the original 35-update effect window. These effects only affect the picture. The DOS game still calculates damage, collisions and flight dynamics.

## Desktop timing in combat

The release build replayed a Mustang sortie with native aircraft audio, damage and smoke. A hidden 1024 × 768 Direct3D 11 window with 4× MSAA averaged 120.0 presentations per second across 6,629 flight intervals. The 99th percentile interval was 10.5 ms and the longest was 13.27 ms. The renderer received 2,232 new world packets. Of 6,625 changed poses, 4,393 were between packets. Four poses held. All 6,609 adjacent back-buffer comparisons changed. The separate dummy audio device reported no underruns, overflows or render skips while active.

These are desktop presentation measurements. The game still calculates the aircraft’s motion at its own rate. A physical display, speakers and headset were outside this test.

---

# Flight Deck 6.0 flight checks (previous release)

## What was flown

The test host used a fresh game folder and the English archive from Andrew’s discs. The flight model and mission decisions still run in the DOS program. The 3D host supplies the desktop and OpenXR views. The installer and portable build leave the game archive out.

- **Startup**. A new title still replaced the pilot animation and covers the original startup logos. Before 6.4 the old Skip startup quiz option used the inverse of the current Show startup quiz setting. The keyboard route reached the hangar using fixed and current DOS times. A separate test rendered all 102 supported prompts in the original font and checked recognition, key presses, the echoed answer and the timeout. Nine distinct questions were also answered during runs of the game.
- **Test flight**. Mouse input in the hangar and studio launched each of the six flyable aircraft. The separate inspection option includes the X-1. The studio control geometry passed 84 ray checks from head and hand positions. These were simulated positions.
- **Menus**. The targeted samples included 78 recognised menu, map and film frames and three rejected cockpit frames. F9 samples included different zooms. The separate strokes, text and control shapes are redrawn on a 3D surface. A hidden or partially drawn letter can still be lost and an unfamiliar dialogue may have no usable page. See [the briefing notes](Briefing.md).
- **Target labels**. In a P-51 against a pair of Me-109s, F11 hid the text and restored it. With the screen clear, four lines were recognised for two targets. With one target behind the canopy rail, fewer complete glyphs survived. The built-in Ctrl+T command still controls the original Target Info setting. Flight Deck requests that setting when needed via normal keys. The launcher’s Target labels option and F11 control visibility locally.
- **Sight**. A Phantom test on the runway detected the circular pipper on all 330 cockpit samples from ticks 1151 to 1480 inclusive. The gun ring follows the DOS indication where it can be read. The original propeller-aircraft samples had two fixed bars. A test caught a false match on GEAR, which is now outside the pipper search.
- **Damage**. Nine recorded encounters supplied 44 player hits and two hits on a B-17. Two distant flak encounters did not trigger fragments. Flight Deck follows the affected aircraft’s position and movement. Individual splinters and trajectories are an interpretation. A separate fixture placed the game’s bullet damage sprite over a live F-4 frame. It produced one canopy fracture, two label lines and the pipper. A natural head-on canopy strike and parallax on a physical headset remain unverified.
- **Crash**. A straight P-51 run retained the 3D view as the palette darkened, then showed the mission stats in the rebuilt interface. The observer test covered 161 recorded world updates. The new cockpit retains ownership of look keys during the fade, so a scripted F5 during the crash need not give the same raw VGA hash as an older host.
- **Speech**. The archive supplied 25 sample identities. During a timed menu entry the guest requested GREAT1. Substituting a short test clip changed only its time window, with an exactly silent tail. Substituting WELCOME1 instead left the whole recording byte-identical. A separate check of the native effects exercised overlapping sounds, gain masks and five rates from 8 to 96 kHz. See [the sound bank](Sound%20bank.md).

## Timed desktop run

With native audio and the 120 Hz target, the P-51 timing run on the release candidate used a hidden 1024 × 768 D3D11 window, 4× MSAA and a simulated 44.1 kHz sound device. Across 2,587 flight intervals, the mean was 120.0 presentations per second, the 99th percentile interval was about 10.5 ms and the longest was 13.79 ms. One interval exceeded 1.6 times the 8.33 ms target. There were 706 new world packets, 2,585 changed camera positions (1,879 between packets) and two held poses. All 2,582 adjacent back-buffer comparisons changed. Audio reported zero underruns, overflows and render skips. That sample used the final fragment sizing and preceded the adjustment to retain the cockpit on the first impact frame.

The game remains in charge of flight physics. The desktop thread reuses the most recent world data and can interpolate camera positions between game updates. A changed back buffer can include an instrument, lighting or camera change. It does not mean 120 new simulation steps per second. The timing run cannot establish scan-out, sound-card performance or headset comfort.

## Reproducing the checks

The [build notes](BUILD.md) describe the test host and key files. Run the game in an isolated profile with a copy of the original libraries. The host accepts `--trace` for the camera, instrument and damage counters, `--mix-trace` for audio events, and `--compare-pixels` for timed desktop back-buffer comparisons. The renderer can stall for screenshot readback, so timing and screenshot passes are separate. The final Windows installer was checked without installing over an existing copy.

