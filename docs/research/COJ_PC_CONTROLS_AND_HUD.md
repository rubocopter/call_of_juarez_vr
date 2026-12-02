# Exact CoJ PC controls and gameplay HUD

These findings apply to the reference Steam Call of Juarez (2006) PC build.
Executable SHA-256:
`5EC9215E1BBDA4BE0662BEE4DF696DF35577196792CD76570DFF49F18BF109EE`.
Original `code.pak` SHA-256:
`F9DB47C166E03F23E37CBCDFD5344E4AD4C5C9134F35E8F6DCDF66DB7E71CE12`.

## Research map

This page retains the shared entry point and the sections listed below. Detailed native findings are organized by ownership. [Validation](../VALIDATION.md#current-state) owns current physical verdicts and [Roadmap](../ROADMAP.md) owns priorities. Earlier candidate descriptions retain their original evidence scope.

- [Native campaign action ownership](COJ_CAMPAIGN_ACTIONS.md)
- [Native gameplay HUD and feedback ownership](COJ_GAMEPLAY_HUD.md)

## Authoritative sources

The shipped official `Manual.pdf`, printed pages 10-14 (PDF pages 12-16),
describes PC defaults, HUD and character-specific mechanics. The shipped
`InputSettings.GetActionName`, `GetDefaultSetting`, `IsActionEnabled` and
`m_aSettingsForMenu` establish the executable action catalogue. The saved
`settings.dat` establishes user bindings; `Controller.scr` only records mouse
sensitivity in the inspected configuration. User bindings can differ from the
manual and are not a new game contract.

The current VR path is independently established by `GameplayInputState`,
`assets/openvr/actions.json`, the Sense binding, OpenVR action polling and
`BuildCoJGameplayActionValues`. Third-party Steam Input layouts are not PC
defaults or evidence that an action exists in this build.

## Complete native catalogue and logical VR intents

There are 48 action slots. The ordinary controls menu enables 43: all except
8, 28, 36, 37 and 38. Developer-key mode can additionally enable 36 and 37.
An unused slot, hidden action or unassigned toggle must not be mistaken for a
missing mandatory campaign button. PC keys below are official defaults; rows
outside that manual are explicitly marked.

| ID | Native action / PC meaning | PC default | VR logical intent |
| --- | --- | --- | --- |
| 0 | Look up | unassigned | tracked HMD; no digital look intent |
| 1 | Look down | unassigned | tracked HMD; no digital look intent |
| 2 | Turn left | unassigned | adapter smooth turn; ordinary native look action neutral; duel mouse route separate |
| 3 | Turn right | unassigned | adapter smooth turn; ordinary native look action neutral; duel mouse route separate |
| 4 | Forward | W | move.y positive |
| 5 | Backward | S | move.y negative |
| 6 | Strafe right | D | move.x positive |
| 7 | Strafe left | A | move.x negative |
| 8 | Show map, hidden from ordinary menu | not a documented PC control | absent; O is action 32 |
| 9 | Left mouse / left-hand weapon action | left mouse | fire_left (original LMB semantics) |
| 10 | Right mouse / right-hand weapon action | right mouse | fire_right (original RMB semantics) |
| 11 | Jump | Space | jump |
| 12 | Lean left | Q | lean_left, custom only; physical lean remains camera translation |
| 13 | Lean right | E | lean_right, custom only; physical lean remains camera translation |
| 14 | Walk | Shift | walk, custom only; default retains analog magnitude |
| 15 | Toggle walk | unassigned | absent |
| 16 | Crouch | left Ctrl | crouch: VR toggle OR physical height |
| 17 | Toggle crouch | unassigned | native persistent toggle deliberately unused by VR |
| 18 | Horse gallop / multiplayer run | Caps Lock | run: contextual shoulder while mounted |
| 19 | Toggle horse gallop / run | unassigned | absent |
| 20 | Toggle alternate fire | Z | alternate_fire |
| 21 | Select rifle / long weapon | 3 | equipment_select[2] / SelectRifle |
| 22 | Select right pistol | 2 | equipment_select[1] / SelectPistolRight |
| 23 | Select left pistol | 1 | equipment_select[0] / SelectPistolLeft |
| 24 | Select dynamite | 4 | equipment_select[3] / SelectDynamite |
| 25 | Select Bible (Ray) / whip (Billy) | 5 (manual labels whip) | equipment_select[4] / SelectContextualTool |
| 26 | Select bow | 6 | equipment_select[5] / SelectBow |
| 27 | Discard weapon | Backspace | discard_weapon / ThrowWeapon |
| 28 | Switch weapons, hidden from ordinary menu | not a documented PC control | absent; distinct from next/previous |
| 29 | Hands / fists (native availability gates) | 0 | hands |
| 30 | Contextual action / execute active trigger | F | interact |
| 31 | Reload | R | reload |
| 32 | Show objectives | O | objectives |
| 33 | Show dialogue and hint logs | L | logs, custom only |
| 34 | Quick load | F8 | quick_load, custom only |
| 35 | Quick save | F5 | quick_save, custom only |
| 36 | Unnamed/developer slot | not a documented PC control | absent |
| 37 | Cheat menu/developer slot | not a documented PC control | absent |
| 38 | Bullet-time slot, hidden from ordinary menu | not a documented PC control | absent; native weapon-state concentration |
| 39 | Kick | C | kick: contextual shoulder on foot |
| 40 | Focus / squint | X | focus: direct VR toggle; magnification observes native squint |
| 41 | Multiplayer statistics | Tab | absent |
| 42 | Multiplayer chat | Y | absent |
| 43 | Multiplayer team chat | U | absent |
| 44 | Multiplayer team/class selection | T | absent |
| 45 | Multiplayer voice | V | absent |
| 46 | Next weapon | mouse wheel up | weapon_next, custom only |
| 47 | Previous weapon | mouse wheel down | weapon_previous, custom only |

The manifest retains thirty gameplay inputs, including the weapon-radial input
and optional custom campaign actions. The adapter supplies thirty-three native
values. Native selection retains final ammunition/reload/context authority;
the wheel observes owned inventory and cached permissions without selecting
anything during highlighting. Hidden/developer and multiplayer text/voice
actions remain outside the default campaign layout.

Native action IDs are not `Attack` hand indices. Exact
`PlayerController.ExecuteInput(IFLjava/lang/Object;)V` converts action 10 to
`ApplyAttack(0, pressed)` and action 9 to `ApplyAttack(1, pressed)`.
`ArmedPlayerBeing.Attack(IZ)` then first tries that hand, 0/right or 1/left,
and can retry the opposite hand. Equating action 9 with `Attack(0, ...)`
physically inverted the VR triggers. The adapter now preserves the complete
controller conversion: R2 -> action 10 -> hand 0, L2 -> action 9 -> hand 1.
For a locally tracked
firearm operated with one hand, the exact `CanAttack(II)Z` prefix now rejects
that opposite-hand retry. Own-hand attacks, native two-hand operation, tools,
missing tracking caches and forced-network attacks retain native eligibility.
Host JNI checks include this downstream conversion. Corrected right-pistol and
empty-left-trigger ownership is operator-accepted; left/dual firing and native
two-hand/tool contexts retain separate physical gates.

The operator subsequently observed L2 firing a right-owned Remington with its
left slot empty. That rifle is natively two-handed, so the one-hand CanAttack
prefix deliberately does not reject the original opposite-hand retry. The CoJ
adapter now filters ordinary L2 after non-fire equipment dispatch for stable
right actual/desired/active exact Winchester, Remington and SawOff owners with
empty left slots. This does not depend on acquiring physical support or on an
idle/reload pose. Failed native ownership reads withhold ordinary L2 as well.
R2 and the original CanAttack rules remain unchanged; unrelated weapon classes
retain their native route. A consumed physical L2 hold stays consumed through
weapon/input loss until a fresh available release. The separate bow consumer
still synthesizes its native shot channel afterward from its own R2 gesture.
These changes have host coverage; absence of accidental Remington shots and
physical recovery still require the bounded visor retest.

A standalone shipped-Java fixture executes the unchanged `ExecuteInput`,
`ApplyAttack` and `ApplyAttackState` bytecode against inert engine/player stubs.
The formerly inverted request fails the right-hand assertion; action 10 reaches
hand 0 and action 9 reaches hand 1. This establishes controller routing only,
without game initialization or physical firing acceptance.

`Data/InputActions.def` incorrectly labels quick save and quick load with the
same ID 33. The shipped class identifies 33 as logs, 34 as quick load and 35 as
quick save. Do not build new mappings from that duplicate definition.

### Default Sense controls

The [player controller guide](../../release/CONTROLLER_PROFILES.md) lists all
five layouts. The OpenVR binding supplies physical state and
GameplayControlMapper resolves wheel ownership and direct
toggles on the game owner. Only the CoJ adapter translates logical intents to
native IDs. No keyboard settings or OS-global key/mouse injection is introduced.
The host-side action-asset test requires these shipped Sense input paths to be
exact, with no duplicate routes or unlisted default inputs. It does not verify
user-customized SteamVR bindings or physical controller behavior.

| Sense | Gameplay |
| --- | --- |
| Left stick | head-relative movement; small deflection gives native analog slow movement |
| L3 | on-foot crouch toggle, merged with physical crouch |
| Right stick | proportional smooth turn; mounted Cannon uses continuous horizontal/vertical aim; prepared duel uses native draw/raise/aim instead |
| R3 | Focus toggle; XR magnification follows real native squint |
| L2 | original LMB / left-hand action |
| R2 | original RMB / right-hand action; native stationary Cannon: fire through action9; exact left-held bow: approach string, grab, retract and release |
| L1 | Fresh nearby grip supports an admitted idle right rifle; hold to retain two-hand aim, release to detach. Else Action / contextual F from the left Sense aim ray; fresh grip at the left virtual hip toggles its pistol, above/behind the left shoulder toggles the bow during admitted ordinary gameplay |
| R1 | fresh Kick press on foot; fresh grip at the right virtual hip toggles its pistol, above/behind the right shoulder toggles the rifle; hold Horse run / gallop when mounted |
| Square | Reload; opens/closes an admitted exact revolver session when manual reload is enabled |
| Cross | Jump |
| Circle | Toggle alternate fire |
| Circle touch / Square touch + wrist flick | With the optional revolver flourish enabled, rest the thumb on Circle for the right revolver or Square for the left. Settle the wrist, then flick up or down for one turn in that direction. Leave the thumb in place and settle again before repeating. The ordinary click and trigger actions have priority. |
| Triangle | hold weapon/equipment radial; release to confirm or cancel |
| Create tap | Objectives, decided on release before 800 ms |
| Create hold | Recenter VR once at 800 ms; release cannot also send Objectives |
| Options fresh press | Pause / native Escape; VR preferences are in native Options > Game |

Triangle has no modifier or tap action. Hands and Throw are wheel sectors only
by default. Current source retires the held-Options quick editor; holding or
releasing Options adds no second action. Native menu ownership and the presenter's
available-release fence remain distinct. This post-.5 change is host-tested only.
Manual reload defaults on for fresh public installs and preserves the installed
choice on updates; developer candidates explicitly select `-ManualReload`.
Fresh Square prepares an admitted exact revolver with empty support, as listed
in [the profile table](COJ_RELOAD_PROFILES.md#exact-revolver-profiles).
The free-hand **trigger**, not Grip,
picks up a cartridge at waist and releases it near the weapon to insert one
native round. Square again or armed trigger closes; release before firing or
reopening. Scoped headset acceptance covers sustained waiting, tracked hands,
successive loading, insertion-only haptics and exercised menu/weapon recovery.
Cartridge contact/occlusion, precise chamber loading, mirrored/Frontier contexts
and broader recovery remain open.

Without this opt-in, the retained hybrid trigger journey requests native reload;
the Peacemaker/Frontier paced extension limits each natural completion to one
round and has bounded live continuation evidence. Native animation still takes
the hands in that legacy route. Schofield retains whole-clip behavior.
No VR ammunition replica is maintained in either route. See
[manual acceptance](../VALIDATION.md#persistent-manual-reload-candidate) and
[exact reload ownership](COJ_RELOAD_OWNERSHIP.md).

Next/previous weapon, logs, quick save/load, digital lean and explicit
Walk retain native keyboard and optional custom logical routes, with no default
Sense binding. Quick Load has no default controller gesture.

| Direction | Logical action | CoJ native route |
| --- | --- | --- |
| Up | SelectRifle | action 21 / PC 3 / long weapon |
| Up-right | SelectBow | action 26 / PC 6 |
| Right | SelectPistolRight | action 22 / PC 2 |
| Down-right | SelectDynamite | action 24 / PC 4 |
| Down | Hands | action 29 / PC 0; native fists/holster semantics |
| Down-left | ThrowWeapon | action 27 / Backspace; distinct from Hands |
| Left | SelectPistolLeft | action 23 / PC 1 |
| Up-left | SelectContextualTool | action 25 / PC 5; Bible for Ray / whip for Billy |

The kWeaponRadialActions table is shared by intent resolution and presentation
ordering. Native inventory stays in semantic channel order; the adapter remaps
labels, ownership and permissions into clockwise spatial order for the renderer.
Slot 5 is demonstrated by the shipped action catalogue and inventory type 3.
The reader distinguishes a WeaponWhip instance from the Bible in that same
slot. No separate invented Bible action exists.

Triangle opens the wheel on its first eligible held sample. Right-stick
highlighting emits no native command, including while crossing Throw. A single
logical equipment command is emitted on an available Triangle release with
a valid highlighted sector. Center or unavailable/invalid stick cancels.
The retained 0.65 deflection threshold engages selection; 0.55 disengages it,
providing 0.10 radial hysteresis. A selected sector retains its highlight until
the angle exceeds its 22.5-degree half-width by 5 degrees. Unobserved inventory
shows disabled sectors; owned/permitted selection still requires a valid native
snapshot. A denied highlight cannot execute merely because permission recovers;
center or another sector starts a fresh gesture.

While open, the wheel consumes digital gameplay buttons and all right-stick
turning. It retains established manual crouch/Focus state and left-stick movement.
On closing, held buttons must release before gameplay resumes. Turning stays blocked
through the closing sample and subsequent deflected samples until an available
finite right stick returns inside radius 0.25. Ordinary smooth turning then uses
the time-based runtime policy; the retained snap helper is not the default.

Menu/UI owns shared buttons before the wheel: Cross Accept, Circle Back,
L2/R2 tracked-hand pointer selection and Options native pause/navigation.
Gameplay actions and Triangle radial are suppressed in a native blocking UI.
Unavailable controls do not count as releases. Menu/loading/dashboard/tracking
loss and presenter context generations clear held gameplay and manual toggles;
reacquisition requires an actual available release. Native special states retain
their own eligibility after these context gates.

Create resolves at the presenter sample rate with a monotonic clock. A short
gesture becomes an Objectives event only on release; a hold becomes one Recenter
event at 800 ms, or on release if the threshold fell between samples. Events
survive faster presenter polling through the tracking mailbox. Gameplay owns
Objectives delivery: menus and the open wheel consume it. Input/focus/dashboard/
pose loss cancels the gesture and any undelivered mailbox tap, and requires
release before restarting. The game-side retry queue also cancels generated
Objectives when the Create source becomes unavailable; optional held Objectives
retains edge semantics.

L3 keeps a neutral manual toggle and merges it with physical crouch through
native action 16. Action 17 is not suitable here: ToggleDuck flips persistent
m_bToggleDuck, clears toggle-run/walk, and has no release undo; physical
Duck(true) clears that latch. VR action-16 ownership remains releasable at
context loss. The camera accounts for overlapping native and tracked descents
when L3 is active.

Synthetic manual and physical Duck require a fresh known on-foot owner. Native
action 16 shares the category-1 target chain with HorseController, whose inherited
Duck can make Horse.CanRun reject gallop. Mounted or unobserved player state
therefore neutralizes VR Duck and suppresses physical crouch-height compensation;
ordinary tracked HMD translation remains active. Mount/dismount resets the
manual latch through the existing controller-owner boundary. Desktop/native
input keeps its original route. This is separate from proving horse behavior
or view comfort during a manual campaign run.

R3 changes only native action 40. Optical magnification remains derived from
the real cached m_fSquintFactor and m_fCurrentMaxSquintZoom, including native
decay after Focus release; a rejected logical request cannot invent a zoom
factor. There is no second R3-controlled magnification latch. A stable actual/
desired bow additionally combines cached squint with native module/BulletTime
concentration using `squint + concentration - squint * concentration`, including
concentration while Focus is released. The cache reader rechecks weapon/module
identities and invokes no native zoom update or parameter factory. This extension
is host-tested only. The exact scoped Winchester now has a separate passive
parameter-cache/default-camera reader, reproducing native scope visibility and
camera-normalized magnification. Copied scene-eye separation is divided by zoom
about the physical binocular centre to preserve displayed disparity. One common
aim shift references the verified weapon ray without replacing each headset's
asymmetric principal point. Scope scene yaw/pitch now derives only from the
verified rifle ray in the compensated tracking reference, independent of HMD
angular input; physical head translation, runtime pose submission and UI optics
retain their existing mappings. Scope pose/frusta commit together. Hardware IPD
and tracking stay physical.
Per-eye projected lens centres/radii share one angular aperture with black exterior
and a crisp scope rim/cross; the reticle uses its actual ray projection.
Scope exit or lost verified ownership returns to ordinary head-driven physical
optics. This is a scene-scope fallback. Controller-only render orientation alone
did not remove inverse horizontal head response in physical testing; source now
also freezes HMD-driven actor yaw during exact native scope visibility, retaining
the controller reference until exit. That upstream correction is host-tested only.

For both exact ordinary and scoped Winchester, inherited `WpnLogicRifle.GetAttackMode` returns -2 (aim) for
button0; R2 therefore routes through native action9/Attack(1), whose original
other-hand fallback attacks the right rifle with button1. R3 retains native Focus
and Square retains automatic native reload. No direct attack, ammo/state write or
new manual loading profile is added. Exact owner changes/input loss require a
fresh release. A hash-pinned FPPCamera derivative suppresses only the detached
desktop mask for a locally tracked stable exact scoped rifle, preserving the
original Show/Hide/transform lifecycle on the next ordinary update. It does not
change `Being.IsScopeVisible`, native alternate-fire rules or the weapon's scope
mesh. The ordinary Winchester was previously omitted from the guarded R2 remap,
explaining its reported fire-to-zoom behavior. Both models now retain a bracketed
right-button1 identity; other exact rifles and unknown subclasses gain no remap.
The operator accepts scoped support/discharge and the revised large scope/sight
with controller aiming. Inverted head yaw and absent head pitch are rejected;
the controller-only scope/body-yaw correction remains host-tested. Ordinary
Winchester R2 firing has scoped operator acceptance; that does not qualify its
manual insertion or the scoped optical ray versus actual impact.
Native reload usability, precise shot agreement and recovery remain gates.

The reproducible original-archive presentation inventory distinguishes weapon
`WinchesterScope.msh` element `Scope` (index 9, parent GunBody) from the separate
`FPPCamera.m_ScopeObject` loaded from `Equipment/Scope/Scope.MSH`. Original scope
logic zoom is 8, normalized by `tan(defaultCameraFov/2) / tan(40 degrees)`;
therefore the authored 8 is not a fixed headset magnification. Parameter getters
can reach `CreateWeaponParam` on cache miss; the passive reader therefore retains
the existing TreeMap entry directly. Native post-being update owns overlay pose and
scale, activation/visibility and replacement. Offline tangent/position math and
material declarations do not qualify actual per-eye coverage, alpha, shader
consumption or retained-object restoration for a telescope texture. Measured
scoped support and the current source manual route have host coverage; physical
manual playback, loading-mouth geometry and recovery remain unqualified.

Default slow movement needs no synthesized Shift: the native float path preserves
the shipped independent 0.04-per-axis deadzone and remapping to actions 4-7.
For example, forward deflection 0.20 becomes magnitude 1/6. Head-relative rotation,
speed policy and native physics are unchanged. Billy stealth comfort/noise remains
a physical acceptance check; no new Walk threshold or hysteresis is introduced.
Physical room-scale lean remains camera translation; Q/E are retained natively
and unbound on Sense. Duel/special-camera lean still needs eligible live evidence.

The revised layout is operator-accepted for exercised available contexts:
release-confirmed wheel selection, snap rearm, wheel haptics, on-foot crouch,
ordinary R3 Focus, Create hold recenter/tap Objectives and encountered HUD rows.
Ray's Bible selection/use and on-foot kick have scoped operator acceptance;
campaign eligibility transitions and mounted contexts remain unqualified.
Other weapons, mounted routing and special mechanics remain pending rather than
failed. The replacement left-hand L1 route and held-only ring are host-tested,
not physically accepted. [VALIDATION.md](../VALIDATION.md#revised-sense-control-acceptance)
owns the acceptance gates.

## Refresh-rate and controller equivalence boundary

Ordinary movement sends shaped float magnitudes to native actions 4-7; it does
not accumulate translation once per VR frame. The delivered values are cached
until input changes. Jump is native digital action 11, with press/release
transitions rather than a VR-computed velocity or repeated per-frame impulse.
Smooth turning integrates the high-resolution monotonic elapsed time at
90 degrees per second for full deflection; that speed constant is not an
assumption about HMD refresh. Producer pacing separately follows the HMD property.

Host fixtures exercise 72/80/90/120/144 samples per second with integer timestamp
remainders, held/released jump, proportional movement, repeated samples and
pre-shoulder/shoulder/fire phases. They require the same native magnitudes and
integrated yaw, one jump press/release and neutral interruption recovery. Pacer
fixtures cover those rates separately. These observations do not simulate the
original physics, establish jump height/flight time, or prove the native timer
advances at wall-clock speed under stalls or compositor reprojection. Never apply
a compensating 90/Hz speed or jump multiplier without native timing evidence.

All five default OpenVR profiles retain the same logical campaign actions.
The non-Sense profiles are experimental and physically unqualified. Their
critical route semantics, left/right ownership, click requirements, pose paths
and haptic outputs have static/host coverage; mere action presence is insufficient.
SteamVR user bindings may override the defaults and runtime labels use the
reported source rather than guessing a Sense button.

| Action | PS VR2 Sense | Touch / Quest | Index | Vive wands / WMR |
| --- | --- | --- | --- | --- |
| Move / turn | Left / right stick | Left / right stick | Left / right stick | Left / right pad (Vive); sticks (WMR) |
| Left / right weapon | L2 / R2 | Left / right trigger | Left / right trigger | Left / right trigger |
| Action / contextual kick or gallop | L1 / R1 | Left / right grip | Left / right grip | Left / right grip |
| Jump / alternate fire | Cross / Circle | Right A / B | Right A / B | Right pad north / south click |
| Reload / wheel hold | Square / Triangle | Left X / Y | Left A / B | Left pad south / north click |
| Crouch / Focus | Left / right stick click | Left / right centered stick click | Left / right centered stick click | Centered left / right pad click (Vive); stick click (WMR) |
| Auxiliary tap Objectives / hold Recenter | Create | Left stick north + click | Left stick north + click | Left application-menu button |
| Pause | Options | Right stick north + click | Right stick north + click | Right application-menu button |

Auxiliary hold duration remains 800 ms in all profiles. Dpad north/center routes
require a click, not merely a stick deflection; north is deliberately separate
from centered crouch/Focus. Touch/Index defaults avoid reserved system buttons.
These layouts establish intended reachability, not controller comfort, physical
pose/grip alignment or full campaign support on those devices.


## Moved research sections

Existing section links resolve here and point to their detailed owners.

### Native campaign action ownership

<a id="mechanics-that-a-button-list-does-not-cover"></a>
- [Mechanics that a button list does not cover](COJ_CAMPAIGN_ACTIONS.md#mechanics-that-a-button-list-does-not-cover)
<a id="contextual-shoulder-ownership"></a>
- [Contextual shoulder ownership](COJ_CAMPAIGN_ACTIONS.md#contextual-shoulder-ownership)
<a id="stationary-gatling-firing"></a>
- [Stationary Gatling firing](COJ_CAMPAIGN_ACTIONS.md#stationary-gatling-firing)
<a id="native-character-and-tutorial-eligibility"></a>
- [Native character and tutorial eligibility](COJ_CAMPAIGN_ACTIONS.md#native-character-and-tutorial-eligibility)
<a id="mounted-steering-ownership"></a>
- [Mounted steering ownership](COJ_CAMPAIGN_ACTIONS.md#mounted-steering-ownership)
<a id="exact-procedural-whip-contract"></a>
- [Exact procedural whip contract](COJ_CAMPAIGN_ACTIONS.md#exact-procedural-whip-contract)

### Native gameplay HUD and feedback ownership

<a id="hud-presentation-boundary"></a>
- [HUD presentation boundary](COJ_GAMEPLAY_HUD.md#hud-presentation-boundary)
<a id="essential-text-owners"></a>
- [Essential text owners](COJ_GAMEPLAY_HUD.md#essential-text-owners)
<a id="read-only-health-and-ammunition-presentation"></a>
- [Read-only health and ammunition presentation](COJ_GAMEPLAY_HUD.md#read-only-health-and-ammunition-presentation)
<a id="read-only-stance-and-shadow-presentation"></a>
- [Read-only stance and shadow presentation](COJ_GAMEPLAY_HUD.md#read-only-stance-and-shadow-presentation)
<a id="native-inventory-and-compass-observation"></a>
- [Native inventory and compass observation](COJ_GAMEPLAY_HUD.md#native-inventory-and-compass-observation)
<a id="native-graphical-capture"></a>
- [Native graphical capture](COJ_GAMEPLAY_HUD.md#native-graphical-capture)
<a id="optional-native-wrist-feedback"></a>
- [Optional native wrist feedback](COJ_GAMEPLAY_HUD.md#optional-native-wrist-feedback)
<a id="current-acceptance-and-remaining-work"></a>
- [Current acceptance and remaining work](COJ_GAMEPLAY_HUD.md#current-acceptance-and-remaining-work)
<a id="critical-countdown-mission-notices-and-attack-feedback"></a>
- [Critical countdown, mission notices and attack feedback](COJ_GAMEPLAY_HUD.md#critical-countdown-mission-notices-and-attack-feedback)
