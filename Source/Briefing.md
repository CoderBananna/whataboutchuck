# Flight Deck 6.4.1 · Briefing screens and map

The DOS program still handles the aircraft question, mission choices, flight settings, film files and debrief. Flight Deck reads the displayed text, selection marks and button locations. It draws a new 1280 × 800 surface with Windows fonts and vector graphics. The original program decides which choices are valid and how to advance the mission.

## Historic campaign

Choose **C** for the campaign or **1** for ordinary historic missions. The original mission table contains 17 Second World War, 16 Korean War and 17 Vietnam War records. The counter on the board is the number of Ace marks. The mission picker follows the original availability test, which is separate from the count. A pilot can open later missions without a perfect run of marks.

The host reads the original table and preferences when entering campaign mode and restores the ordinary ones on return. It saves the campaign in HIST47.DAT. A good prior copy goes to HIST47.BAK when a score changes. An existing DOS table with locked missions can seed the first save. A repeat flight never removes an earned Ace mark. Each file has an eight-byte signature, 50 game bytes and a four-byte checksum. An unreadable pair blocks the campaign and leaves the files alone.

During a campaign the host suppresses Invincible, Unlimited Ammo, Easy Landings, No Blackout, Target Info and the four Help windows, including the automatic Target Info request. Easy Aiming stays available if the game is using keyboard or mouse controls. That exception follows pages 23 and 25 of the DOS manual. The host does not clear the game's Help-used flag or assign successes.

Click the war and the mission, then use Tactics or OK. The controller trigger selects the same buttons. The interface checks that a row is available and has become the current selection before sending Enter.

## Controls

Use the arrows and Enter to select a mission. On pages with several buttons along the bottom, Tab moves the game's pointer and Space clicks. For example, after a historical mission you can move the pointer to **Stats**, press Space, then use **Debrief** to read the advice again. The amber button normally marks the default action for Enter. The pointer can be somewhere else.

On **Create mission**, click the full stop or press the full-stop key to end the list of aircraft and choose pilot skill. The decimal key on the number pad works too. Select **and** to add another group. The button caption and the short note underneath it distinguish the two options. The shortcut only operates while the full-stop button is available, so you can still type a decimal point in the startup quiz.

The desktop pointer and tracked controller rays intersect the same 3D card. The recognised button edges supply the hit areas. In 6.4.1, choosing **Create mission** from the hangar and picking an item on its cards each send one mouse click to the original game. The host waits for the pointer to appear inside the intended button, then parks it off the text. This also applies to the full-stop shortcut. Arrow keys, Tab and Space still work if you prefer the keyboard. Other menus can still send navigation keys and check the highlight before confirming a choice. A change of page, loss of focus or manual navigation cancels the pending choice.

On recognised historical and custom result screens Esc activates Done. Press Esc in flight for the menu bar. The small turquoise boxes show enabled options. Press F9 for the map, use + and − to change scale and press F1 to look forward again. The aircraft symbol blinks as it does in the game. On the film browser, use the up and down arrows to choose a saved reel and Enter to load it.

## How the display is built

The English disk libraries contain three useful DeluxeFont strips. The two proportional fonts carry most headings and paragraphs. The small 4 × 6 face covers the aircraft figures, dates, map labels and film controls. The reader in `briefing.h` expands the font data from the local libraries, checks the sizes and searches for complete sequences of matching columns. The original images stay out of the output surface.

Test Flight offers six fighters. Tactics draws both opponents from the expanded aircraft collection with a separate depth buffer. Historic briefings can show up to three aircraft identified in the mission text. Inspect aircraft includes all eighteen game types and the X-1.

The F9 navigation chart uses the original geographic records and live projection data. Roads, rivers, relief, bases and waypoint symbols are drawn at the new resolution. The heading-up Shift + 1 inset has independent range and returns. See `chart.h` for the two readers. The menu layer takes precedence if the pilot opens the toolbar over the map.

## Limits and checks

Recognition depends on the English edition and the active palette. The game pointer can cover part of a word. A fade or an unfamiliar dialogue can leave text incomplete. Some glyphs, particularly O and 0, share shapes. When Show startup quiz is on, the card displays the question and typed input. With it off, the host handles the prompt before the card reader sees it.

Desktop checks included the aircraft question, both kinds of mission setup, aircraft comparisons, historical and custom results, the flight menus, film files with and without saved reels and the F9 map at several zoom levels with flight information on and off. These checks used captured frames and keyboard input. They do not establish coverage of every mission, pointer position or hardware configuration.

