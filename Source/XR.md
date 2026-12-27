# OpenXR in the virtual cockpit

Connect your headset and tick **OpenXR headset and controllers** in the launcher. This selects the 3D cockpit for the session. Start a flight in any of the six flyable aircraft. With Hangar 47 switched on, the headset starts at the activity menu after the aircraft question. With it off, the first supported 3D view starts the headset. Sit where you want the pilot's head to be, look straight ahead and press **Home** to set the centre. You can do that again during the flight. When the headset is running, the title bar says **XR active**.

Flight Deck uses the active Windows OpenXR runtime. If the window reports **XR no active runtime** or **XR no headset**, check that the headset is connected and its OpenXR runtime is active, then restart the flight. If it reports **XR waiting for tracking**, the runtime hasn't supplied valid head and eye poses yet. The desktop view keeps running independently.

## Sight, readouts and moving windows

The gun cue is collimated through the reflector. Each eye sees it through its own part of the glass. Target symbols follow the selected object in the outside world. Flight figures, including the weapon and ammunition when displayed by the game, follow the viewing direction. Change weapon with the square brackets and toggle Flight Info with Ctrl+F.

Outside Historic campaign, open Map, Envelope, Target and Yeager with Shift+1 to Shift+4. Point at a visible window and hold the grip to reposition it. Release to save it. Use the return arrow on a title to reset one, or Shift+Home to restore the lot. On desktop, drag the title with the left mouse button. The ray tests used simulated controllers. Check eye alignment, comfort and reach in a real headset.

## In the seat

Check that both eyes can read the four Shift + 1 to Shift + 4 windows independently and together. Confirm the lock diamond over the nose, then move your head past the edge of the sight. Test the handle with each hand in a disposable test flight. The desktop drag test does not establish physical reach or headset comfort.

## In the hangar

Point a tracked controller at the board, map, workbench, Mustang or projector and press the trigger. Release between choices. The X-1 is available for inspection. The opening picture is a still. The original setup screens appear on a projection with directional buttons, Esc, Enter and Space. Use the keyboard for text. To review a saved flight, pick up the reel, load the projector and choose a file. The Seat button requests the forward camera. Squeeze the grip or press Tab to get back.

## Using the controllers

Look down or press **F6** to see the controls. Aim the pointer at a control and squeeze the trigger or grip. Release both to let go. You can hold the throttle in one hand and the stick in the other. A controller that supports only the OpenXR simple profile may have a select button without a separate grip.

| Control | What to do |
| --- | --- |
| Eject | Grip the striped handle between your knees and pull upwards about 10.5 cm. The desktop equivalent is an upward drag of 84 pixels. A tap does nothing. This is a common control on all six types. |
| Stick | Hold the handle and move your hand left or right, forwards or back. |
| Throttle | Hold the lever and push forwards to add power. Pull back to reduce it. Flight Deck sends the game's numbered power settings. In the F-4 and MiG-21, pushing beyond full travel selects the extra setting on **6**. |
| Pedals | Hold the left or right pedal. If the stick is in the way, aim from beside it. The pedals share the game's left and right steering input with the stick. There isn't a separate analogue yaw axis. |
| Gear, flaps and brakes | Squeeze once on a lever or use the three smaller switches marked **G**, **F** and **B** on the lower panel. Release before toggling it again. |

In the 3D cockpit, **F1** looks ahead, **F2** looks back, **F3** and **F4** look left and right, **F5** looks up and **F6** looks down. **Home** also clears a selected view. When using the mouse, press **Ctrl + F10** if you need to release it, then left-click or left-drag the same controls.

Flight Deck uses the original flight inputs. In joystick mode it can send analogue stick positions. In keyboard mode the same movement presses or releases the game's keypad directions. Let go of the trigger and grip after getting into the cockpit, regaining tracking or pressing **Home**. That way you won't accidentally operate a switch when a pointer comes back.

The game polls a snapshot of the last tracked positions. Each ray uses the same predicted display time and neutral head position as the two eyes. The controller worker reads trigger and grip as analogue inputs. A control registers as pressed at 60 per cent and releases at 40 per cent. The worker also accepts a digital click. A requested pulse lasts 24 milliseconds on hardware that supports vibration.

Cockpit input stops when you leave the 3D view, when OpenXR loses focus or when tracking is lost. A sample more than 150 milliseconds old also releases the controls. No controller actions are sent to other applications. The bindings cover the [Khronos simple, Oculus Touch, Valve Index, HTC Vive and Microsoft motion controller profiles](https://github.com/KhronosGroup/OpenXR-Docs/blob/main/specification/sources/chapters/semantic_paths.adoc).

## Display rate

Selecting **60 Hz** for the desktop leaves the headset's display rate alone. If you select **90 Hz** or **120 Hz**, Flight Deck checks that the active runtime offers that rate through [XR_FB_display_refresh_rate](https://github.com/KhronosGroup/OpenXR-Docs/blob/main/specification/sources/chapters/extensions/fb/fb_display_refresh_rate.adoc). It requests the selected rate only while the session has focus. When focus ends it tries to restore your previous rate. If the runtime has already switched to a third rate, Flight Deck leaves that change alone.

The diagnostic text distinguishes the requested rate from the rate the runtime reports. If the runtime doesn't report it, the predicted figure comes from OpenXR's display period. Neither figure measures how many new scenes the DOS game can draw each second. A rate request can be declined.

## How the two views work

The host starts the worker in `headset.cpp` when the first supported 3D frame is available and OpenXR has been requested. Automated DOS replay mode leaves it off. The headset thread receives an immutable snapshot of the latest scene via `visor.cpp`. It samples the interpolated camera and aircraft motion at a shared time for both eyes. Each eye uses the latest pose available to the OpenXR worker. It can draw a held world with a newer head pose between DOS frames. Moving your head doesn't steer the aircraft or change the simulation clock.

The worker requests primary stereo and the Khronos D3D11 extension. It matches the adapter identifier supplied by the runtime, uses Direct3D feature level 11.0 or higher and creates separate single-sample, single-slice swapchains for the two eyes. It passes the requested colour format to the renderer because the underlying D3D textures may be typeless. The preferred formats are sRGB RGBA8 and BGRA8, followed by their UNORM equivalents.

At the predicted display time, OpenXR supplies the eye positions, orientations and four field-of-view angles for each eye. The worker subtracts the neutral head position, applies the inverse neutral orientation and converts the result into metres with X right, Y up and Z forward. The renderer uses each eye's own signed field-of-view tangents. The submitted projection layer retains the runtime's original poses in local space. The headset's eye spacing comes from the runtime.

The worker submits an empty frame during standby or when tracking data is invalid. It releases acquired images after a successful wait and drops the renderer's D3D references before destroying the swapchains. Closing the game requests session exit and joins the worker. A runtime disconnect ends the headset session. Restart the flight to connect again.

## Build and checks

Compile `headset.cpp` separately with `headset_input.inc` beside it and the bundled Khronos headers. Link the Windows x64 loader in `Engine/openxr_loader.dll` and the system libraries `d3d11`, `dxgi` and `ole32`. The shader renderer also needs `d3dcompiler`. The Khronos licence is in `openxr/LICENSE`.

The Windows build compiled and linked against the loader. A private test used simulated OpenXR calls and Microsoft's D3D11 software rasteriser. It exercised initial centring, a 90-degree head turn, leaning, a second centre, standby, missing tracking, a swapchain timeout, a failed wait for the second eye image, renderer failure, disconnect and normal shutdown. It also exercised the no-runtime and no-headset paths. In the stereo test, a triangle one metre ahead appeared about 8.25 pixels apart in two 256-pixel-wide images with a simulated eye spacing of 64 mm and a 90-degree horizontal field of view.

The simulated controller test checked both hands, grip and trigger, a vibration request, loss of tracking and focus, returning to the cockpit while holding a trigger, and stale input expiry. The simulated runtime accepted a switch from 72 to 120 Hz and back twice. A separate test confirmed that an unsupported 90 Hz setting left the rate alone.

We checked the cockpit input code with simulated hands and a keyboard event recorder across all six aircraft. A combined test passed the simulated headset readings through that same cockpit code. One hand held the stick while the other worked the throttle. Losing tracking released the steering key. Leaving the cockpit dropped both grips, and holding the triggers through the change of view didn't pick up either control on the way back in.

No physical headset or active OpenXR session was used for those checks. GPU selection on a real runtime, controller bindings, vibration, available refresh rates, optical alignment, tracking latency, frame pacing and comfort still need a headset test.


## Looking over a wing or under a canopy

In the F-4, look down and slightly aft along the leading edge. Select AIM9 and fire. The outside view and the headset use the same stores. The game picks a side, so the first shot can leave the opposite wing. With the MiG-21 look further back along the delta wing.

Pull the striped handle or press Shift+E. Once the game confirms the jump, Flight Deck follows the pilot rather than the aircraft. Turn your head to follow the risers up to the vent or look down at the harness and boots. On a monitor use F5, F6 and F1, or hold the right mouse button and look round. The gloved hands are part of the model. The game controls deployment and descent. The canopy does not have steering controls. These views have desktop replay coverage. Check physical tracking, reach and comfort in a headset.
