# The six virtual cockpits

Start with the P-51, look over your left shoulder, then try the same view in the MiG-21. The Mustang's wing runs nearly straight out from the cockpit. In the MiG you'll need to look further aft to see the delta wing. In the Phantom, look for the upward bend in the outer wings and the downward angle of the tailplane.

On the desktop, hold the right mouse button to look around or the middle button to lean. Use the wheel to move your head forwards and back. **F6** looks down at the controls. **Home** takes you back behind the sight. [XR.md](XR.md) covers the headset view.

## Flying from the seat

The throttle is on your left. The stick sits between the pedals and your seat. The gear handle has a little wheel on it, the flap lever has a flat grip and the brake handle has a red knob. The **G**, **F** and **B** switches below the main panel operate those same three functions. The other switches around the cockpit are decorative.

Flight Deck takes the instrument readings, lights and ammunition count from the running game. Each model samples the live panel, including its own sight display or radar where fitted. [Instruments.md](Instruments.md) explains how the readings are recovered and when the original graphics show through.

The 3D controls and the surfaces you can see through the canopy are visual guides. The stick follows the pilot's commands. The pedals and rudder normally follow a fraction of the roll input. An individual pedal command overrides that movement. The throttle and the positions of the gear, flaps and brakes follow game data when available. The handles and auxiliary switches share the same position values. Their travel is smoothed between updates.

Looking back in a turn, you'll see one aileron rise while the other goes down. The two flaps lower together. A forward stick command lowers the trailing edge of the horizontal tail. The F-4 and MiG-21 models pivot the whole horizontal surface. The angles and lever travel are estimates for the animation. Air Combat still calculates the flight, damage, weapons and control response.

## How the artwork fits

The artist's starting point was Air Combat's forward view. The panel, sight and canopy follow a separate set of outlines for each aircraft. The control layout below the panel is shared so that the same reach finds the same control in every seat. The side consoles, seats, rear equipment, wing sections, markings and tail shapes are interpretations for this view. The models cover the surfaces a seated pilot can see. An unrestricted external camera could reveal unfinished or open surfaces.

In `mustang.h`, the pilot's eye is the origin. All dimensions are in metres. Positive X goes to starboard, Y goes up and Z goes forwards. The main instrument panel is about 655 mm ahead of the pilot. On the Mustang the top of the reflector glass is closer, at 439 mm. That difference makes the sight move across the panel as you lean.

The function `px(u,v,z)` places a point at depth `z` on the line through a pixel in the 320 × 200 picture. It uses the following projection.

```
x = (u - 160.5) × z / 200
y = (67.5 - v) × z / 166.667
```

The two divisors account for the 4∶3 display of the original VGA picture. Once placed, the fixed parts stay put in the aircraft. Each eye gets its own perspective.

## Working on the models

`mustang.h` holds the shared modelling tools, common interior and Mustang panel. `fleet.h` assembles the six types and builds the moving parts. The game identifies the aircraft by number.

| Model | Game ID | Artwork |
| --- | ---: | --- |
| P-51 Mustang | 51 | p51 |
| Fw 190 | 90 | fw190 |
| F-86 Sabre | 86 | f86 |
| MiG-15 | 15 | mig15 |
| F-4 Phantom | 4 | f4 |
| MiG-21 | 21 | mig21 |

The renderer samples the live panel as texture 1, the Photo plate as texture 2, the aircraft skin as texture 4 and the material sheet as texture 6. Each uses a 320 × 200 coordinate range. The material sheet contains painted metal and crinkle enamel across the top, brushed metal and worn leather across the bottom. Keep replacement Photo artwork aligned with the original apertures. A change to a dial centre or radius needs matching coordinates in the gauge code and in `fleet.h`.

Call `fleet::build` on an empty face vector and keep its final size. Before each control update, resize the vector to that fixed count. Then call `fleet::move` to append the articulated parts. Rebuild the fixed mesh when the aircraft changes. Across the six models, the moving section contains 788 to 814 faces. The wing mesh ends at each hinge so a deflected aileron doesn't leave a second fixed copy behind.

Roll, pitch and rudder range from −1 to +1. Positive values mean right stick, forward stick and right pedal respectively. Throttle, flap, gear and brake travel run from zero to one. The renderer clamps the travel of the throttle handle at full power. `fleet::target` returns the grip position and picking radius. `fleet::auxiliary` returns the three secondary switch positions in gear, flap, brake order.

To check a change, compare the centred dials and ammunition count with the Photo view. Lean across the sight, look down at the switches and pedals, then look back along the wing while commanding a turn. Check both ends of each control's travel.
