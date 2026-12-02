# Equipment aim and contact research

[Research overview](COJ_ARM_SKINNING_AND_AIM.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. Candidate observations retain their recorded scope; consult current validation before inferring support.

## Native holding socket and child weapon

The four inspected original long-gun assets (Winchester, WinchesterScope,
Remington and RemingtonSawOff under `Data/Player/Equipment`) have `Holder` but
no `HolderL`/`HolderR` or named foregrip. Remington's `BarrelL`/`BarrelR` are muzzle
candidates, not support sockets. The fallback lookup below therefore does not
establish a second physical grip. Proximity/grip support needs a qualified
support-hand full frame relative to the weapon, including native fire/cycling
ownership, before admission. The player's naturally animated left holding socket
was the prototype's initial reference. The operator identified it floating away
from the Remington and confirmed that grasping that remote point acquires and
moves the rifle. Native acquisition/application events corroborate the narrow
behavior; this rejects the socket's translation as physical fore-end contact.
The current prototype uses the measured mesh contact below, retaining the socket
only for anatomical orientation and verified hand mapping. The acquired contact
remains fixed in weapon space through admitted native fire/cycle states 30..38;
it is not reseeded from their animated hand motion. Exact
Winchester, Remington and SawOff classes require repeated right active/actual/
desired object equality, empty left slot, coherent four state getters and three
two-hand flags per hand, alive/not carrying/not reloading. Exact scoped Winchester
also has independently measured support below; unknown classes reject. This is
host-tested admission, not measured physical grasp acceptance.

The adapter's neutral solver receives metres and returns one rigid map without
scale. Both hands/socket parents move before the child weapon commits; retained
weapon object and mapped left support frame are rechecked before commit,
verification and ray publication. Restore retains the original references and
preimages until parent and child readback succeeds. A coherent same-ID replacement
cannot acquire the old transaction or its cached ray. Fresh L1 within the 10 cm
prototype acquisition zone claims support; collapsed spans below 5 cm or support
spacing residual above 20 cm cancel. These ergonomic bounds need visor judgement;
they do not establish a native contact volume. Native right fire and automatic
reload retain their original timing and permissions.

### Measured long-gun contact

The original meshes contain separable wooden fore-end triangle islands. Packed
positions decode as signed 16-bit XYZ times the serialized scale plus origin;
decoded bounds agree with the node's serialized bounds. Welding seam vertices,
connected-triangle inspection and original atlas colors identify the wood.
Material ID alone cannot distinguish it from metal. Full node transforms use
row-vector local times parent; diagnostic views do not redefine native axes.

| Exact class | Original mesh SHA-256 | Owning element | Wood triangles | Local AABB centre, cm (X,Y,Z) |
| --- | --- | --- | --- | --- |
| WeaponRifleRemington | `d086f18770302d6dd176543d417dc3f929e9ad2ce5b772b89fcfe7e930e7e596` | GunBarrel | 122 | (0.001855, 0.731875, 10.743126) |
| WeaponRifleRemingtonSawOff | `bb8ae35d14e9d34945b33477dc5ae6d226a2ebd7970730249f01dead9c5c2343` | GunBarrel | 122 | (0.002069, 0.732127, 10.742139) |
| WeaponRifleWinchester | `be1f0508ea41e809a413256c295ba75b02eeaf7df935c3c1dfb6e623a8ee320e` | GunBody | 84 | (0.009580, -41.159535, -4.031803) |
| WeaponRifleWinchesterScope | `a989d5c4bcaad39e250a0fcaa070c985ec832ec51e2f48e6f2d62eb580d532cd` | GunBody | 60 | (0.009580, -41.159535, -4.031803) |

Assets are under `Data/Player/Equipment/<model>/<model>.msh`. Remington wood bounds
in GunBarrel centimetres are (-1.456061,-0.661657,-0.489324) through
(1.459770,2.125407,21.975575). The point is a geometry-derived interaction anchor,
not a measured palm surface, native collider or ergonomic hand fit. No headset
offset, barrel-axis approximation or larger capture radius follows from it.

Read the named element on the retained exact weapon and recheck its identity
alongside Holder, player socket, equipment and state reads. Transform the profile
point by that full live element frame, then express it relative to weapon root.
Preserve native left_hand orientation separately and map its current anatomy to
the solved contact. A missing/invalid mesh frame rejects instead of falling back
to the detached player socket. Contact element replacement cancels the claim.
The scoped mesh's independently decoded 60-triangle wood island has bounds
(-1.752137,-56.974736,-6.475970) through (1.771298,-25.344335,-1.587635) cm.
Its centre matching ordinary Winchester is a measured result, not inherited
geometry. Pinned `PlayerGunStateMashine` creates alternate idle129 and shot
start159; `AddShotStates` constructs start-1 through start+7. Exact scoped
support therefore additionally admits idle129/fire158..166, retaining the same
owner/flag/frame/restoration checks. Other classes do not inherit that state bank,
and alternate reload/unrelated states still reject. New acquisition during a
firing transition remains excluded. This adds no manual loading permission.
The optional L1 guide and distance admission share the ordinary right-hand map
of this same point, before the solver rotates toward the left controller.
Frozen weapon-local contact retains native-cycle continuity and restoration.
Host regressions cover independent player-socket motion, child-element rotation/
translation, missing/replaced mesh frames, frozen cycling and paired native
transactions. The operator subsequently accepts the corrected Remington
bimanual grasp, closing that model's reported detached-contact defect.
Winchester/SawOff placement, detailed finger fit and unreported sustained-cycle/
recovery cases remain unqualified. This acceptance adds no manual reload route.

The exact `InvObject.GetOwnerElementID` chooses `Left_hand`/`Right_hand`, with
`Bip01 L/R Hand` as fallback. The Ray/Billy meshes contain the lowercase holding
socket as a child of the corresponding hand bone. `InvObjectInLeftHand`/
`InvObjectInRightHand` resolve that owner element; `ShowInvObject` inverts the
weapon's `HolderL`/`HolderR` (with native holder fallbacks) and calls
`owner.AttachChild(weapon, ownerSocket)`. The holding socket and wrist bone are
therefore separate exact-game ownership boundaries.

Live barrel observations disprove the previous order: a weapon verified before
the hand overlay changes position and direction after the parent hand is moved.
The current transaction captures the weapon before any parent writes, maps the
hand and socket rigidly, then applies the child weapon and verifies its muzzle
after both eye draws. Restore moves the parent hand/socket back first and then
restores the captured child, retaining both owners if parent restoration fails.
The tracked grip anchors the native holding socket rather than substituting the
wrist pivot. For an unarmed hand, the authored socket maps to absolute controller
grip orientation; it does not retain a fit to the first animated/controller pose.
Socket mapping, rollback and both-eye verifier rejection are host-tested.
Sampled diagnostics correlate the original OpenVR grip and tip quaternions
with the authored socket, native wrist and target wrist bases by frame. The
hand record identifies free, boxing and weapon routes and tags manual reload.
Use aligned controllers and a steady free-left and armed-right pose to
compare the runtime frames and native anatomy. The records report a mapped
target and do not establish skin fit or perceived controller alignment.
Exercised independent-hand grip/wrist comfort and side-on/rolled pistol coherence
have operator acceptance. Broader equipment, anatomy and recovery remain separate
gates; this does not accept the legacy connected-arm solver.

### Native free-trigger fallback

In the pinned original archive, `ArmedPlayerBeing.Attack(IZ)V` maps the requested
hand to its opposite at offsets 6–32. After trying `Attack(requested,requested)`
at 166–172, failure retries `Attack(opposite,requested)` at 175–178. The fallback
is symmetric: an empty right hand can reach a left-owned SawOff just as an empty
left hand can reach a right-owned Remington. Pistol/bow permissions and the
protected two-argument attack method still govern the native result; a binding
or this static branch alone does not demonstrate a shot.

The exact-game ordinary-fire adapter therefore resolves separate left/right
trigger-block flags after non-fire equipment dispatch. Every hand's retained
active/actual/desired tuple must agree by JNI object identity, then all six slots
are reread after exact-class resolution. A sole exact Winchester, Remington or
SawOff blocks only the empty opposite hand; both occupied hands, no weapon and
unrelated classes retain native routing. Failed/ambiguous reads withhold both
ordinary triggers. Independent physical holds remain consumed across equipment,
focus and source loss until each trigger's own fresh available release. Neither
geometry nor an idle state is required. Host JNI/policy/bridge regressions cover
both directions and late replacement; the new mirrored route has no physical
acceptance and enables no new support grip, optic or manual loading contract.
After a failed tracked restore, retained preimages still forbid classification.
Once verified cleanup retires them, this read-only boundary can recover native
fire even though sticky fault flags continue to quarantine all tracked writes.
Recovery neither resets those flags nor bypasses physical trigger release.

## Exact bow holding and aim boundary

Original `Data/Player/Equipment/Bow/Bow.msh` SHA-256
`d16928ae927620f567f8384c65c190459460d042ac4cf8b05e9e8eb3d2e27d53`
has `Bow`, `DBowHolder`, its bone chain and `DArrow`, with no `Barrel` or `Holder`.
`WpnLogicBow` does not replace the inherited `Barrel` name, so the native barrel
element is absent. `Weapon.GetBarrelOrigin/GetBarrelDir` then use object position
and forward (+Z); the firearm's negative barrel-X convention does not apply.
`InvObject.GetElementID` has an explicit `DBowHolder` fallback.

The earlier generic negative-barrel rejection excluded this bow from tracked
weapon mapping and verified reticle publication. That explains an unadmitted VR
pose, not every possible physical aiming defect. The exact-class exception must
prove `WeaponBow`, its authored holder and one stable actual/desired native hand
owner (normally left), including native two-hand flags. `GetActiveWeapon` can
alias that same object in both slots and cannot assign the visual owner by loop
order. The other alias gets no second weapon map or ray.

Use one scoped rigid map for the native holder, bow root/+Z and verified ray;
preserve controller pitch/roll, native attack semantics and native shot
accuracy/trajectory. In original `ArmedPlayerBeing.Attack(IZ)`, hand 0's pressed
input calls `TurnOnAlternateFire` and returns; hand 1's pressed input can attack
only while `m_abAttackHandState[0]` is true and the bow hand is in an alternate
state. The pressed=false branch performs no attack here. Thus the inherited
right-trigger path alone is tension/alternate control, not a release-to-shoot
contract. That static finding explains why the physical gesture below needs its
own native channel supervision. Earlier unsuccessful trigger trials are
superseded by scoped positive operator feedback on the implemented physical
draw/release route; broader consistency and recovery remain separate gates.
Missing barrels on other weapons still reject. Mesh/arrow
agreement, both-eye reticle alignment and campaign usability require eligible
headset evidence; that pose correction alone implements no physical string draw
or predicted arrow-impact marker.
The later physical gesture uses the authored DArrow point only after strict root,
holder and arrow frame reads and repeated exact left-owner proof. It freezes that
point relative to the root for the grab, while the mapped root continues to follow
the left hand. Physical right-hand retraction and current separation both bound
draw progress; a moving left bow alone cannot manufacture tension. Capture and
reach distances are ergonomic policy, not measured anatomical acceptance.
After capture, continuous sideways/slack movement relaxes shot tension while
keeping the physical R2 hold. An off-axis release cannot attack; hard ownership,
tracking, timing and overreach guards retain cancellation semantics.
`HumanBeing.GetAttackState(0)` observes the original held-right flag.
`WeaponOperate.def` identifies ALT_START=131 and ALT_MOVE=129; only settled 129,
native `CanAttack(1)` and the observed held-right prerequisite admit release.
The adapter pulses the original left attack channel internally once, without a
physical L2 requirement. Its native right hold remains until the original attack
entry counter changes, or freshness/context failure or a bounded abort; that
counter observes an attempt, not an arrow/hit. Native ALT_START animation has an
authored 0.2-second duration. No normalized native tension field was demonstrated;
the gesture does not write animation time, projectile speed or damage.
Original `ArmedPlayerBeing.CheckBulletTime` independently turns off alternate
fire when right is released, and also when BulletTime is absent/stopping while
the bow is alternate and past ALT_START. Native right-held and alternate mode are
separate flags, so settled ALT_MOVE can end with right still held. Unchanged
digital VR input does not create another native Attack press. The narrow patch
replaces only the latter expiry call with a private guard: a transient nullable
`cojvrPhysicalBowDrawWeapon` must match repeated current actual/desired left bow
reads, exact WeaponBow class, native bow hand/right-held and non-network play.
Missing or changed ownership follows original TurnOffAlternateFire. The original
right-release call and surrounding concentration lifecycle remain unchanged;
the bridge clears admission on release/completion or any context failure.
Wheel/conflicting actions and mapper trigger-rearm barriers cancel the gesture.
Failed hand/weapon verification invalidates its owner through both eyes and clears
captured controller feedback. Native scheduling, actual spawning and visual
string/arrow agreement retain their separate evidence limits.
The independently created `WeaponBow.m_cArrowMesh` is a different MeshObject
loaded from BowArrow.msh, attached by `ShowArrowMesh` to the player's native
Right_hand/Bip01 R Hand. Bow's DArrow is not that object. Its current animation
and parent must be observed together; bind constants cannot replace animated
element frames. Hide/Show, deletion and save loading can detach/replace it.
`DropArrowAmmo` also reads the separate object's world position and forward for
native ammunition creation, so a temporary pose write is not proven visual-only.
The copied-value observer and full affine reversible map establish mathematics,
not a native retained-reference/preimage/restore transaction or string endpoints.
The bow-root map does not introduce a writer for that separate object. A coherent
root ray does not prove drawn-arrow alignment or physical string interaction.

## Scoped rifle optics and shot agreement

The scene-scope adapter and its optical sight currently use the same verified
pre-spread muzzle ray. The two-hand path rereads the barrel after parent/socket
and weapon writes; moving the child before the hands would invalidate that
agreement. The scope retains head translation and a magnification-compensated
binocular baseline. Its reference point is on that ray at
`min(5000 cm, 0.95 * far_plane)` camera-forward depth, not a native impact.

Projection characterization demonstrates finite-depth parallax: an off-axis
muzzle viewed from a head-centred camera moves on screen as the target depth
changes, even for points on the identical unspread ray. Magnification increases
that displacement. A common frustum translation or constant crosshair offset
cannot remove it at arbitrary near and far depths. This identifies a limitation
of the present optical model, not the cause of the operator's reported miss.

The exact `ArmedPlayerBeing.GetFireDirForWeapon` retains native per-hand accuracy
and randomized direction; the naturally scheduled `WeaponFire.AttackFire`
vector overload subsequently receives ballistic/visual origins and directions
after accuracy/pellet composition. Missile initialization can additionally apply
owner velocity and gravity. Neither a published tracked cache nor an attack/FX
counter proves the final projectile ray or impact. Calling the random direction
getter merely to observe it would change the shot and is forbidden.

Qualify naturally reached firing vectors and the meanings of native hit-vector
arguments, with same-weapon, capture/pose and target-depth correlation, before
changing optical zero, viewpoint or native spread. No constant reticle bias or
ballistic mutation is admitted by this characterization. Actual zoomed shot
agreement remains physically rejected in Validation.

## Shot visualization and emitter ownership

Matching hand/weapon readbacks through both views and successful restoration
establish transaction coherence, not actual attack consumption. Exercised pistol
shots, flash/smoke/light, impacts, water and destructible bottles are operator-
accepted. Actual missile birth/first-draw vectors remain unmeasured; a rearward
yellow streak alone is not evidence of an inverted ray.

`WeaponFire.AttackFire` separately reads ballistic origin/direction and visual
origin/direction, passes the visual origin to the shot light, and applies native
pellet spread to both rays. `GetFireDirVisualizationForHand` previously sourced
`m_avAimDir`, bypassing the tracked `GetBeingLookDirDevForHand` path. The current
patch substitutes only that base-vector selection; the original accuracy and
rotation suffix remains byte-for-byte intact.

The local yellow trail has a separate native missile-mesh consumer:
`AttackFire` copies the visual origin and velocity into `Missile`, loads the
configured mesh, then calls `Missile.UpdatePosition`, which sets world position
from `visualizationPosition` and direction from `visualizationVelocity`.
In the pinned original, `ControlObject.SetDir` (`+0x88540 -> +0x87B50`) builds
the world frame through `+0x1F3150`, placing the normalized input in its **+Z**
row. The shipped `BulletTrail_Glow` mesh has identity orientation and packed
positions spanning **-45.6856 to 0 cm along local Z**: an authored rearward tail,
confirmed by an isolated host geometry projection. It is independent of the
combustion/smoke emitter frame. A streak behind the muzzle therefore does not
by itself demonstrate reversed ray direction or a wrong launch origin.

`NewMissile` activates a pooled missile before the caller initializes its shot
vectors; `AttackFire` finishes with `UpdatePosition` before returning. Static
inspection does not establish whether any draw can observe the intermediate
state. Safe diagnosis must correlate the actual attack/hand and missile identity,
post-spread visual origin/velocity, birth time, first update and first rendered
world frame with the same visible muzzle pose. This distinguishes the authored
tail from stale launch data or premature visibility. No direction negation,
origin offset or forced FX update follows from the current evidence; actual-shot
birth/first-draw correlation remains open.

`WeaponFire.ExecFXFire` originally attaches combustion and smoke to the
weapon/barrel element. A render-only weapon restores before native update, so
that attachment cannot own a persistent VR effect. The exact-class patch keeps
emitters detached, with null parent and element -1, and uses the verified muzzle.

The native `FXCreateParticleEmiter` handler (`ChromeEngine3 + 0x1102D0`) passes
its two world vectors through `+0x10EEC0` to `+0x10E850`. The second vector fills
the emitter's **+Y/up** row; it is not a barrel-forward vector. Shipped barrel
combustion/smoke definitions emit along **local -X**, agreeing with
`Weapon.GetBarrelDir = -GetElementLeftVector`. Supplying the shot direction as
emitter up loses the authored barrel axes and visibly misdirects the effect.

The current patch creates the same configured emitters with no direction
argument, then calls the shipped `FXSetStartXForm(handle, position, up, forward)`
(`+0x10F250`). That method stores up and derives +X from up cross forward, but
only writes the starting matrix at emitter offset +0x18. It does not commit
the active world transform or previous position. The successful null-parent
creation path also bypasses the attached emitter's link/update boundary.

The patch therefore follows the starting-frame write with shipped
`FXDetach(I)Z` (`+0x10EFF0`). Its valid-handle path calls `+0x10E420`, which
clears parent ownership, recomputes the active world transform through
`+0x10E0A0` and copies current position +0xE0 to previous position +0xF0.
That commit also applies to an already detached emitter. A failed frame write
or detach/commit deletes the newly owned nonzero handle once; no failed handle
is published as committed. Host bytecode tests model starting and active
transforms separately, including creation, frame and commit failures.

The bridge publishes measured barrel up/forward beside the shot origin/direction,
checks the complete barrel basis through both eyes, and clears all four vectors
per hand together on failed publication. No guessed muzzle translation or global
particle-definition change is involved. A failed full-frame effect write deletes
that emitter; a zero creation handle is never mutated. Other players, missing
caches, unknown hands and forced-network attacks retain the original method.
Fire actions 9/10 are delivered only after current muzzle publication; non-fire
actions and their native analog/snap/reload semantics keep their earlier order.
Bytecode execution, unchanged spread suffix, shipped Java verification and
deployment restoration are host gates; effect appearance and shot alignment
remain physical gates.

Exact `WeaponFire.AttackFire` and `OnHit` prefixes count local tracked consumer
entries without replaying either method or querying spread. The verified
`ExecFXFire` path additionally records configured, created, committed and failed
emitter masks. Periodic JNI observation reads five counters/status fields and
the last successfully committed comb/smoke handles as one complete observation
from each active weapon and clears partial reads on failure. Unavailable reads
are reported at the same bounded observation cadence. Counters belong to weapon
instances, can change on equipment replacement and can appear on both hands for
a shared two-hand weapon. `OnHit` entries are not one-to-one shot counts; FX masks
describe the latest verified FX call and can persist across a suppressed shot.
These counters
distinguish native consumption from input dispatch; they do not establish
visible muzzle effects, wall impacts or shot alignment.

The factory inserts detached emitters into the manager's update/draw membership;
null parent alone does not demonstrate a missing update. Native global FX enable
gates both paths. Particle draw chooses renderer camera +0x1B0, falling back to
+0x1B8, and can reject empty particle sets or their bounds. The full render-view
wrapper includes the FX stage and queue flush. Creation/commit masks cannot
establish first update, emission, lifetime, culling or actual pixels.

The exact-build observational probe copies and rechecks the global enable word
and particle camera before/after both eyes. Live samples show FX enabled and the
camera matching each eye. It does not force flags or call update/draw.
Emitter handles are manager-local. A fresh `Weapon.GetThisID` follows the
demonstrated handle+4 -> binding+4 -> GameObject chain. Native `FXIsEnabled`
at `0x10F120` then follows owner+0x24 -> module+0x370 -> manager. Its slot table
is manager+0x18, capacity+0x20 (grow `0xFCA80`), with 16-byte slots and a high-16
generation match. Active count+0x1C is not a capacity bound.
The read-only sampler rechecks that chain, slot and subtype. Only simple
vtable `0x2FDE7C` and rotated `0x2FDEB8` expose live/emitted/expired counters
at +0x40C/+0x410/+0x414. Their native update resets emitted/expired each tick.
Emitter+4 is its manager; clock manager+4, birth emitter+0xC, lifetime+0x10
and scale+0x14 govern expiry before update. Active/previous positions are
emitter+0xE0/+0xF0; enable/render bytes are +0x5C/+0x5D.
The bounded reader is host-tested; first update, destruction/culling and actual
pixels remain unobserved. Replacement and unreadable/unknown types produce
unknown observations, not zero particles. Last committed handles are cleared
at each tracked FX entry before creation and alone do not establish liveness.

## Weapon direction and origins

Exact shipped bytecode establishes separate ownership paths:

- per-hand fire direction ultimately reads `m_avLookDirDevForHand[hand]` and native accuracy/spread remains downstream;
- visual origin uses `m_avAimFromPoint[hand]`;
- ordinary local ballistic origin reaches `Being.m_vLookFromPoint`;
- the network-forced branch uses separate network state and remains untouched.

The grip/tip axes now drive a rigid map of all measured weapon element world
frames, using `FromUpForwardPosElementWorld` rather than the general object
setter. `ControlObject.FromUpForwardPos` enters `+0x878F0`, which calls the
rejected recursive `+0x82F00` notification path. Measured wrist-to-muzzle offset
and internal animation geometry are preserved; barrel readback verifies the
result before cache publication. Restore is nested inside the arm/pelvis
transaction, actor-relative and verified. A shared two-hand weapon has one owner.

`InputDigital.Translate` chooses a hand state, while actual attack follows
later through `OnHandStateStarted_Attack -> WeaponAttack -> Weapon.Attack`.
The earlier trigger-edge global-origin publication is removed because native
updates reclaim the field. Nullable per-instance origin/direction vectors added
to the exact class are instead consumed by `GetFireOriginForWeapon`,
`GetFireOriginVisualizationForHand` and `GetBeingLookDirDevForHand`. Null vectors,
unknown hands and network-forced fire execute the unchanged original methods.
Native accuracy/spread remains downstream. Only the bridge-resolved player gets
verified muzzle vectors, cleared at invalid/menu/generation boundaries.

The class and original archive SHA-256 are pinned. A journaled staged archive
retains all other payloads; finish and interruption recovery restore the original
archive byte-for-byte. Host execution covers injected hand/fallback paths, and
the shipped Java 1.4 verifier accepts the patched class. Geometry/cache telemetry
does not prove actual-shot consumption or physical alignment. The current
gameplay reticle uses the measured muzzle ray when verified and stays isolated
from the menu pointer.
