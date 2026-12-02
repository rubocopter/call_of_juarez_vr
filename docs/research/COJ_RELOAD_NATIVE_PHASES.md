# Native reload phase and observation contracts

[Research overview](COJ_RELOAD_OWNERSHIP.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. The [reference archive and scope](COJ_RELOAD_OWNERSHIP.md#current-regression-boundary) apply to these findings. Earlier candidate observations retain their recorded scope.

## Native request and completion

### Ammunition transfer and cylinder phase are distinct

In the pinned archive, `PawnArmed.WeaponReload(LWeapon;)Z` owns the native
capacity/reserve transaction. Non-whole-clip transfer is restricted to one unit
at bytecode offsets 85-90; weapon count and reserve are written through their
native Java owners at 130/143. The Peacemaker, Frontier, Walker and Cogswell
classes inherit this route. `WeaponFireAmmo.SetAmmoCount(II)V` clamps/stores
ammo0 and delegates to the base skin update; neither that path nor the
ammo/no-ammo skin selection establishes an individual chamber or drum step.

`ArmedPlayerBeing.OnHandStateFinished_Reload(IIZ)V` calls the transfer at 29
and emits `_WEAPON_RELOADED` at 113. The separate
`OnHandStateFinished_ReloadEnd(IIZ)V` calls `Weapon.ReloadRotate()` at 39,
when a weapon exists and its third boolean argument is false. `ReloadRotate`
adds `WpnVisual.m_fRotateReload` to `m_fRotate` and clamps the angle.
Peacemaker/Frontier visual constructors select `ColtDrum`/`GunDrum`, local +Z
and 60-degree attack/reload increments. `Weapon.OnPostUpdate()` applies the
accumulated value through native `RotateElementWithAnim(ILVector;FZF)V` at 44.

The persistent manual helper transfers directly while supervising body 21;
successful unit insertion alone does not prove a per-round cylinder step.
Adding `ReloadRotate` after each insertion would introduce a new mechanical
policy. The emitted game event forwards through the hint manager, not the
Java reload-end callback. These bytecode findings do not prove absence of
native animation events or qualify native transform composition. A future
mouth/clearance model must bind authored animation and observed displayed
phase to the same exact weapon owner; ammo count is not chamber occupancy.

`PlayerController.ExecuteInput(IFLjava/lang/Object;)V` action 31 calls
`ApplyReloadWeapon()` on a positive input edge. Its controller eligibility and
public `ArmedPlayerBeing.ReloadWeapon()` remain authoritative. The public method
rejects existing reload, computes reloadable ammunition for both desired weapons
and selects one hand. A genuinely empty support hand makes that choice
unambiguous. The protected `ReloadWeapon(I)V` only sets a desired reload state;
calling it directly would bypass public checks.

The pistol state machine has ordinary move/idle node 1, empty node 0 and reload
begin/body/end nodes 20/21/22. Alternate states carry bit 128 and remain outside
the initial gesture contract. `IsWeaponReloading()` observes desired states,
so it cannot alone establish current/destination readiness.

Reload begin/body/end callbacks own weapon skin, sounds and animation. Actual
round transfer occurs through `OnHandStateFinished_Reload` and
`PawnArmed.WeaponReload`: it resolves reserve, caps the transfer, writes both
weapon ammunition and reserve, and participates in reload-loop completion and
the weapon-reloaded game event. Frontier/Peacemaker logic defaults to single-round
loops; Schofield defaults to whole-clip transfer. Parameters remain authoritative.
`ForceReloadWeapon`, direct ammunition/reserve writes or direct completion calls
are not a demonstrated gesture-paced reload boundary.

## Initial hybrid gesture

The initial implementation requests the ordinary native reload after a deliberate
free-hand ammunition-zone-to-gun journey. It leaves native ammunition, automatic
reload, animation, sounds and events intact, and retains Square. The baseline route delegates the whole reload to native animation. The
experimental paced route below adds a visual token, not physical cylinder/ejection
ownership.

The passive reader admits the concrete classes in the current profile table above.
The initial hybrid boundary covered Frontier Regular, Schofield A/B and Peacemaker. The shipped Home01 opening `ColtPeacemaker` is the Peacemaker class;
omitting it would reject the tutorial pistol before gesture policy. Current, destination, desired and actual states must
all be 1 for the armed hand and 0 for the empty support hand. Actual, active and
desired weapon objects must match by JNI identity; the support hand has none.
Both hands reject attack and actual/desired/state-machine two-hand flags. Death,
carrying, reload, alternate states, replacement and unavailable observation fail
closed. A second bounded observation rechecks coherence before publishing the
opaque 32-bit `GameObject.GetThisID()` identity. JNI carries this value as a
signed `jint`; bit 31 is valid for LAA objects and must survive observation,
ticket matching and diagnostics. Zero and all-ones remain invalid sentinels.
Signed-positive admission rejected otherwise coherent single-pistol owners
after high-address allocation; host regressions cover both hands, native reload
recovery, readback, ticket publication and replacement with high-bit identities.
The caller supplies current local player generation, native gameplay epoch and
input context ownership.

These getters read shipped state. No ammunition-capacity, reserve-eligibility or
weapon-parameter helper is called: `GetWeaponMaxAmmoToReload` and parameter
getters can create native parameter objects on a cache miss. No native update,
trace, state change or reload is invoked by the reader.

Gesture policy is game-neutral, in XR metres, with physical trigger claims
retained until their own available release even after weapon-hand changes.
Native epoch loss/reacquisition, menu/wheel/equipment/interaction conflicts,
recenter, unavailable input/pose and stale samples cancel the journey. Completion
is a one-sample intent without a retry queue. Native reload continues to own
hand/weapon animation and the existing restoration path.

Initial policy, passive JNI and adapter checks covered the four original classes;
the current expanded eight-class profile is also host-tested. In both scopes,
the corrected hybrid gesture has operator headset acceptance for the exercised
Peacemaker context. Other contexts and interruption/recovery gates remain open.

## Cartridge-paced native completion

The experimental extension began with Frontier 1878 Regular and Peacemaker;
the current exact single-round profile table also admits Frontier, Walker and Cogswell. A fresh pickup/insertion arms a bridge-owned pending weapon
reference immediately before public action 31. The protected native request,
after public eligibility, validates the selected weapon, ordinary reload state,
single-round parameter, network ownership and non-multiplayer context before
any state request. Rejection clears pending and returns without starting reload.
Accepted state delivery transfers pending into a native-owned active reference
and hand. The bridge clears pending immediately after dispatch; renderer/context
cancellation cannot remove the accepted native limiter.

The ordinary reload completion still calls `WeaponReload` and retains native
round/reserve accounting and `_WEAPON_RELOADED`. The scoped limiter selects the
existing move/end route after one natural completion. Native end/replacement
reconciles active ownership. There are no direct ammo writes, forced completion
calls or parameter changes. Square, automatic reload, non-opted players and
Schofield retain native paths. Unknown class/archive hashes fail closed.

The pickup publishes a bounded cartridge visual token in the same captured
head-space geometry as both eye images. Fourteen bounded surfaces form a
controller-oriented brass/copper solid with per-eye back-face rejection. Its
tip pose matches the rendered apex and exposes local +Z inward. It is compositor
geometry rather than an individual native cartridge mesh and has no scene depth
occlusion.
An optional explicit insertion pose is supported by neutral policy; the active
adapter retains the validated grip-proximity gesture until a model loading-port
anchor is demonstrated. Native reload continues to own arm/weapon animation.

After a cartridge-paced request is dispatched, the adapter does not mint the
next token immediately. It first requires observation of the native reload
interval and then the same player, weapon, armed hand, input generation and
native gameplay context returning to ordinary eligible state. Only then does a
new presentation-only cartridge appear in the empty support hand. It does not
claim the trigger until a fresh press; a release near the gun requests exactly
one further native round, while a missed release leaves the token in hand for a
fresh retry. Context loss, owner/weapon replacement, native faults or lack of an
observed reload interval cancel the continuation. Tracking or support-trigger
availability loss during that interval also cancels it, as do non-finite poses,
regressing sequence/time, a gap over 250 ms or failed native observation.
Duplicate render polls cannot establish native progress or consume replenishment.
Native recovery can retain reload states and temporary two-handed flags after
`IsWeaponReloading` becomes false. A separate passive reader admits only the same
exact single-round pistol, actual/active/desired weapon object identity, empty
support hand and idle/reload-only native states. It retains an already accepted
continuation; it cannot start a new journey or replenish before ordinary admission
returns. Attack, replacement, observation failure and foreign states cancel it.
`HasSomethingInHand` conflates a carried object with the armed state machine's
two-hand animation ownership. Recovery therefore separately reads the pure
`HumanBeing.IsCarrying` predicate (`m_cCarriedObject != null`) twice. Positive
support occupancy is tolerated only when the armed current state and its own
state-machine two-hand flag explain that fallback, with no carried object,
zero support states and absent actual/active/desired support weapons. Initial
gesture admission still uses the original occupancy rejection. This distinction
is not permission to load while holding a world object.
During that verified interval, a held support trigger is consumed until a fresh
available release, including across subsequent context loss. This prevents native
cross-hand attack fallback while tracked muzzle ownership yields to reload animation.
This keeps ammunition,
capacity, reserve checks and completion timing native-owned while avoiding a
new waist pickup for every chamber.

The corrected paced recovery distinguishes temporary two-hand animation
occupancy from a carried object. Bounded live Peacemaker observations establish
replenishment and unit count/reserve changes. Native animation still takes the
hands in this legacy route. Persistent tracked loading is implemented separately
below; individual chamber geometry, clearance and ejection remain unresolved.

## Revolver hammer-cocking boundary

Read-only inspection of the original `code.pak` (SHA-256
`f9db47c166e03f23e37cbcdfd5344e4ad4c5c9134f35e8f6dcdf66db7e71ce12`)
finds mechanical mesh names in damage-FX parameter classes:
`WpnFXPistolSchofieldDamage` references `GunCock`,
`WpnFXPistolLemantDamage` references `GunHammerA`/`GunHammerB`, and
`WpnFXPistolDerringerDamage` references `GunHammer`. These are part-name
references, not independent hammer-state setters or proof of a cocking mechanism.
The archive's class payloads containing cock/hammer names are damage-FX classes;
this lexical inventory cannot rule out an unnamed or native mechanical boundary.

`WpnLogicPistol` selects `PlayerGunStateMashine`. Its `AddShotStates` constructs
begin/attack/end transitions and returns through the native state graph.
`ArmedPlayerBeing.OnHandStateStarted_AttackBegin` forwards to
`WeaponAttackBegin`/`Weapon.AttackBegin`; `OnHandStateStarted_Attack` forwards to
`WeaponAttack`/`Weapon.Attack`. `WeaponFire.AttackInside` reads and decrements the
selected ammunition count before the fire path, preserving native no-ammo,
damage and attack behavior. `OnHandStateFinished_Attack` can additionally call
`Weapon.AttackRotate`. Those callbacks are not a demonstrated cock-only request.

The authored Schofield player script separates ordinary fire loop frames 0–10
from end frames 10–18 at 30 fps, and alternate fire loop 0–7 from end 7–10.
Those ranges describe animation segmentation; they do not locate the hammer's
cocked endpoint or prove that a held frame can be detached from native firing.
The equipment track and player/hand track must be qualified independently.

A right-stick-back gesture is therefore **research-only**. A future optional
exact-weapon adapter needs a demonstrated uncocked/cocked transition and visual
endpoint, no shot or ammunition debit while cocking, one native trigger shot
per admitted cock, and invalidation on reload, replacement, death, UI or tracking
loss. Recentring/releasing the stick must be required before another cock;
holding it cannot repeat. Right-stick wheel, duel and mounted-cannon ownership
must retain their existing routes. Native alternate fire (action 20) does not
establish this boundary. No hammer writer, input binding or fire restriction is
enabled by this research.

## Persistent-session boundary

Original reload continuation traverses 21 -> 22 -> 20 -> 21. Pair-state reversal
can shorten visible closing/reopening, but still invokes end/begin/body callbacks.
An early zero-credit return from `OnHandStateFinished_Reload` prevents transfer
but still allows sounds, important-state bookkeeping and native cylinder rotation;
it also skips capacity/reserve termination. The completion callback ignores its
third boolean argument for transfer, so cancellation needs a no-transfer guard.

The original `StateMashine.Update()Z` transition boundary at bytecode offsets
54–63 precedes `SetCurrentState` clearing the old state, after transition
eligibility. It is the demonstrated logical seam used by the bounded-wait and persistent
manual derivatives below, not a general mesh pause API. The owner-scoped veto,
zero-transfer close and scoped tracked presentation are implemented and tested
at their stated boundaries; broader engine save/load/recovery remains open.

## Audited input, animation and observation boundary

The default Sense binding is left Square (`/user/hand/left/input/square`) to
`/actions/gameplay/in/reload`. OpenVR publishes `GameplayInputState.reload`;
the control mapper and command queue retain gameplay ownership/release barriers.
`JavaPlayerBridge` dispatches native action 31 after releasing the analog state
lock. `PlayerController.ExecuteInput` recognizes its positive edge;
`ApplyReloadWeapon` checks `CanApplyState` and invokes
`IControlledPlayer.ReloadWeapon()`. The public armed-player implementation
selects a reloadable hand before the protected state request. Holding Square is
not permission to repeat successful delivery.

Ordinary right/left Ray clips are `Ray_Peacemaker_Reload_R/L.anm` and
`Ray_Frontier_Reload_R/L.anm`. Their script tracks select 0–8/8–16/16–25
at 30 fps. Alternate tracks use different ranges and remain excluded. The weapon
tracks and player hand clips are separate resources, not a proven independent
runtime playback API. `PlayerStateMashine.NextFrame` advances current time and
delta; `GetMinAnimAdvance`/`GetMaxAnimAdvance` derive normalized advance from
current/start time, play time and duration. Morphing/pair reversal and weapon
state-time parameters also participate; clip frame ranges do not establish exact
wall-clock opening or transfer times. Completion tests normalized maximum
advance, then `StateMashine.SetCurrentState` clears the departing state and
dispatches the callback. The third callback boolean does not guard transfer.

`MeshObject` does expose native `PauseAnim(IZZ)V`, `SetFrame(IFI)V`,
`StopAnimSingle(IZ)V`, `PlayAnimAtTime(IFIZ)I`, `GetAnimFrame(I)F` and
`SetAnimSpeed(IFZ)V` (with additional overloads). These are real animation API
declarations, not a demonstrated reload pause API. The script state clock and
`UpdateStateTime`/`AnimationNode.PlayAnimation` continue controlling playback
independently. Pausing or setting a mesh frame does not establish that state
completion, ammunition callbacks or subsequent animation writers also stop.
The identifier/slot correspondence, scope of element animation blocks and
transactional resume/restore require observation before invoking these writers.

The ordinary Peacemaker/Frontier ammunition constructors assign six-round
capacity, null begin/end reload sounds and a body reload `SoundBuffer` for
`Data/Sounds/weapon/Frontier`, `Frontier_Ammo_Open`. The native reload-body route
owns this sound. The declaration is not proof of an insertion-specific sound or
of audible timing; no additional sound call or haptic event is introduced here.

Conventional and legacy-paced reload retain native hand/weapon presentation.
The persistent candidate below applies an owner-qualified exception for the
existing restorable independent-hand/weapon maps. This has scoped tracked-hand
acceptance without establishing a mechanical writer or exact loading socket.

The legacy-paced cartridge remains a value-only compositor token, not an engine object:
fresh free-hand **trigger** pickup at the waist, controller-oriented fourteen-face
solid, held travel and trigger release within 14 cm of the armed grip after the
minimum journey. Grip buttons retain their existing actions. Mere proximity
does not insert. A valid release produces a one-shot request; disappearance
signals token consumption, not successful native ammunition transfer. The ticket
and native callback own acceptance/accounting; the next token requires observed
reload and ordinary same-owner recovery. Invalid release, drop, timeout,
tracking/context loss and owner changes follow existing cancellation and release
barriers. There is no persistent `MANUAL_LOAD` state in this route.

### Default-off trace

`reloadTraceEnabled` in the existing camera control file enables the passive
`reload_trace` event. `tools/set_hmd_camera_control.ps1 -Mode reload-trace-enable`
and `reload-trace-disable` preserve all other control fields. Default false
performs no additional JNI reads. No hook, archive patch, animation clock write,
ammunition write, sound replay or presentation ownership change is introduced.

The exact-game reader admits coherent actual/active/desired identity for one
Peacemaker/Frontier, empty support weapon references, valid opaque 32-bit weapon ID and
native `cOwner` identity. It copies both current/destination/desired/actual state
IDs, animation IDs, current/start/play/duration time, minimum/maximum advance,
`m_fRotate`, pistol reserve and raw `GetAmmoCount(0)` readback. All JNI references
remain local; missing methods/fields, non-finite values, exceptions or replacement
discard the whole snapshot. The bridge rechecks player generation.

`InventoryAmmoCounterPistol.GetAmount/SetInternalAmount` explicitly back reserve
with `PawnInventory.nAmmoPistol`. The root `Weapon.GetAmmoCount` is a zero-return
stub and its setter calls the skin update, but the admitted firing classes
inherit `WeaponFireAmmo.GetAmmoCount(0)`, which reads `m_iAmmo0Count`; its setter
clamps/stores that field before the base skin update. Resolve the concrete
inheritance chain rather than interpreting the root stub as the live getter.
The trace deliberately labels sampled values `ammo_readback`: observing the
native call boundary alone cannot prove a completed runtime transfer. Correlate
the same-owner before/after counts and matching reserve with native HUD/events
before granting exactly-one-round runtime acceptance.

Bounded right-hand Peacemaker observations establish useful virtual
`GetAmmoCount(0)` values: admitted paced reloads change loaded +1/reserve -1,
full-gun requests leave counts unchanged and conventional Square can load the
remaining capacity. This does not establish per-chamber occupancy or generalize
to other weapon classes. Sampled begin/body/end play/duration is 0.3 native-clock
units, while transitions may traverse inside one update and reset the state
start time. State IDs alone do not identify every callback or actual ANM frame.

Events report old/new states, cartridge presence, entry/exit of the legacy grip
zone, reload intent, context/recenter/tracking/conflict cancellation and owner
policy. Ownership is labeled `vr_if_restorable`/`native_reload`/`unavailable`,
with `actual_draw_owner=unobserved`: dispatch policy is not proof of a rendered
pose. Before/after numbers are comparable only with the same player, weapon,
hand and native context; lost/reacquired observations establish a new baseline.
Unchanged polls and continuous time changes are silent; a pending input intent
emits once, and same-frame blocking-UI acquisition may emit one terminal loss.
Pre-dispatch render sampling can miss transitions traversed in one native update.
It cannot prove callback order, sound playback, an exact ANM frame or a safe hold.

Reader fault/replacement/reference-cleanup, event filtering and control parsing
are host-tested; read-only trace has bounded Peacemaker live evidence. Persistent
manual-session acceptance is separate and described below. No insertion credits
or second ammunition authority are used.

### Bounded pre-Clear wait probe — implemented, host-tested, bounded live-tested

`tools/coj_reload_wait_probe.py` is an explicitly selected archive derivative,
not the default reload path. `patch_coj_weapon_consumers.py --reload-wait-probe`
requires the same original archive/player identity plus original
`StateMashine.class` SHA-256
`d8bc41b303ee2b419c42dd3f93318c1f76e1c4ba1b51d2df824c4b846d2af8f8`.
Only those two classes differ from the existing five-class derivative. An unknown
class, missing closing state or foreign veto rejects experimental admission
before the native reload setter. An ordinary request without a paced ticket
retains the existing native route, including Square.

After the existing exact-class/local-owner admission, transient instance fields
bind the admitted weapon, hand and exact `PlayerStateMashine` to a nullable
owner reference on that machine. At the audited `Update()` offset 60, after
native `CanChangeState` and before `SetCurrentState`/`Clear`, that owner may veto
only its current body state 21. The first approved exit records a deadline 1.5
native-clock units ahead; unchanged waiting polls produce no telemetry. Deadline,
clock rollback/non-finite time, death, network-owner loss or changed
actual/desired weapon permits cancellation. The held logical state is not proof
that the actual mesh ANM or loading gate remains open.

For the admitted hand, the probe skips only the original `WeaponReload` call
and stores false in its native result local. Capacity/desired-state closing and
the rest of the callback still execute; the native result guard consequently
suppresses `_WEAPON_RELOADED`. No ammunition field is written or copied into a
second authority. `ReloadEnd` detaches the owned veto through its actual callback.
Machine replacement closes an obsolete body under zero-transfer ownership before
releasing it. Failed admission cannot fall through to a real paced transfer.

Explicit cancellation uses the demonstrated native `FindStateByID(22)` and
`SetCurrentState` boundary, retaining old `Clear` and new `Set`. A save prefix
cancels before the original `InventoryBeing.SGSaveChunk`; load cancels/clears the
old owner before original deserialization. Save layout is unchanged and transient
probe fields are not added to its native chunks. Native `OnHandStateStarted`
still performs `UpdateHandState` reconciliation. Exact engine save/load recovery
has not been run; prefix order and zero-transfer cancellation are host evidence,
not a claim of physical or full save-roundtrip validation.

Host tests execute the patched protected request, `Update`, `SetCurrentState`,
body/end callbacks and injected helpers. They cover timeout through ready and
another request, explicit cancellation, full/no-reserve counters, repeated
callbacks, other-hand isolation, replacement, death/network loss, invalid clock,
missing closing state/foreign veto and original-build rejection. All new symbols
resolve against the shipped class hierarchy and relocated branches target actual
instructions. Engine scheduling/skin and native transfer are stand-ins: this is
not a Chrome JVM verifier, actual animation playback or headset evidence.

Canonical preparation accepts `-ReloadWaitProbe` only with `-BodyIkAtStart`.
The staged archive, run manifest and `reloadWaitProbeInstalled` observation
marker record opt-in identity. Trace reads status 1/2/3/4 (armed/waiting/closing/
cleared) plus deadline only for that marked derivative; missing symbols discard
the observation. The marker does not enable/disable native behavior at runtime.
The archive probe is removed by normal `finish` restoration. Disabling tracking
does not accelerate its native clock; the bounded zero-transfer close resumes
with native updates. Immediate tracking/menu/mod-disable cancellation remains a
gate for the future persistent session.

Bounded right-hand Peacemaker runtime evidence establishes armed -> waiting ->
closing -> cleared status, approximately 1.5-native-clock deadline exits and
earlier desired-attack exits, with no reload transfer under probe ownership.
Native Square, automatic reload and shooting recover. A first cleared sample
can already include a shot; compare reload accounting within owned intervals,
not count equality across a whole cleanup frame.

The clip shows original hand/arm movement. This probe grants zero rounds and
has no persistent `MANUAL_LOAD` or Square preparation; mechanical hold,
save/load and broader interruption behavior remain unqualified. The logical
veto seam is reused by the persistent candidate below. Repeating the probe is
not necessary to establish that already observed seam.
