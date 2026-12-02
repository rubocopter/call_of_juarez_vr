# Controller profiles

These are the bundled defaults for Call of Juarez VR 1.0.0 on Windows
with SteamVR (OpenVR) and the original Call of Juarez (2006) in D3D9 mode.
The operator completed the campaign using PS VR2 Sense, the reference
controller profile. The other four profiles are experimental. Host tests
check their input routes and manifest entries. Hardware behavior can vary
with the headset, SteamVR driver and active binding.

The player ZIP includes offline instructions for gameplay, installation,
updates and recovery. [Gameplay Guide](GAMEPLAY_GUIDE.md) · [README.txt](README.txt)

## Default controls

L and R mean left and right hand. A directional stick click means tilt the
stick in the stated direction and press it in. Keep it tilted while holding
the click. A directional pad click means press the stated area of the
trackpad. A center click means press at neutral. On Touch and Index, the
directional clicks also deflect the movement or turn stick. On Vive wands,
touching the pad moves or turns, and off-center clicks can do both jobs.

| Action | PS VR2 Sense | Oculus / Meta Touch | Valve Index | HTC Vive wands | Windows Mixed Reality |
| --- | --- | --- | --- | --- | --- |
| Move (L) | L stick | L stick | L thumbstick | L pad touch | L stick |
| Turn (R) | R stick | R stick | R thumbstick | R pad touch | R stick |
| Crouch (L) | L3 | L stick center click | L thumbstick center click | L pad center click | L stick click |
| Focus / zoom (R) | R3 | R stick center click | R thumbstick center click | R pad center click | R stick click |
| Left-hand action / select with left pointer | L2 | L trigger | L trigger | L trigger | L trigger |
| Right-hand action / select with right pointer | R2 | R trigger | R trigger | R trigger | R trigger |
| Interact / left menu pointer binding | L1 | L grip squeeze | L grip squeeze | L grip button | L grip button |
| Kick / right menu pointer binding | R1 | R grip squeeze | R grip squeeze | R grip button | R grip button |
| Reload (L) | Square click | X | L A | L pad down click | L pad down click |
| Equipment wheel (hold L) | Triangle | Y | L B | L pad up click | L pad up click |
| Jump / menu accept (R) | Cross | A | R A | R pad up click | R pad up click |
| Alternate Fire / menu back (R) | Circle click | B | R B | R pad down click | R pad down click |
| Objectives / recenter (L) | Create | L stick up + click | L thumbstick up + click | L application-menu button | L application-menu button |
| Pause (R) | Options | R stick up + click | R thumbstick up + click | R application-menu button | R application-menu button |
| Left revolver flourish | Touch Square + left wrist flick | Unbound | Unbound | Unbound | Unbound |
| Right revolver flourish | Touch Circle + right wrist flick | Unbound | Unbound | Unbound | Unbound |

All five profiles bind tracked grip and aim poses and haptic output for both
hands. Sense, Touch and Index also bind optional finger poses. The WMR grip
uses the controller's raw tracking pose, so hand alignment still needs
hardware testing.

## What the controls do in context

SteamVR supplies the button, axis and pose inputs. Call of Juarez VR decides
which action applies in the current scene, and the game retains permission
for interactions, equipment, firing and progression.

- **Movement.** On foot, move with the left control and use a small deflection
  for slower movement. Toggle crouch with the left click or crouch physically.
  The right control turns in ordinary play. Choose smooth or snap turning in
  **Options > Game**.
- **Menus and prompts.** Aim either controller at a flat menu and press that
  hand's trigger to select. The pointer activates automatically. SteamVR still
  lists the left and right grip bindings as **Hold to point at menu with left
  hand** and **Hold to point at menu with right hand**. The right-hand Accept
  and Back controls also handle eligible game prompts. In immersive movies,
  a fresh Pause, Back, Accept or either trigger requests a skip when the game
  allows it. Some original tutorials show PC keys. With the original PC
  defaults, F means Interact and Z means Alternate Fire. Adapted prompts
  can show the active SteamVR input or the action name.
- **Objectives, recenter and pause.** Tap and release the left Objectives /
  recenter control before 800 ms in gameplay to show Objectives. Hold it for
  800 ms to recenter once. Press Pause to open the native menu. VR settings
  are in **Options > Game**. After pausing or using the SteamVR dashboard,
  release the buttons and center the sticks before resuming.
- **Equipment wheel.** Hold the left wheel control, point at a sector with
  the right stick or pad, and release the wheel control to confirm. Return
  the right input to center before releasing to cancel. Hands, Throw Weapon
  and the equipment slots are available through the wheel. The default layouts
  leave direct bindings such as Next/Previous Weapon, Quick Save/Quick Load,
  Logs, Lean, Walk and Run free for custom bindings. Save and Load are available
  from the native pause menu when the campaign permits.
- **Grips on foot and mounted.** Left grip handles Interact and can support an
  eligible right-held long gun. With the left hand empty, hold the grip near
  the fore-end and release to detach. Press right grip to kick on foot and
  hold it to gallop on horseback. At the matching hip, a fresh grip press can
  draw or stow that hand's pistol. Above and behind the shoulder, use left
  grip for the bow or right grip for the long gun. Release between gestures.
  On horseback the left movement input works the reins and the right input
  is rider free look.
  At a mounted Gatling, aim with the right stick or pad and fire with the
  right trigger.
- **Triggers and aiming.** Each trigger keeps the game's action for that hand,
  including contextual equipment. For the bow, aim with the left hand and
  use the right trigger to grab the string, draw and release. In manual reload,
  the empty hand's trigger picks up and releases ammunition. Focus toggles
  separately from Alternate Fire. Ray's concentration follows native holster
  and quickdraw rules. During a duel, the right stick or pad handles the
  duel's draw, raise and aim inputs alongside the tracked right-hand gesture.

## Motion features in the 1.0.0 player install

With manual reload installed, 1.0.0 includes Schofield motion reload and the
Winchester receiver reload. Start with the profile's Reload control. The
Schofield uses wrist gestures for ejection and closure. On an eligible
Winchester, the empty support hand can prepare the next round during the
receiver animation. **Options > Game > VR manual reload > Off** selects
conventional reload. For weapon-specific sequences and manual reload settings,
see the [Gameplay Guide](GAMEPLAY_GUIDE.md).

The native-stereo player install also includes revolver flourish and an
experimental throw gesture for the right-held dynamite stick. Use a backswing
followed by a forward swing. The ordinary right-trigger throw still works.
For an eligible idle revolver on Sense, rest your thumb on left
Square or right Circle for the matching hand. Settle the wrist, then flick
up or down to spin in that direction. Settle again before repeating. Reload,
Alternate Fire and trigger presses take priority. Sense is the only bundled
profile with the flourish touch actions assigned by default.

## Restore or select a binding in SteamVR

1. Connect both controllers and start SteamVR. Launch the installed game in
   D3D9 mode so the mod can register its actions. Open the SteamVR dashboard,
   then **Settings > Controllers > Manage Controller Bindings**.
2. Select the running **Call of Juarez** application and check **Active
   Controller**. To restore the layout SteamVR gets from the mod for that
   controller type, set **Active Controller Binding** to **Default**.
3. To pick a listed layout explicitly, use **Custom > Choose Another** when
   available. Look under **Official Bindings** or **Default Bindings** for the
   matching bundled name below, then choose **Select this Binding** if shown.
   Preserve any personal edits you still use before replacing the active
   binding. If the matching listing is absent, try **Default** with the correct
   controller type active.
4. Close the dashboard, release the buttons and center the sticks. Test the
   pointer and Pause before resuming play. If the layout still looks wrong,
   close the game normally, use **Prepare play session** in the launcher and
   relaunch with SteamVR running.

| Controller type SteamVR reports | Bundled binding name | Default file |
| --- | --- | --- |
| PS VR2 Sense (`playstation_vr2_sense`) | Call of Juarez VR - PS VR2 Sense | `psvr2_sense.json` |
| Oculus / Meta Touch (`oculus_touch`) | Call of Juarez VR - oculus_touch (experimental) | `oculus_touch.json` |
| Valve Index (`knuckles`) | Call of Juarez VR - knuckles (experimental) | `knuckles.json` |
| HTC Vive wands (`vive_controller`) | Call of Juarez VR - vive_controller (experimental) | `vive_controller.json` |
| Windows Mixed Reality (`holographic_controller`) | Call of Juarez VR - holographic_controller (experimental) | `holographic_controller.json` |

For **Quest**, start SteamVR through your PCVR connection before launching
the game. In Virtual Desktop, use its SteamVR route. Use the Touch column
when SteamVR reports Oculus / Meta Touch. A driver or streaming setup that
reports a different controller type can select a different default.

The installer supplies `payload/cojvr_openvr_input/actions.json` and the
five JSON files in its `bindings/` folder. The game loads
`cojvr_openvr_input/actions.json` from its installed game directory. SteamVR
lists the mod's actions under **Global VR controls** and **Gameplay**. Use
SteamVR's binding editor for personal changes so the package files remain
available for verification, update and recovery.
