# Body and equipment contracts

[Architecture](../ARCHITECTURE.md) · [Validation](../VALIDATION.md)

## Optional revolver flourish

The exact-build adapter admits idle Schofield (base, A and B), Peacemaker,
Walker and Frontier (standard and 1878 Regular) objects independently per hand.
The adapter samples the controller aim and optional button contact once per
producer frame. With the thumb on right Circle or left Square, a short
upward or downward pitch stroke chooses the direction of one 0.48-second
turn. Each new stroke requires a brief settled wrist. The native click and
fire actions keep priority. Each eye borrows the same transform about the
visible index finger's middle joint and restores the ordinary tracked weapon
frames before capture. The verified muzzle ray and world up determine the
rotation axis so both hands follow the same direction convention.
The original native preimage stays owned by the outer weapon transaction. A
failed visual verification or rollback rejects the eye pair. Gameplay firing,
reload and ray publication occur outside the cosmetic writes. Completion pulses
are optional and require a fresh native upload with matching hand and input
ownership. The log records the direction at start and the completion hand.
The gesture has scoped operator acceptance on PS VR2 Sense. Live receipts
include rejected stereo pairs. Other controllers and exhaustive paired-eye,
pivot, interruption and comfort checks remain unqualified.

## Tracking, locomotion and body ownership

Native actor position, collision, grounding and locomotion remain authoritative.
Analog movement preserves the shipped per-axis 0.04 shaping and float actions 4–7.
Controller axes receive native shaping before residual HMD yaw rotates the
result into the actor frame. Shaping after rotation erased small lateral
components during careful gaze-directed movement. Native float dispatch uses
a 0.00001 noise tolerance so slow gaze changes are not swallowed by its cache.
Zero/nonzero transitions always dispatch, including sub-tolerance values:
native horse reins interpret the sign as a full turn-rate target. A successful
analog batch caches only the axes actually delivered; another axis's update
cannot acknowledge a skipped delta or erase accumulated movement/release.
A failed native analog batch leaves its state uncertain, since a callback can
write before throwing. Recovery resends all four axes and remains pending until
lock/delivery/unlock/apply complete; a fire/shoulder-only phase cannot acknowledge
that recovery. Neutral cleanup must not trust the last acknowledged zero values
to describe a partially mutated native controller.
The existing movement-trace opt-in also observes actual JNI dispatch entry,
duration, phase and turn inhibition/rearm, with distinct frame/pose/native-context
and player/input generations. Native action and yaw acknowledgements retain
partial failures; they do not establish displacement. Unknown input-sample or
device identities stay zero. The bounded sink never adds native dispatches;
formatting/clock/log work is absent once disabled or capped. Summary p99 retains
the existing percentile convention. These diagnostics attribute observations,
not a measured pacing improvement or a resolved external stutter report.
Native speed coefficients and physics remain authoritative. Verified on-foot body
yaw follows every HMD yaw change, without the former 35-degree free-look cone.
The previous committed actor yaw is removed once from tracked camera, hand and
weapon mapping; the new target commits only after stereo restoration. Duel,
movie, settings and native ownership guards still apply. Every mapping consumer
qualifies that committed reference against the available player and generation;
a replacement cannot leave hands/pelvis using yaw already rejected by the camera.
This continuous-follow change has host coverage and scoped operator headset
acceptance. Ordinary controller turning
defaults to continuous
yaw: a 0.25 stick deadzone, proportional speed up to 90 degrees/second and
monotonic elapsed time, mapped to the native yaw sign by the game adapter.
Unavailable/context-changed input, regressing time or gaps over 100 ms reset
authority until a fresh centered sample. Duplicate timestamps and later input
phases never replay rotation. The native settings selector can request smooth
turning or one 45-degree snap per deliberate stick deflection. Mode changes also
require a fresh centered sample; native sign/permissions stay in the adapter.

Room-scale camera and controller targets share tracking-Z/yaw conventions.
Only horizontal room-scale displacement enters the render-only pelvis overlay;
vertical actor position stays native. Physical crouch height uses a calibrated
hysteresis and compensates duplicate native camera descent without altering
collision. While L3 owns crouch, the camera uses the greater of the physically
tracked descent and the native crouch drop. On L3 release, the same rule
covers native recovery until the physical crouch owns the view or the
native camera reaches its standing reference. The correction reaches controller and interaction
anchors. Recenter/player/mount changes invalidate the relevant references.
Native root updates affect child animation and gameplay events. The offline
ANM sampler evaluates bounded original cubic
channels, native rotation modes and local-times-parent matrices without invoking
the engine. Hash-bound Ray/Billy profiles recompose eight leg elements below an
explicit pelvis anchor; authored root/pelvis motion remains unapplied. The local
`vr-physical-walk-pose` experiment samples these eight leg transforms from a
locally generated table, advances phase using fresh horizontal HMD displacement,
and blends against the natural leg pose before both eye passes. It requires a
grounded, stationary native actor on foot and a retained visual pelvis owner.
The scoped writer restores the pelvis first, then the retained leg hierarchy,
with whole-chain readback and actor ownership retained on failure. Native stick
locomotion retains authority. Mesh consumption and foot contact require live
and headset evidence. See [animation ownership](../research/COJ_PHYSICAL_WALK.md#physical-walk-animation-ownership).
The bounded batch sampler admits original resources once per model/track and
preserves single-frame pose identity. Offline direction-transition analysis
compares position and rotation of the eight recomposed elements under one
pelvis anchor. The discrete closest-position phase seeds a smoothstep blend.
The comparison can advance each clip by a normalized phase increment or by the
same centimetres using each clip's authored cycle length. Both paths compare
the blend with a hard cut over the same samples. Translations interpolate in
local space and rotations follow the shortest quaternion arc before hierarchy
recomposition. The assigned distance advances authored phases only. Grounding,
physical displacement and native motion remain separate authorities.
Transition reports also retain the maximum position and rotation change among
the four foot and toe frames, with aggregate worst-step metrics for both paths.
These are bone-origin measurements under the common fixed pelvis. They provide
no sole geometry, contact state, world travel or runtime transition authority.
The opt-in distance-mode reversal search (report schema 4) enumerates the
bounded target phase grid independently for the blended and abrupt paths of
Forward/Backward changes. For each initial source phase, selection minimizes
the worst sampled distal position change, then positional RMS, distal rotation,
rotational RMS and finally the target index. The baseline comparisons and
lateral transitions retain their previous semantics. The optimized phase
selections and aggregate metrics are offline evidence under the same fixed
pelvis and authored distance model.
The movement trace observes the pelvis and eight leg bases at selected render
boundaries under one player generation. The observation performs no body
writes and provides no authority for a render overlay.
The offline report compares entry directly with the post-restore sample as
well as the successive render stages. Between frames it compares entry to
entry and prior post-restore to next entry only for consecutive, complete
observations with the same actor, renderer generation and element layout and
a non-regressing pose sequence. These getter deltas preserve the distinction
between changes during the render transaction and changes between transactions.

## Body IK

The active `-BodyIkAtStart` presentation uses independent native hands with the
original torso/legs and hides the partitioned connected arm mesh only while
those hands own presentation. Twenty named forearm/twist/hand/finger/socket
frames per hand receive one rigid map. Armed hands share the verified weapon
map; unarmed sockets use absolute grip orientation. Connected-arm span fitting
and IK remain rejected diagnostics, with observation gated by movement tracing.
The [arm research](../research/COJ_ARM_SKINNING_AND_AIM.md) owns mesh hashes,
hierarchy, exact writers, measured grip points and rejected anatomy findings.

Parent hand/socket maps apply before the child weapon. Restore returns the
parent before its captured child, then the outer pelvis, rebasing positions by
actor translation. Removing an outer pelvis offset adjusts retained inner
captures exactly once. Failed restoration retains references/preimages, blocks
further mutation and prevents native closing callbacks or watchdog renewal.
Player replacement never redirects cleanup to a new actor.

Native animation owns conventional reload. The persistent manual route keeps
scoped weapon/independent-hand presentation only under positively verified native
reload ownership. Its exact policy is `READY -> OPENING -> MANUAL_LOAD -> CLOSING
-> READY`: fresh Square prepares/closes, free-hand trigger pickup/journey/release
requests one synchronous operation, and the armed trigger can close only in
the native waiting phase. A press during opening or per-cartridge replay is
consumed through physical release, including across the return to waiting.
Exact profiles distinguish one native unit, a selected indexed unit and one
native whole-clip operation. Native ammunition, reserve, capacity and mechanical animation remain
authoritative. Invalid/unknown ownership cannot fall through to conventional
reload; only positively identified unsupported contexts use that fallback.
The [reload owner](../research/COJ_RELOAD_PERSISTENT.md#persistent-manual-candidate--scoped-headset-acceptance)
retains helper signatures, native state/clock boundaries, restoration, legacy
hybrid/paced/wait contracts and their evidence limits.

Post-.5 reserve and JNI hardening is host-tested only. Positive current reserve
is required to offer/carry a cartridge; reserve loss withdraws continuation but
retains native waiting/close supervision and physical release claims. Replenished
reserve cannot rearm a held trigger. Optional zero-reserve coaching uses the
current reload binding without issuing a close command. Helper success requires
the original player/generation after lookup and callback, with no JNI exception.
Rejected/faulted insertion stops presentation/supervision before publication and
never retries. Completion, failed preparation and fresh sessions clear old tokens.
The gesture's final consumed release sample cannot recreate the session's
persistent trigger claim. Replacement context/input/player tuples retire old
gesture clocks and establish a neutral baseline while retaining physical holds;
only a later fresh available release in that current source discharges them.
Retired tuples cannot reclaim authority. This permits ordinary-fire recovery
after cancellation/disable without replaying an insertion or borrowing an old
source's release, including when the replacement sequence restarts at one.

The optional active reload target is a value-only receipt emitted by the same
manual gesture update that owns insertion. Its current tracking-space centre,
player/context/weapon/hand, input generation and sample clock bind the guide;
capture identity, native wait/reserve, restored mutations and renderer reload
owner gate delivery. All exact manual profiles, including Schofield, share this
channel. Readiness comes from gesture policy. The existing generic grip centre
is still provisional, not a mechanical loading mouth. The earlier measured
Winchester/Scope and Remington/SawOff locators are withdrawn from production HUD
after physical rejection of guide/insertion agreement. Their bounded geometry
observers and host fixtures remain research; no prior-frame post-overlay sample
authorizes a transfer or replaces the current input-space target.

The exact-game adapter also predicts those measured mouths and the textured
cartridge nose from current input before transfer. It brackets native reads
with the same weapon object and waiting phase, borrows resolved render readers
and keeps all sampled frames local. The diagnostic records held and released
poses, including misses, for correlation with the independent rendered sample.
The generic input policy uses the grip receipt. The exact Sawed-Off uses the
same-frame predicted breech position to place its guide and qualify release.

`-WinchesterReceiver` opts the exact ordinary and scoped Winchester into a
receiver proximity candidate. A read-only native preview supplies the lip
and the tracked cartridge tip. After a valid hip
pickup and carry, a fresh release can use the existing native unit transaction
when the tip is within 7 cm of the finite projected lip on either side. Signed
distance to its plane and cartridge angle remain diagnostic. Missing geometry
withholds receiver insertion. Square closes early during the waiting phase.
After a confirmed transfer, the support hand can claim the next round during
the native body21 replay. Readiness and release still require native waiting.
Full or reserve-exhausted insertion follows native completion.

The duel coach is read-only presentation from the existing native input capture:
phase, observed hand occupancy, physical pitch and successful axis delivery.
It neither invokes native input again nor changes native duel timing. Fresh
pose/native-clock/owner fences and native HUD priority gate optional EN/ES text.
An independent presentation epoch and 500 ms presenter-clock deadline retire
retained coaching on owner/phase/instruction replacement, guide disablement or
expiry, including repeated frames. No reload token is borrowed.
The original paused EN tutorial has its own pinned-resource presentation seam;
unknown resources and localizations keep original text and release conditions.

The public launcher enables manual reload on fresh installs and preserves the
installed choice on updates; Advanced > Manual reload changes it through
Install/update while the game is closed. The legacy numbered launcher retains
its equivalent choice. Developer candidates explicitly select `-ManualReload`.
The runtime checks the staged executable identity and the declared derivative
archive hash against the installed files. It also resolves all four manual JNI
endpoints on the actual retained player's immutable Java class. The capability
cache belongs to that VM, player and generation and retires with the player.
The persisted preference can disable that route without changing the archive.
Disablement cancels manual ownership and fences Square and both physical fire
channels until native retirement and a fresh release for each channel. A void
cancel return alone cannot retire ownership. The disable path keeps retrying
until repeated same-player reads show a cleared probe, absent probe weapon and
machine, and native reload inactive. A request that never entered the native
probe can retire from status zero only with the explicit pending-request token
and the same repeated empty/inactive proof. An admitted wait cannot use that
exception. The native menu edits this stored choice through the same revision,
save-retry and owner protocol as the other preferences. Live menu disablement
and the expanded layout remain pending physical checks.
Current source includes sixteen exact manual firearm profiles; archived
prealpha.5 retains its earlier admission. Winchester and scoped Winchester restart the authored body21 cycle
after one verified native unit; Volcanic uses the same policy with pistol reserve.
The pinned constructor-only `WeaponHenry1863` alias shares Winchester's 12-round,
rifle-reserve, right-owned body21 transaction. Archive identity, exact class,
capacity and ammunition type remain mandatory; this admits no alias geometry.
The pending/consumed ticket, veto owner, watchdog, retained callback references,
fault quarantine and native20/21/22 closing remain shared. A replay withdraws
insertion readiness until native body completion reaches waiting again.
Remington/SawOff and Derringer retain two one-round indices, while Lemant retains
one rifle round and eight pistol rounds. The lowest eligible index is proposed
at pickup and frozen across carry/release; becoming full/reserve-empty withdraws
the carry instead of redirecting it. The guarded indexed composite calls original
count/reserve setters for that one index, verifies both loaded counts and all
distinct reserve pools, and publishes one event. It is explicitly separate from
the original ascending native reload loop. After a verified selected unit, the
indexed route replays its guarded native body21 when another unit remains and
withdraws readiness until a new native completion reaches waiting. The original
Started callback keeps its zero-unit per-index skin/audio calls; all count/pool/
counter identities and maxima remain checked around it. Only the retained
same-hand/machine/body self-Clear is suppressed. Typed feedback accepts the
resulting Status1 only with matching exact-profile cycle flags and one verified
selected unit; no extra carry or native transfer is queued. A same-ID replacement
body rejects replay/close authority; a separate exact-body completion lease fences
late ammunition transfer on the retained hand/machine until natural retirement.
Indexed empty-trigger preparation is
disabled until native firing-index ownership is proven; Square prepares normally.
The verified reserve family selects the ammunition shown at the existing
finger-pad anchor. Rifle rounds use an elongated textured mesh and shotgun
rounds use a red hull with a brass base. The held index fixes the choice on
LeMat. The measured-mouth observers use the nose offset of the rendered mesh.
After a confirmed native insertion, rifle and shell profiles use distinct
pulses on the loading hand through the existing event and ownership guards.
Schofield base/A/B use one original whole-clip authority call with exact
`min(6-loaded,pistol reserve)` readback and immediate retained native close. A
bundle depicts that many rounds using repeated copies of the imported textured
cartridge. Capture retains one mesh and at most six head-space instance offsets;
the renderer globally orders their faces and uploads bounded chunks without
exceeding its original constant-buffer limit. The bundle is a provisional count
presentation, not an exact-calibre speedloader. Single-cartridge proximity
diagnostics do not qualify bundle contact and are withheld for bundle samples.
The optional development Schofield motion candidate scopes a direct native
opening request to the exact base, A and B classes and a fresh manual ticket.
The pinned A and B constructors inherit the same logic, ammunition and visual
parameters. Both hands
must pass the single-hand idle check. After the request the armed desired state
21 must carry the original two-handed animation flag, with the actual weapon
and empty support hand still verified. The
retained wait accepts a back tilt to unload. From a neutral baseline, two
fresh samples above the rearward tilt threshold request one transfer.
Returning from the tilt requires a brief neutral hold before closure can
classify. Small motion around the neutral hold anchor may preserve that dwell;
its start and completion still require a settled sample. A wrist flick down
and forward closes at any load count.
Classification uses the tracked aim elevation and the hand's horizontal reach
relative to the player. A substantial reversal or broken stroke across a pose
gap requires a fresh neutral hold. If the first sample in native wait or the
first sample after a gap is already above the neutral tilt threshold, the
classifier also requires a neutral hold before interpreting another motion.
A partial drum can accept a bundle sized to the missing rounds and available
reserve. With the verified cylinder open, the armed grip can also enter a
head-relative chest zone from outside after a continuous tracked approach.
That entry calls the same native bundle transaction once. Opening inside the
zone, passive head motion, tracking jumps, held triggers and a carried bundle
do not grant another insertion. The native transfer and matching reserve debit
qualify haptics on the armed controller. With two exact modern Schofields,
Square selects the revolver closest to the chest, including a full cylinder.
The paired ticket
retains both objects and hand machines. Only the selected weapon's 20/21/22
states override native two-hand arbitration. Chest entry transfers the selected
bundle once, with readback of its reserve debit and the companion's unchanged
rounds. The tilt can unload the selected cylinder through the same retained
ticket, with companion readback. Square requests closure. Manual mode consumes
verified empty-hand fire through physical release and plays one dry click per
fresh press. Exact modern Schofields withhold native action 31 while Manual
Reload is On, including alternate-fire idle. Manual opening uses normal-fire
idle. With the preference Off, the original input path owns reload.
The pinned player shot debit records transient spent cases on the exact weapon.
The ordinary ammo setter retires them on a non-shot count change. Native bundle
insertion requires the cases to be ejected first. A tilt clears cases without
changing reserve. The unload helper checks the original pistol counter's
capacity inside the retained wait before calling native `AddAmmo` for live
rounds. If reserve is full, the cases fall and the live rounds stay in the
drum. Verified ejections cue the armed hand and queue a short 3D fall from the
sampled rear drum face. A refusal offers a short notice even with Weapon
Guides Off. An
uncertain native result retires the session. Square keeps the normal close
route. Optional reload telemetry samples the classifier only during this
session, with phase changes and classified requests recorded immediately.
The offline analyzer checks the reported synchronous unload counts and
same-wait owner, preserving classification samples and player feedback as
separate observations.
The native watchdog and ownership retirement still
control the animation lifecycle. Rear-view markers use the six measured
positions on the positive-Z drum face for either selected hand. They depict
aggregate live and spent counts as brass and dark brass heads. With Weapon
Guides On, free chambers have outlines that highlight while carrying a bundle
that can be inserted. The visual markers carry no contact or ammunition
authority.
Shared transaction guards prevent cross-family callback reentry.
All new paths remain source/host candidates with generic grip-zone interaction;
per-model ports, shell/calibre fidelity, native mechanical playback and physical acceptance
remain separate gates. Exact profile admission belongs to the
[reload profiles](../research/COJ_RELOAD_PROFILES.md#exact-revolver-profiles), not a
model-name prefix or inherited pistol class. Scoped accepted Peacemaker flow and
port visibility do not qualify new profiles, cartridge contact, precise loading
mouths, mechanical writers, ejection or broad interruption recovery.

Two-hand support connects `runtime/two_hand_grip` to exact right-owned Winchester,
Remington and SawOff transactions with an empty left native slot. Fresh nearby L1
acquires a measured wooden fore-end point on the retained live weapon element;
the player's detached left_hand socket supplies anatomy/orientation only. One
rigid map preserves weapon scale and authored roll across both hands, muzzle and
ray. Acquired weapon-local contact persists through admitted native fire/cycle;
reload/equip, invalid tracking, excessive separation or changed ownership cancels.
Both parent hands commit before the child weapon and every eye verifies the
retained object/epoch. L1/L2 claims precede Action, holsters and ordinary fire and
remain consumed through physical release. Numeric IDs cannot retain support.
The [measured-contact owner](../research/COJ_EQUIPMENT_AIM_AND_CONTACT.md#measured-long-gun-contact)
retains original mesh coordinates/hashes and exact-class constraints. Corrected
Remington grasp has scoped acceptance; other fit and unreported sustained-cycle/
recovery remain open. No manual rifle admission follows from support acceptance.

Optional finger curls preserve authored translations, lengths and Hand/socket
frames in the same transaction. Ordinary empty-hand eligibility, the verified
idle-rifle support exception and manual support-hand recovery remain game-owned.
A physically held cartridge claims pinch; an available continuation token does
not. Native-confirmed unit loading alone starts the short support-thumb feedback;
closing and ownership/tracking loss suppress it. Exact poses, timing, sampled
skin measurements and limitations belong to
[reload contact research](../research/COJ_RELOAD_PERSISTENT.md#finger-contact-boundary--visibility-accepted-grip-unresolved).

The loose CC0 cartridge is renderer-owned geometry/material captured with each
eye pair, with no runtime asset parser or native environmental-light sampling.
Its midpoint and tangent derive from verified displayed distal finger frames;
invalid frames or failed hand/weapon restoration hide it. Visibility acceptance
does not establish convincing contact, revised-axis acceptance or scene occlusion.
The [asset and contact owner](../research/COJ_RELOAD_PERSISTENT.md#installed-ammunition-resources--pickup-meshes-not-loose-cartridges)
retains provenance, rejected visuals and measured skin/mesh findings. Sparse
contact/depth diagnostics are read-only; matching depth dimensions or offline
overlap cannot qualify eye/hand contents, penetration or occlusion.

Read-only Winchester and indexed reload observers copy native states, clocks,
loaded indices and typed reserves under exact-class/same-object proofs. Their
offline analyzers reject incomplete intervals and invalid identity/count/clock
claims; sparse samples or numeric IDs never prove a transfer or cross-poll object
identity. The synchronous vector classifier requires a caller-held identity
lease. These implemented/host-tested tools add no manual weapon or mechanical
writer. [Reload ownership](../research/COJ_RELOAD_PROFILES.md#additional-families-original-archive-reload-contracts)
owns storage/pool mappings and remaining native correlation prerequisites.

The bounded Winchester loading-geometry observer separately copies exact
ordinary/scoped natural and displayed GunBody/GunLoader/Holder/barrel frames
under retained JNI ownership. It transforms the measured receiver polygon and,
only with a current held pinch, the actual textured cartridge nose/axis. Native
phase observations must agree around each read. Same-frame/context/generation,
stereo capture and successful restoration gate publication. Its projected
edge/plane measurements do not authorize insertion, clearance or a mechanical
writer; the existing grip-zone policy remains unchanged. Host verification and
remaining live/physical prerequisites belong to the
[measured-mouth contract](../research/COJ_RELOAD_GEOMETRY.md#measured-winchester-receiver-lip--observation-only).

## Physical hand contact

Physical Hands contact uses game-neutral per-hand input/motion admission with
game-owned collision geometry. The CoJ adapter reconstructs original knuckle
skin witnesses from current displayed bones/weights and supplies independent
current-pose movement segments. A scoped native contact query precedes one
eligible original attack; no completed historical curve or animation deadline
delays collision. Native permissions, cooldown, reactions and damage remain
authoritative. Query endpoints are private copies because the native trace
writes the collision endpoint. A contact latch prevents held/static repetition;
ownership/tracking loss retains available-release barriers.

## Weapon ownership

Tracked grip anchors the authored holding socket; tip -Z supplies direction.
`runtime/two_hand_grip` supplies a host-tested rigid support-span/roll solver and
fresh-grip acquisition/cancellation policy. It takes measured metre-space frames
and returns one rigid map with explicit support-spacing error; it never stretches
the weapon or substitutes the hand-to-hand vector for the barrel axis. One policy
instance owns the same physical support channels through interruption and release.
The exact Winchester, Remington and SawOff adapter now connects the solver to
scoped native rifle transactions, with host-tested ownership and restoration.
Named `Holder` may resolve to element zero (observed on native Remington); zero
is a valid root socket, while a negative result rejects. Keep exact-class,
retained object, natural frame and hand-state checks even for a root holder.
The adapter also rejects a support controller crossing the perpendicular plane
through the dominant grip relative to the ordinary right-hand mapped mesh
contact. Equal hand spacing alone could otherwise admit a reversed rifle;
the same hemisphere gate applies at acquisition, retention and render refresh,
with physical L1 release required before reacquisition.
The corrected Remington grasp has scoped operator acceptance. Other model fit,
complete fire/cycle lifetime and broader recovery remain open headset gates.
Existing idle-finger eligibility alone does not qualify contact.
The bridge retains a Java object reference and opaque epoch independently of
each restored hand/weapon transaction. A same-ID replacement between frames
changes that epoch and cancels the physical claim until release/regrip. Missing
JNI cleanup revokes authority but keeps the reference for a later cleanup retry;
player clear/reset also retire it. Numeric IDs alone cannot retain support.
An expected support transaction requires both hands and the right weapon at
every eye and final verification. Failed or unexpectedly inactive maps veto
later eye work, mirroring and publication of the entire pair, while restoration
still completes. Successful rollback cannot qualify images already invalidated.
An opt-in read-only observer admits the exact ordinary Winchester, Remington
and sawed-off Remington classes with coherent right active/actual/desired
ownership, empty left equipment, ordinary idle/fire states and native two-hand
flags. It brackets naturally animated root/Holder/left_hand and named mesh-anchor
reads with repeated
owner/state/identity checks, before scoped body/hand/weapon writes. Retained or
faulted overlays reject observation. Sparse periodic references and bounded
trigger-intent bursts record native centimetres, local support frames and actual
sample gaps; neither trigger intent nor an idle return qualifies a complete
native cycle, contact or attachment. The offline evidence analyzer preserves
those limits and compares only coherent same-owner sample histories.
The adapter rigidly maps all measured weapon elements through
`FromUpForwardPosElementWorld`, preserving internal animation/socket-to-muzzle
geometry. The general object setter is unsafe because it reaches recursive
`+0x82F00` notification. Readback verifies the complete muzzle basis through both
eyes before ray publication. Shared two-hand weapons have one visual owner.
Exact `WeaponBow` has no Barrel; its authored grip is DBowHolder and its native
fallback ray is root position/+Z. Only a stable actual/desired native hand owner
with that exact class/holder gains this exception. An ActiveWeapon alias in the
other slot gains no second map or ray. Bow pose, native per-hand shot cache and
existing verified reticle use the same scoped map; pitch is not flattened.
Other missing barrels fail closed.
The bow owner proof is bound to the transaction's retained Java object and holder
before its first commit write and during ray/eye verification. A different bow
at the same pose cannot inherit that transaction; its retained preimage remains
owned for restoration after rejection.

Physical bow drawing qualifies only the native left-held exact bow. An available
fresh right trigger near its authored DArrow point captures the string; current
right-hand retraction admits release. DArrow's rest point is retained in bow-local
space during the grab so authored animation cannot manufacture physical tension.
Continuous slack/off-axis movement relaxes current shot tension without dropping
the captured R2 hold. Invalid alignment cannot fire; hard owner/tracking/time or
reach faults still cancel and retain release barriers.
Game-neutral metre-space gesture policy owns continuity/release barriers; the
CoJ adapter owns mapped geometry and native ALT_MOVE/CanAttack/GetAttackState
admission. R2 release internally requests one original attack channel while
preserving its native alternate prerequisite until the observed attack entry or
a bounded abort. No physical L2 requirement, direct projectile creation, native
ammunition/power writer or animation-time writer is introduced. Original authored
tension animation and trajectory remain native. Admission additionally publishes
a transient exact bow reference while drawing or awaiting the one scheduled
native attack. Only that same current actual/desired left bow and native held
right, outside network play, guard the original concentration-expiry call to
turn off alternate fire. Original right-release cancellation and concentration
duration/zoom/slomo remain native. Failed publication or cleanup invalidates the
gesture; actor replacement retains the old owner until cleanup succeeds. Every
external reset records its cause. Controller grab/tension/release
feedback has its own owner epoch and captured-frame freshness gate, separate
from manual reload and the deferred optional vest track. Host verification does
not establish an arrow spawn, string/arrow alignment or physical usability.
GPU capture readiness does not own the captured gesture. Ring backpressure can
drop the left capture and skip the right eye while current input, tracking,
weapon ownership and attempted native/resource restoration remain valid. That
frame supplies no new captured feedback, but it does not release the string.
Only attempted eyes participate in restoration checks; an unattempted right
eye's false status is not a failed rollback. Pending resource quarantine and
failed native/weapon verification still cancel, as do gameplay/tracking loss.
The consumed physical R2 hold survives cancellation and ambiguous bow-owner
observations. Only a fresh available release from the current input source
discharges it, and that release sample remains consumed. A replacement source
establishes its own baseline; repeated or retired observations cannot resume
ordinary native fire or release the old claim.

Ray's held Bible maps its exact authored hand mount and the owning hand
through the same reversible tracked pose transaction. The exact attached book
and mount are verified again before commit and after the write. Native Bible
actions keep their original dispatch and the visual map carries no shot ray.

The optional dynamite motion candidate retains the exact right-hand
`WeaponDynamiteStick` identity while the actual, active and desired slots agree
and the opposite slots are empty. A fresh preparation behind the torso and
forward swing request one pulse on the original action 10. The adapter checks
native controller ownership and current inventory again at dispatch. The game
owns fuse ignition, inventory removal and trajectory. Physical triggers take
priority. The exact archive observers retain the weapon ID at attack-begin
and after the native world velocity call so a future visor run can correlate
both receipts for one stick.

Stationary Cannon ownership is independent of retained hand inventory. The
adapter brackets the current player's native IsUsingCannon/GetCannon and the
Cannon/controller identities, then routes physical R2 to action9/Attack(1) through
the normal native dispatcher. It does not call StartFire directly. Inventory
rifle/punch/bow filters cannot own that contextual shot; explicit loading,
recenter and restoration safety still override it. Cancellation invalidates
arming without releasing consumed holds; unknown-owner reads consume held
channels until fresh available physical releases. Native exit owns Cannon stop.
Grab/fire now have scoped operator acceptance; broader recovery remains open.
Stationary aim owns both right-stick axes continuously through the existing
SmoothTurnState timing/shaping policy, with a neutral baseline on entry/recovery.
The game adapter dispatches the resulting angles through native OnInputMouseAxis,
normalizing the common mouse sensitivity once. Native target eligibility,
Controller state, inversion and angular constraints remain authoritative; no
Cannon-angle fields are overwritten. Ordinary yaw and HMD body-follow commits
yield to Cannon ownership. Skipped render/input frames invalidate aim policy.
The reticle observes the current controller's mesh/barrel element with retained
local references and the existing rigid +X/up frame reader, brackets ownership,
and projects its world ray through both applied eye frusta after restoration.
It does not call the randomized GetFireDir or reuse a hand-inventory reticle.
This is a directional reference; actual alignment/precision and impact prediction
are separate, and the new X/Y/reticle route is host-tested only.
The read-only evidence analyzer preserves bow requests, valid counter maxima and
separate gesture/dispatch/reset reasons within the inventoried run interval.
Neither a request nor native attack entry proves an arrow spawn; absent events
remain unobserved and the analyzer cannot grant headset acceptance.

Exact-class nullable per-instance vectors feed native ballistic/visual origin
and direction consumers after current muzzle publication. Null caches, unknown
hands and network-forced attacks retain original methods; native spread remains
downstream. Invalid/menu/generation boundaries clear ownership. Persistent FX
use detached configured emitters, full native barrel frames and FXDetach commit;
a starting transform alone is insufficient. Native counters demonstrate consumption,
not visible hits/effects. [Weapon research](../research/COJ_EQUIPMENT_AIM_AND_CONTACT.md)
retains exact consumers, emitter layout and authored rearward-trail interpretation.

Contextual F now uses the left Sense aim ray through exact local-player
CheckTriggers, retaining native range, collision-element and permission decisions.
Missing publication suppresses Action until an available release; there is no HMD
fallback. The small cyan reference follows that ray only while L1 is held in eligible
gameplay, outside the wheel. Its nominal 1.5 m depth is presentation geometry,
not a collision hit or native range. Cached active/executing trigger diagnostics
are passive, bounded and sampled before/after fresh F edges; they never trace or
select. This replacement's physical gate is separate from the accepted older
HMD-based drawer interaction.

The legacy motion-reload route is a hybrid request into native action 31,
retaining conventional Square and native ammo/reserve/state/animation authority.
The default public persistent route uses Square preparation and native unit insertion
as described above; the following paced/probe contracts are legacy alternatives.
Exact passive admission supports eight concrete single-pistol/empty-support
classes; the paced single-round extension uses the five qualified profiles in
[reload ownership](../research/COJ_RELOAD_PROFILES.md#exact-revolver-profiles).
A waist pickup, held journey and release near
the grip requests one native round. Following an observed reload interval, ordinary
eligible ownership must recover before the presentation-only solid token replenishes.
Fresh trigger press/release can then request another round without returning to waist.
Both initial and continuing grip carries reject discontinuous translations of
either hand on fresh held or release samples. The current gesture UX bounds are
12 cm per sample and 3 m/s, shared with explicit insertion's translation check;
grip-only carries do not inherit socket-axis constraints. A rejected press hides
its token and cannot insert or emit entry feedback, while its original physical
claim remains consumed through an available release. Duplicate observations do
not advance motion baselines. This policy is host-tested, not physically accepted.

An explicitly selected archive probe can veto the owned native body-state exit
before `Clear`, wait for a bounded native-clock deadline and close through native
callbacks while skipping the ammunition transfer. This logical boundary has
bounded Peacemaker runtime evidence. It retains native reload presentation;
held logical state does not establish a fixed mechanical pose or tracked hands.
The legacy paced path continues to transfer one native round per admitted gesture.

A separate passive recovery reader preserves an accepted continuation through
verified native reload/two-hand animation. It proves no carried object via
IsCarrying, rather than mistaking HasSomethingInHand's animation fallback for a
world object. Held support trigger is consumed through verified reload until an
available release, preventing cross-hand attack. No VR ammo counter or retry queue
exists. Generic cartridge-tip/socket policy is implemented and synthetic-tested,
but CoJ supplies no qualified socket or cartridge-tip input to enable it.
Displayed drum/gate observation is a separate read-only game diagnostic. Precise
chamber/ejection, independently controlled mechanical pose and
manual-session engine save/load recovery remain unresolved.
The manual policy uses `READY -> OPENING -> MANUAL_LOAD -> CLOSING -> READY`.
It consumes rejected Square admission until release. In eligible native-only
contexts, the exact firearm fallback verifies the current weapon, player,
hand slots and native state before passing Square to normal action 31. It
includes the sixteen manual profiles and six pinned legacy classes. The three
exact Schofield classes, five single-round revolvers and both exact right-owned
Winchester models can hold one Square press for up to 450 ms in the coherent
shot tail. The same owner must pass ordinary idle admission before the manual
request is dispatched. Invalid owner/context/poses/input availability,
recenter, stale samples, incompatible actions or presentation failure close the
session. Native-clock watchdog expiry is a recovery fallback, not a fixed mesh
frame. JNI cleanup retains the player on failed cancellation for retry. See
[reload ownership](../research/COJ_RELOAD_OWNERSHIP.md).

Optional insertion feedback is qualified on the game thread by a completed,
accepted native call and coherent same-weapon/hand readbacks of loaded +1 and
reserve -1. The adapter copies one value-only event into that capture's HUD
snapshot; native references and ammunition state remain game-owned. The OpenVR
presenter can pulse the free hand once (18 ms, amplitude 0.25, 120 Hz) only on a
fresh accepted stereo upload with matching capture/input/native context epochs,
valid tracking and current gameplay focus. Maximum capture age is 100 ms and
minimum pulse cadence is 80 ms.
An opaque game-owned epoch also binds the latest observed player/weapon/armed
hand identity; replacement, cancellation or missing observation invalidates
queued events even if gameplay availability remains unchanged. The presenter
rechecks this atomic epoch immediately before optional output. No native
reference or game layout crosses that boundary.
Loss/reacquisition and resource replacement
establish silent baselines. Dropped captures, rejected insertions and output
faults never queue or retry feedback and cannot affect native loading. This
policy is host-tested, with live submission records and operator acceptance of
insertion-only delivery in the exercised manual context. Broader recovery and
prolonged comfort remain pending; Validation owns those acceptance limits.

The host-tested manual candidate additionally emits a distinct qualified
zone-entry cue (9 ms, amplitude 0.10, 90 Hz), without a native transfer. First
pickup requires the same completed journey/time as insertion; replenished rounds
require a fresh held trigger claim. Entry and release share the active target.
The generic grip policy uses an 18 cm zone and withdrawal beyond 22 cm to rearm
the cue. The output cadence is bounded at 180 ms.
The dormant explicit-socket policy also requires its qualified trajectory.
Entry and acceptance use independent cadences so entry cannot suppress immediate
acceptance. Both use the same freshness/ownership fences; neither event queues.
This extension has no live or headset acceptance yet.

Protected-target feedback can color the per-eye aiming cross red only from coherent
native warning/trace-owner/ray observations. Invalid observations clear it. Source
implementation and host checks do not establish visor visibility. Billy's whip
uses its authored holding-socket cache and naturally scheduled AdditionalSynchro;
no rigid whole-rope transform or forced simulation is introduced.

## Physical boxing

The shared `MotionPunchContact` policy admits current closed-fist poses per hand
in tracking and head-relative spaces. A fresh moving pose queries measured skin
contact immediately; no completed historical curve, minimum travel, timed guard
or long-stroke rearm delays the attack. Real grip and head-relative translation
must meet the existing motion threshold, so a stationary or rotation-only fist
cannot attack. Contact latches until a later clear query, preventing repeated
attempts against the same surface. Owner, player/input/context generation,
tracking, time and recenter changes cancel pending contact and retain available
release barriers. Duplicate delivery does not advance the geometric baseline.

The CoJ adapter admits only the exact `WeaponHands` with stable native ownership
and hand states. It maps every point through the same current camera/body
frame in centimetres, after verifying the scoped tracked-hand transaction.
`cojvrPhysicalPunch` rechecks the native owner, campaign/presentation/carry/death
and attack permissions, then calls native `Weapon.Attack` synchronously. Native
logic selects the physical hand's attack mode and retains cooldown, collision,
damage and effects. Temporarily owned world segments replace the exact melee
loop's trace count and bypass its authored local-coordinate transformation.
The original collision/hit loop consumes the current independent segment bundle,
with one native attack and native hit de-duplication across those rows. The first
tangent supplies only the auxiliary origin/basis. JNI derives the row type from an actual array of the
admitted Vector class, without a separate class-loader lookup, and releases all
payload references after the attempt. No shared attack parameters or health are
written. Scope cleanup also rethrows Java failures unchanged. Synchronous boxing
reaction reads the native attack's damage type through the same transient scope.
Tracked fist rendering uses the authored hand socket, without a firearm barrel.
Attempt telemetry is not hit confirmation. Four sampled skin witnesses do not
qualify complete fist volume, guard/blocking or native AI anticipation of a
controller wind-up. Firearm input and dual reload retain their existing routes;
the exercised melee acceptance belongs to [Validation](../VALIDATION.md).
