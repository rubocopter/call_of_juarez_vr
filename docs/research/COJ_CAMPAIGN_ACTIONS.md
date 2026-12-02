# Native campaign action ownership

[Research overview](COJ_PC_CONTROLS_AND_HUD.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. Candidate observations retain their recorded scope; consult current validation before inferring support.

The [source and build identity](COJ_PC_CONTROLS_AND_HUD.md#authoritative-sources) applies to these findings.

## Mechanics that a button list does not cover

The native controller rejects digital one-shots while
`LockApplyControllerState` is active. `ApplyState` does not replay F, reload,
weapon selection, jump or kick. The adapter therefore commits only shaped
analog actions 4-7 under that lock and dispatches digital transitions after
unlock/apply; an analog failure leaves generated radial/Objectives/Kick pulses
pending for retry inside the same context. Delivery is acknowledged per native
action, so a later digital failure cannot replay an earlier successful command.
A prior unreleased pulse is neutralized before a new confirmation; its held
history cannot acknowledge the new command. Inventory denial, a new wheel or
context/owner loss cancels pending commands.

`BeingTriggered.ExecuteTrigger` calls `CheckTriggers` on the press transition.
Its original look origin/direction getters follow the character, independently
of temporary stereo-camera and per-hand weapon overrides. The exact class patch
substitutes only those two calls with private helpers selecting a complete
nullable tracked interaction pair. The original 148-byte selection method retains all
branch offsets, native trigger range and target/permission tests. Missing either
vector delegates to the original getter. Publication now uses the left Sense aim
origin and local -Z in centimetres, with shared render translation/height correction
and actor-yaw ownership. L1 dispatch is suppressed when that hand ray is unavailable,
so its fallback cannot turn a held hand action into head-gaze selection;
it clears on lost tracking, blocking UI and player changes. The patch and JNI
failure cleanup are host-tested. Box pickup/carry, pistol pickup, box put-down
and small-drawer opening were operator-confirmed through the earlier HMD route.
They do not validate the replacement left-hand route. Device use and mounting
remain physical gates.

A small cyan hand-directed ring identifies the ray used by L1 Action independently
of the weapon aiming cross, only while L1 is held with a published valid left aim
in live gameplay. It hides on release, equipment wheel and blocking presentation.
The earlier permanent HMD ring made drawers openable by operator report but was
uncomfortable; that acceptance does not promote the replacement hand route.
Its finite binocular depth is presentation geometry, not native interaction range
or proof of a usable target. Small drawers still require the original native
collision element, reach and door/permission state; those predicates are unchanged.
Fresh Action dispatch diagnostics read the cached active/executing trigger IDs
and active element before/after dispatch without replaying selection or a trace.
Dispatch completion is not proof that the selected native action succeeded.

### Contextual shoulder ownership

The fresh original-class audit establishes HumanBeing.IsRidingHorse()Z as
a pure m_cHorse != null read inherited by Ray/Billy. The bridge resolves this
predicate on the verified current local player every game input frame; validity
is separate from its value. CoJContextualShoulderState uses player generation,
observed mount state and available releases. Unknown state, owner replacement,
mount/dismount and context loss release the shoulder and require a fresh gesture.

On foot the default shoulder pulses action 39 once per fresh press. Mounted it
holds action 18 until release. The combined fallback is deliberately rejected:
PlayerController.CanExecuteInput rejects rider kick, but InputDigital.Translate
walks the target list, and HorseController admits action 39 through its inherited
kick consumer. The horse can reach Creature.PerformKick / WpnAttackHorseKick.
Player rejection therefore does not prove C harmless mounted. On-foot single
player CanRun normally denies run through m_bAllowRunInSingleGame == false,
but action 18 still changes run state and scripts may alter that permission.
F is delivered before the shoulder phase, then the predicate is read again:
F can mount/dismount synchronously, invalidating the earlier observation.
Player/mount changes clear manual crouch/Focus, queued commands and owned native
input history, requiring release before a fresh gesture. Failed neutral cleanup
keeps gameplay disabled until it succeeds. No gameplay permission is overridden.
JNI fault/recovery, partial delivery, generation transitions,
exclusive routes and releases are host-tested; campaign horse behavior remains
unaccepted physically.

### Stationary Gatling firing

Exact original `HumanBeing.IsUsingCannon` reads `m_cCannon != null`;
`GetCannon` returns that reference. `HumanBeing.Attack(IZ)` starts/stops its
`ICannonController` only for hand1. `PlayerController.ExecuteInput` maps action9
to hand1 and action10 to hand0. `CanExecuteInput` admits both action IDs while
using a Cannon, but permission to dispatch does not make hand0 shoot it.
`CannonController.FireModeAuto` retains its native target and CanFire checks.

The VR adapter observes stable Cannon/controller identity after non-fire actions,
independently of active/actual/desired hand weapon tuples. Fresh physical R2
drives action9 while owned; physical L2 has no new Cannon action. The last fire
boundary supersedes inventory-specific rifle/boxing/bow filters but preserves
loading fire suppression, recenter and failed/quarantined restoration gates.
Unknown native ownership, cancellation, owner/source change and unavailable input
require real releases before rearming. Exiting retains held-trigger claims until
release so the ordinary hand weapon cannot inherit a Cannon shot. Calls still
use InputDigital.Translate; no direct StartFire call or permission override.
Owner/JNI faults, high-bit IDs, repeated poses, sustained mapping, stopping and
ordinary-route recovery are host-tested. Grabbing and firing now have operator
acceptance in the exercised Gatling scene; broader stopping/recovery remains open.

The ordinary adapter's yaw-only route did not provide right-stick elevation.
Stationary aim now owns continuous X/Y via the existing SmoothTurnState timing,
neutral and proportional shaping. The native OnInputMouseAxis dispatcher gets
each resulting angle divided by InputSettings.GetMouseSensitivity, whose matching
multiplication remains in CreatureController. Controller.CanApplyState, native
inversion and Creature/Cannon limits are retained. Ordinary turn and automatic
HMD body-yaw commits yield while the native Cannon is active or unknown; looking
around cannot deliberately steer it through the body's automatic follow writer.

The directional reticle reads controller m_OwnerMesh and m_nElementBarrelExit,
retains local references and brackets Cannon/controller/mesh/element identity.
It uses the proven GetElementPos/+X/up frame reader; native GetElementForwardVector
has the known false return defect, and GetFireDir would randomize spread.
The barrel world ray projects through both restored eye views, replacing retained
inventory reticles while Cannon is owned. It does not trace a hit, alter spread
or claim every bullet lands at the marker. Elevation, reticle visibility/alignment
and practical precision are host-tested and still physically unqualified.

The final-chapter operator reported uncomfortable screen shake while using a
stationary Gatling. The exact `FPPCamera.OnPostBeingsUpdate` direction read
normally uses `BeingCamera.GetBeingEyeDir`, which copies
`Being.GetBeingLookDirDev`. `ArmedPlayerBeing.ComputeCurrentHeadRecoil` adds
angular camera springs before publishing that deviation. The scoped VR archive
correction copies `Being.GetBeingLookDir` for this first-person call when the
tracked interaction ray is active and the local player owns a stationary
cannon. This keeps native stick aim and leaves gameplay direction readers
untouched. The positional camera springs in `ComputeLookFromPoint` use a
separate path. Headset evidence is required to assess the angular correction
and any remaining translation.

### Native character and tutorial eligibility

`gameplay_input result=applied` establishes adapter dispatch without a JNI
exception. The bridge discards `InputDigital.Translate`'s boolean return; that
return itself only indicates invocation of an eligible target callback. Native
consumer acceptance, animation and visible feedback remain separate evidence.
`BeingController.CanApplyState` requires an unlocked controller and permitted
input. `PlayerController.CanExecuteInput` additionally rejects kick while riding
a horse and permits only its listed actions while using a cannon.

Kick action 39 calls `CreatureController.ApplyKick -> PlayerBeing.Kick`.
`m_bKickingEnabled` must be true; inherited `Creature.CanKick` also requires a
living, movable being, mode state 0, and neither step nor jump speed state. Both
`PlayerBeingBilly` and `PlayerBeingRay` inherit this path. Their constructors do
not establish a permanent character-specific kick ban: `PlayerBeing` initially
enables kicking, punching and weapon changes, and campaign actions/save state
can change those permissions.

The shipped `Data1.pak` Home01 and Home02 maps explicitly include an
`act_PlayerControl` in their level `cStartAction` lists with
`ePlayerKicking=_DISABLE` and `ePlayerPunching=_DISABLE`. These are deliberate
opening-campaign restrictions, not missing controller bindings. The same action
class resolves the main player and calls `SetKickingEnabled` and
`SetPunchingEnabled`. Home01 also contains scripted weapon-change disable/enable
and holster/restore transitions. A live player/level/permission readback is
required before attributing an individual rejected press to one of these gates.

Hands action 29 calls `ArmedPlayerBeing.WeaponHandsToggle`, which attempts nearby
weapon replacement, then toggles inventory slot 7. The toggle requires weapon
changes enabled, permits carrying only when `CanCarryWithWeapon` allows it,
and needs an available usable inventory candidate; selecting `WeaponHands` is
rejected when punching is disabled. It is therefore not an unconditional hide
command. The campaign's `HolsterWeapons/RestoreHolsteredWeapons` methods instead
own the separate `m_bWeaponsHolstered` flag. Preserve both meanings and native
tutorial permissions when presenting put-away controls.

Native focus action 40 sets `PlayerController.m_bSquint` and applies
`PlayerBeing.Squint`. The player must be movable to accept the setter;
`IsSquint` additionally requires `CanSquint`: alive, movable, not looking at a
scripted target, and neither kick nor jump speed state. Neither character class
overrides these checks. `GetSquintZoom` linearly interpolates from 1 to cached
`m_fCurrentMaxSquintZoom` using `m_fSquintFactor`; the native default maximum is
2. `BeingCamera.UpdateZoom` divides its tangent FOV by native zoom before atan.
The VR adapter copies those two finite bounded caches once per stereo pair,
scaling every asymmetric render-eye tangent by the same native factor. It keeps
runtime/UI optics and eye transforms unchanged and retains native entry/decay
smoothing. `GetBeingZoom` may invoke `CalculateZoom` and is not an observation
API. Missing/invalid caches or inactive gameplay use physical optics. Other
scope/cinematic zoom is deliberately outside this squint contract.
`ArmedPlayerBeing.GetDestinyMaxSquintZoom` averages ordinary weapon zoom values
into the maximum cache; the reader preserves that native result. Its
`GetSquintFactor` additionally combines bow concentration, and `GetSquintZoom`
switches to a separate scope result when `IsScopeVisible`. Therefore desired
and current `WeaponBow`/`WeaponRifleWinchesterScope` objects exclude this ordinary
focus projection. The two hand getters only read native state; no parameter
factory or scope getter is called. Lookup/owner ambiguity uses physical optics.
Reader and projection tests are host-tested. Ordinary R3 Focus is
operator-accepted for exercised use; bow/scoped optics and broader alignment,
comfort and recovery retain their own gates. The `_SQUINT` event or blur alone
does not establish magnification acceptance.

Exercised pause, pickup/carry/put-down, gun firing, hybrid reload, jump,
on-foot crouch, ordinary Focus and available wheel switching retain their scoped
operator acceptance. Former-layout logs remain a baseline observation, with no
default Sense binding now. Ray's Bible selection/use and on-foot kick are also
operator-accepted in exercised gameplay. Mounting, campaign permission changes and broader equipment
contexts remain separate gates; dispatch alone does not validate them.

- **Contextual F:** the manual assigns pickup, put-down, devices and mounting to
  the same action. `HUDActiveTrigger.UpdateText` reads
  `BeingTriggered.GetActiveTrigger().GetTip()`. An interaction button without
  that cue loses information about both availability and outcome. Existing F
  dispatch is not proof of tracked-hand object selection or physical grabbing.
- **Mouse buttons:** right mouse aims two-handed weapons. With Billy's whip,
  the two buttons attack/grab, adjust hanging length, and together detach;
  jump can also release it. The manual gives contradictory shortening/lengthening
  directions in its overview and detailed whip sections. Retain native per-button
  semantics and verify the actual whip consumer rather than choosing from that
  contradiction. These are contextual actions, not two unconditional gun shots.
- **Ray concentration:** the manual says to put guns away and press a mouse
  button to quick-draw when concentration is available. It uses two moving
  crosshairs and a cooldown indication. Mapping hidden action 38 as a new generic
  slow-motion button would not reproduce this mechanism. The shipped
  `ArmedPlayerBeing.Attack(IZ)` attempts its pistol quickdraw/`InitBulletTime`
  route only when both native hand-state machines are empty. Selecting fists
  with Hands action 29 is not equivalent to holstering both weapons. Native
  campaign permissions, shelf/climbing, cannon/horse ownership and module
  availability remain authoritative. `PlayerBeingRay.InitBulletTimeParams`
  restores five native game-time seconds of cooldown after concentration stops,
  including duel finish; a pausing hint cannot advance that timer. A fresh
  L2/R2 press after holstering can request concentration; R3 remains Focus/zoom.
  With both pistols drawn, hold Triangle, highlight the right wheel sector with
  the right stick, then release Triangle to holster the right pistol (action
  22). Center and repeat with the left sector to holster the left pistol
  (action 23). Each native toggle hides only its matching equipped pistol;
  selecting its already-empty sector draws it again. Let both animations finish
  before the fresh trigger. Down/Hands selects fists and is not this sequence.
- **Single-revolver quick shooting tutorial:** this is native alternate fire,
  not concentration. The exact pausing `Data/Hints.scr` entry waits for
  `_ACTION_TOGGLE_ALTERNATE` (default Z, Sense Circle). While the hint blocks
  gameplay, Cross/select uses the existing `HintManager.DisableCurrentHint`
  route to dismiss it without necessarily performing that action. Release,
  then press Circle after gameplay resumes to request alternate fire. Circle
  remains UI Back/Escape while a blocking UI owns input. Copied HUD hint text
  translates keys. Exact EN FastShooting A/B and continuation presentation now
  have separate HintBase helpers reached only from MenuHint.Show's two display
  calls. Current ID/resource/localized template must match; continuation also
  requires its unchanged one-action release condition to be action 20. They use
  semantic `Alternate fire`, with no guessed device label or input/permission
  mutation. Native GetText/GetTipText and all other dialogs/locales stay intact.
  The archive builder verifies the original classes and both EN resources before
  emitting; DataEn is read only. Interpreted helper/archive tests do not qualify
  real JVM/dialog pixels or tutorial completion. Do not infer a concentration
  defect from R3 zoom or successful hint dismissal alone.
- **Duels:** drawing becomes available when the countdown reaches zero or the
  opponent reaches for his gun. The manual specifies downward mouse movement
  to draw, then upward mouse movement to raise/aim, and allows Q/E leaning. Ordinary
  HMD look and neutral native actions 2/3 do not establish a VR duel contract.
  The shipped `ArmedPlayerBeing.UpdateDuel(float)` consumes signed vertical
  input accumulated by `DuelRotateVertically`; horizontal actions 2/3 cannot
  initiate quickdraw. The duel-scoped adapter reuses the existing right-stick
  axes through `GameInputController.OnInputMouseAxis`, reproducing the shipped
  joystick shaping and instance pad sensitivities/thresholds. Down draws, up
  raises and horizontal input aims. The native default pad gain alone cannot
  cross the draw threshold at typical VR update rates. Only empty-hand downward
  input adds one current native minimum draw displacement, converted back to
  mouse rate using native real delta and both native sensitivities. Native
  float comparison must qualify; invalid factors reject. Drawn-weapon aiming
  retains ordinary pad gain. The original mouse route retains inversion,
  controller permissions, native sensitivity and update timing; no weapon or
  countdown is forced. Exact local module/player/duel/action ownership, native
  game-time deduplication and centered recovery bound input. Ordinary smooth
  turning and body-yaw commits yield while a duel owns input; unknown ownership
  cannot issue actor yaw. Clyde draw/raise/fire have scoped
  operator acceptance. A new host-tested physical posture guard requires the
  right aim tip at least 45 degrees down with a centered stick before downward
  draw input, and physical return above -30 degrees before upward raise input.
  It rejects the reported pre-aimed-hand/stick-only shortcut. These are gesture
  defaults, not a measured holster; no native time, permission or threshold is
  changed. Missing/stale tracking, action/context changes and recenter revoke
  posture authority until a fresh lowered/centered sample. One correct physical
  hip-hand draw/raise and rejection of exercised incorrect/cheating positions have
  scoped operator acceptance. Unreported early timing, retry and precise special
  crosshair/weapon agreement retain separate physical gates.
  `InvObject.GetOwnerElementIDFromSlot` places inventory weapons at body
  `HolsterR`/`HolsterL`; the weapon's own `Holster` frame is inverted before
  attaching to that mount. These dummy nodes are attachment frames, not grasp
  points. The usable authored grip is the weapon `Holder` transformed from its
  `Holster` into the positively owned body mount; the inspected revolvers place
  those origins roughly 10–13 cm apart. Ray has both mounts; Billy only the right.
  Exact original Peacemaker/Frontier/Walker/Cogswell profiles now reproduce
  `Holder * inverse(Holster) * bodyMount` for all twelve available Ray/Billy
  combinations, preserving full affine authored frames. The source's value-only
  geometry functions do not attach meshes or grant native selection; a derived
  player mesh needs its own provenance/element-preservation proof.
  Read-only natural pre-body mount diagnostics do not establish a current
  holstered weapon, physical contact radius or alignment after the visual-body
  offset. Keep contact admission disabled until those identities/frames agree.
  Basic virtual holsters are a separate ergonomic shortcut: HMD-relative hip and
  shoulder zones dispatch the original equipment actions 23/22 (left/right hip),
  21 (right shoulder rifle) and 26 (left shoulder bow) once per
  fresh corresponding grip. Repeating after release uses the same native toggle
  to hide/equip; no retained replica of the equipped weapon or mesh attachment is
  introduced. A claimed hold suppresses Action/Kick/Gallop until physical release,
  even outside the zone or after loss. Native carry/death/reload or transitioning
  hands reject selection; inventory permissions, wheel/fire conflicts and known
  non-duel/on-foot ownership remain gates. Exercised zone selection has scoped
  operator acceptance; this does not qualify native socket contact or alter duel
  draw authority. Broader fit and held-input recovery remain open.
  The original `WeaponRightPistolToggle`, `WeaponLeftPistolToggle` and
  `WeaponTwoHandedToggle` first try `ReplaceWeapons` using `GetWeaponNearby`,
  then fall back to `WeaponToggle`. The holster readiness reader therefore
  requires that cached nearby reference to be null in both observations, before
  delivering actions 22/23/21/26. A nearby pickup rejects the gesture rather than
  allowing an unintended swap/drop. This guard is independent of native socket
  geometry and preserves the ordinary wheel/button route.
  Optional colored guides use the same canonical zones and default off in the
  native VR comfort options. The option follows the game's startup locale;
  guides contain no text. Exercised guides and assistance on/off have scoped
  operator acceptance; broader fit and comfort remain separate gates.
  The exact Winchester/Remington/SawOff support-grip prototype arbitrates L1
  before Action and holsters. Approach the naturally animated left support grip
  while idle and freshly hold L1; R2 fires, release L1 detaches. L1 and L2 remain
  consumed until their physical releases after cancellation. Native Square reload
  cancels support and runs the automatic animation; release/regrip afterward.
  Scope variants remain outside admission. The corrected mesh-derived Remington
  grasp has scoped operator acceptance. Winchester/SawOff fit and unreported
  sustained firing/cycling and recovery remain physical gates in Validation.
- **Billy climbing and stealth:** forward plus jump initiates climbing;
  crouching, slow movement, cover and light level affect stealth. Physical
  camera lean is not proof that native lean/cover state matches Q/E. The player
  icon communicates stance/stealth; losing it removes useful mechanical feedback.
- **Horse:** F mounts by selecting the saddle; Caps Lock requests gallop.
  Strafe controls steer while mounted. Horse health/stamina are necessary
  feedback. Ordinary on-foot locomotion acceptance does not accept horse input.
  See [mounted steering ownership](#mounted-steering-ownership) for the exact
  distinction between reins and rider look.
- **Focus:** `PlayerBeing.Squint`, `CanSquint` and `UpdateSquint` own state and
  smoothing. `CanRun` rejects running during focus; `GetBeingZoom` multiplies
  native zoom by squint zoom, and `BeingCamera.UpdateZoom` changes native FOV.
  A key injection alone cannot reproduce zoom through the independently owned
  asymmetric XR frusta. Native focus state and VR magnification require separate
  policies; do not silently replace the headset projection with flat-screen FOV.

## Mounted steering ownership

The pinned original archive separates horse heading from rider look. Decimal
offsets below are bytecode PCs within the named method, not native addresses.
`CreatureController.ExecuteInput` routes float actions 4/5 to forward/backward
and 6/7 to right/left. `ApplyStrafe` calls `SetSideSpeed` at PC 43;
`Horse.SetSideSpeed` delegates to `Creature.SetSideSpeed` at PC 10.
`Horse.GetMoveStrafeSpeed` returns zero: lateral input is reins, not translation.
`Horse.UpdateTurnSpeed` PCs 31–65 select the negative or positive gait turn-rate
target from the **sign** of lateral speed, followed by native acceleration and
deceleration. Its target is not scaled by lateral magnitude.

The on-foot gaze transform maps centered forward to lateral
`forward * sin(headYaw)`. Even a small residual can therefore command native
horse turning, alternating its target as the head residual changes sign. This
is a demonstrated source/bytecode coupling consistent with the zigzag report;
it is not live reproduction or proof that obstacles/stick noise cannot also
contribute. Mounted axes now retain native per-axis shaping without gaze
rotation. A separate mounted-only comfort policy now admits deliberate lateral
reins with raw-axis hysteresis: enter at `abs(x) >= max(.35, .55*abs(y))`, release
at `abs(x) <= max(.20, .35*abs(y))`. Before applying that corridor, it
zeros negative Y when its magnitude is at most half the lateral magnitude.
The exact low-speed `Horse.UpdateTurnSpeed` branch reverses the rein target
for any negative forward request. In the collected wrong-way left turns, a
shallow negative Y reached that branch and both the horse and the natural
camera turned right. Forward steering and deliberate reverse keep native
shaping. New player/input ownership or
axis loss requires a fresh lateral-centred baseline. These are intentional
comfort constants, not measured physics. On-foot 0.04 shaping is unchanged.
Ordinary mounted input requests native Walk (action14); only the existing
release-qualified contextual R1 Run request lifts Walk for gallop. A copied
shoulder-policy preview supplies that intent before pre-shoulder dispatch;
the real shoulder update remains after fresh post-interaction mount observation.
Unknown mounted ownership neutralizes movement/gait requests. The operator
reported improved pace with default Walk and optional R1. The shallow-reverse
filter has host coverage and still needs a physical left/right check from rest.

The direct analog dispatch cache has the same sign-sensitive boundary: its
0.00001 tolerance must never suppress a zero/nonzero transition. A tiny
delivered side value can otherwise keep the horse turning after centering.
Successful analog batches acknowledge only delivered axes. Caching a skipped
side delta merely because forward changed loses gradual input and can hide the
eventual zero release. Production/JNI regressions reproduce both failures and
cover left/right near-deadzone release, simultaneous forward updates, gradual
side changes and neutral delivery on owner loss. The native 0.04 axis shaping,
steering gains and ordinary noise tolerance remain unchanged.
If a native callback writes an axis and then raises an exception, even the last
delivered cache is insufficient to describe current native state. Failed batches
therefore retain an uncertainty flag and recover all four axes. Repeated failure
keeps recovery pending; digital-only phases cannot report complete neutral
cleanup. A production/JNI fault fixture covers partial forward mutation,
fire-only cleanup rejection and a failed retry followed by successful neutral.

`PlayerBeing.RotateHorizontally` PC 16 reaches the inherited `Creature` path,
which writes the **rider's** wanted-look vector at PC 158. It does not directly
steer the horse. `Horse.IsNewPlayerControl` checks the control flag and mounted
rider; it does not turn rider gaze into reins. `Horse.UpdateDirs` PC 72 itself
calls rider `RotateHorizontally` to compensate horse heading changes while
`GetHorseRotationFactor` is positive during native squint. Consequently the VR
adapter suspends only its automatic HMD-to-rider yaw caller while mounted or
observation is unavailable. It preserves explicit right-stick rider look and
the native squint callback; it does not patch the native method globally.

The last committed yaw compensation remains shared by camera and tracked
hands until on-foot following resumes or recenter establishes a new baseline.
This frozen reference is valid only for its original player generation. All
camera, aim, hand, pelvis and weapon mappings reject a stale generation through
the same adapter accessor. Otherwise direct player replacement could leave the
camera using zero compensation while hands/pelvis still used the old scalar;
mounted/unknown suppression could prolong that disagreement. The native bridge
replacement plus actual aim/pelvis mapping has host regression coverage over
consecutive mounted and unknown-owner frames, with a same-owner control.
The adapter reobserves mounting after F and checks mounted state and player
generation again before committing a queued on-foot turn after stereo restore.
Native mount copies horse direction into the rider and changes controllers;
dismount/death can destroy those controllers. Do not retain a horse target or
reuse a pre-interaction ownership boolean as authority for later writes.

The read-only `mounted_native_motion` diagnostic now correlates controller
intent and completed input dispatch with cached native horse/rider state. It
requires reciprocal `HumanBeing.m_cHorse` / `Horse.m_cHorseman` references,
stable `GetThisID` values and the same bridge player generation. Native IDs
retain unsigned high bits; local references are released on every failed read.
Repeated field reads and reciprocal/vector identity checks reject a partial or
changed snapshot. No horse/controller reference survives the call.

`Creature.m_fFwdLocalSpeed` and `m_fSideLocalSpeed` are input requests, not
measured velocity. `m_vGlobalSpeed` is the cached physics velocity populated by
`Creature.UpdateMoveSpeed` through `ODE_BodyGetLinearVel` (or zeroed without a
body). Read horse and rider caches separately: an attached rider's own cache
does not establish total world motion. `Horse.m_iSpeedKeyState`, inherited
`m_iSpeedState`, `m_fCurrentTurnSpeed`, run/can-move/tied/new-control flags
provide distinct gait and permission context. `UpdateTurnSpeed` integrates its
turn rate against native delta time before `RotateHorizontally`; the observer
does not call either method or recompute native steering targets.

Sampling occurs after the contextual shoulder phase, before the next natural
simulation update. Consequently a native input value can already reflect R1
while cached velocity/turn still reflect an earlier tick. Sequence/context and
monotonic time permit correlation, not a same-frame response claim. The existing
`movementTraceEnabled` opt-in admits no more than 10 attempts/second, capped at
2048 per enabled interval; failures consume attempts and mount loss does not
refill the budget. Ordinary disabled gameplay performs no added JNI observation
or formatting. Host tests cover native fields, alias identities, exception and
owner failures, value drift, nonfinite data, cleanup and trace cadence/cap.
Actual horse response, rider-camera motion and comfort remain unqualified.

Ordinary mounted steering/forward/gait changes additionally trigger a separate
read-only `mounted_comfort_motion` burst: at most four attempts per change,
at most 10 Hz and 128 attempts per run, including failures. Owner loss cancels
pending observations without refilling the cap. It copies the same native
requests/velocity/turn and spatial endpoints plus double-read, reference-bracketed
cached `Being.m_vLookDir` from the horse. This is horse look direction, distinct
from rider free look; it does not prove displacement or input causality.
The full movement-trace option and its original event/schema/budget remain
separate. No native update or scratch-vector getter is called for either route.

Collected traces can be audited offline with `tools/analyze_coj_mounted_motion.py`.
Use `--comfort` for the bounded change stream. It reports mapped Walk and signed
horse look yaw alongside natural camera yaw for comparable spatial endpoints.
The two streams have independent indices and are analyzed separately.
The analyzer validates an inventoried run, native data types/identities and
read-only markers, then compares adjacent valid samples only across a stable
owner, context and clock with no lost attempt or long gap. It reports R1/run
and lateral native-request sign transitions alongside *cached* horse speed and
turn state. A difference between those fields is temporal correlation only;
no sample certifies horse acceleration, rider-camera movement or comfort.

New opt-in `mounted_native_motion` records also include `spatial_observation_version=1`
and `spatial_valid`, with `rider_world_position_cm` (the existing read-only
`PlayerBeing.GetPositionVectorVolatile` bridge), `natural_camera_position_cm`
and `natural_camera_forward` from the unmodified source camera frame when all
reads succeed. Two finite, closely agreeing actor-position reads and unchanged
bridge generation gate the spatial fields. This is a versioned optional extension:
the analyzer also accepts old records without spatial fields, and ignores missing
or invalid spatial pairs without inventing displacement. For stable owner/context
and nearby samples it reports world endpoint displacement, horizontal/3D chord
speed, camera displacement and signed camera yaw in world XZ. Those intervals
are sparse and can miss turns or transient motion; chord speed is neither the
instantaneous native speed nor traveled path length. Positive yaw is the
mathematical XZ `atan2` orientation, not an established right-stick convention.
No horse input/turn physics or on-head camera behavior is changed by this probe.

Offline tests cover axis mapping, frozen reference/recenter, resumed on-foot
follow and rejected late mount/unknown/replaced-owner yaw commits. Camera/hand
fit, native obstacle steering, free-look/squint continuity, gallop, dismount and
save/death recovery remain physical gates in Validation.

## Exact procedural whip contract

`WeaponWhip.class` SHA-256
`0a7ca8d2059582320251646fe2a992bf43ecf04470986128d99ff503366f5746`
extends `WeaponFire`, but does not provide the gun barrel required by rigid
weapon-element mapping. Treating it as an unverified firearm prevented the
independent hand and controller reticle from being published.

The shipped `InputSettings` maps action 9 to LMB and action 10 to RMB. The Sense
routes are therefore L2/LMB and R2/RMB, irrespective of which hand holds the
tool. `WpnLogicWhip.GetAttackMode` selects normal whip fire for input type 1
(L2), alternate clutch fire for type 0 (R2), and respectively `DragOut`/`DragIn`
when already clutched. Native drag removes/adds seven parts; L2 lengthens and
R2 shortens. The native combined-button timing rule unclutches, as does jump
while hanging. Preserve native availability, timing and permissions rather than
converting these into two gun shots. The tracked one-hand firearm retry guard
must specifically exclude `WeaponWhip`.

`ComputeWhipPosition` uses the owner's right holding socket. Its native position
offset is `socket + Z*m_fPositionLeft + X*m_fPositionUp + Y*m_fPositionForward`;
the whip's up/forward are socket X/Y. Its loop shaping also consumes socket Z
as `s_vLeft`, completed by `Vector.CalcCross(up,forward)` for the rigid tracked
basis. Read the actual instance floats. A bounded
bridge-owned three-vector cache supplies only those position/up/forward values
for the recognized owned in-hands whip, with the original method retained for
missing pose, other owners and network-forced attacks. The original
`AdditionalSynchro` stays byte-for-byte unchanged: it places the root and first
cloth point, retains loop shaping, segments, clutch world anchor and physics.
Do not rotate the entire cloth, force an update/draw, change damage or guess new
attachment offsets. Cache publication and clearing check object identity and
readback; ambiguity retains the restore owner. Reuse vectors across frames.

The reticle uses the controller right-tip direction and tracked holding origin
only after hand/cache verification; it is a tool alignment aid, not a measured
collision endpoint or proof of a successful clutch. Isolated mouse-button and
space-bar names in hint/interaction presentation copies are translated to
L2/R2/Cross. Native strings and subtitle dialogue are not edited. Bytecode,
JNI lifecycle, ray selection and labels are host-tested; physical whip use and
approximately aligned reticle are accepted for exercised contexts. Exact
clutch, length/release, collision reach and broader climbing remain open.
