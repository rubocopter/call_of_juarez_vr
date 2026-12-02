# Persistent manual loading and feedback

[Research overview](COJ_RELOAD_OWNERSHIP.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. The [reference archive and scope](COJ_RELOAD_OWNERSHIP.md#current-regression-boundary) apply to these findings. Earlier candidate observations retain their recorded scope.

## Persistent manual candidate — scoped headset acceptance

`tools/coj_manual_reload.py` extends the exact zero-transfer derivative only when
selected with `--manual-reload` / canonical `-ManualReload`. It cannot combine
with `-ReloadWaitProbe`. Default and probe payloads retain their previous routes;
unrelated archive entries remain identical. Installation markers in control/run
manifests identify the derivative; toggles preserve that identity.

Fresh **left Sense Square** (`/user/hand/left/input/square`) is mapped to logical
reload. In the admitted single Peacemaker/Frontier context it arms the existing
immediate ticket before action 31, retaining the original controller/public reload
checks and native begin 20. The scoped native body 21 veto opens `MANUAL_LOAD`
when status 2 is observed. There is no whole-animation pause or guessed frame.
The original animation still drives internal mechanical frames; the existing
restorable rigid map then places the weapon and independent hands at tracked
controllers. Closing status 3/end 22 retains this presentation only while the
same recovery owner remains positively coherent. Mapping failure cancels and
restores; native animation remains the fallback for unsupported contexts.

`cojvrKeepManualReloadAlive()Z` validates the cached weapon, current hand machine,
its exact veto owner, actual/active/desired identities, empty support, desired 21,
local alive/non-carried/non-network owner and current reload phase. It rejects
non-finite time, rollback and expired waiting deadlines before renewal. Only
coherent waiting extends the demonstrated 1.5-native-clock watchdog. Missing
updates do not create an indefinite hold; paused native time resumes on unpause.

The free-hand **trigger** picks up the existing compositor token at waist. Its
current visual frame follows the verified displayed skin-pad midpoint and distal
finger tangent described below; gesture admission still follows tracked input.
A valid approach uses the current 18 cm grip-distance
zone, and a fresh release inside it produces one immediate insertion intent.
`cojvrInsertManualRound()Z` repeats the native validity checks, requires status 2
and calls the shipped `PawnArmed.WeaponReload(LWeapon;)Z` **exactly once**. The
native method alone resolves inventory/capacity, transfers a unit for the admitted
non-whole-clip/single-ammo weapon and returns acceptance. The original
`_WEAPON_RELOADED` event is issued only on acceptance. No ammunition setter,
replicated inventory, deferred insertion credit or native action 31 is used per
insertion. Full/no reserve invokes zero-transfer native closing; failed invocation
or rejection cancels without retry. The visual token disappears on intent;
acceptance permits a fresh token/trigger release. A missed release transfers
nothing and leaves the token available for a new deliberate attempt.
Continuation is scoped to that manual session: direct native completion to
status 0/4 without an observed closing frame, failed preparation and fresh
preparation clear a pending token. Host regression fixtures demonstrate that
the former direct-completion path could leak a continuation into a later
opening; the corrected later session requires a waist pickup of its own.
This is presentation/admission state, not a native ammunition refund or grant.
Active grip carries also require continuous translation of both hands through
held and release samples: at most 12 cm per fresh sample and 3 m/s. These shared
gesture UX bounds do not establish a loading socket or constrain grip orientation.
A discontinuous press loses presentation and insertion/entry-feedback intent but
retains the original physical trigger claim until an available release. Duplicate
observations do not advance the trajectory baseline. Host tests cover initial and
continuing carries, either hand, release-only relocation and sampled normal paths;
physical speed/comfort and tracking-relocation behavior remain unaccepted.
The synchronous native result now resolves policy/output together before frame
publication. A rejected call reports `native_insertion_rejected`; invocation
failure reports `native_insertion_failed`. Both stop requested VR presentation
and supervision, close without retry and retain only the original intent in
diagnostics. Pending-operation cancellation also preserves its reason after
clearing the flag; recenter, sample gap and regression have distinct reasons.
These corrections have host coverage, with live/physical recovery still pending.

Policy phases are `READY -> OPENING -> MANUAL_LOAD -> CLOSING -> READY`, owned
by the exact adapter. Native states, ammunition and mechanical animation remain
game authority; policy contains only presentation/admission identities and
release barriers. Square again or armed trigger closes; the closing trigger
press cannot shoot. Invalid context/player/weapon/input generation, UI/equipment
or save/load intents, recenter, tracking/input loss, stale samples, disabled
control and failed presentation cancel. Held physical controls remain consumed
until available release. Rejected Square admission cannot fall through to a full
native reload; native fallback requires a positively observed unsupported
context. Native closing restores parent hands and child weapon first; failed
restoration retains captures and invokes no closing callback. Closing policy
never renews the watchdog, including if the native cancellation call fails.
Failed JNI cancellation retains player ownership for a retry; native
watchdog and save/load prefixes supply additional cleanup, not physical proof.

Event diagnostics are disableable and filtered by state/gesture/zone/ammunition
changes rather than continuous clocks. Native insertion records validity and
before/after readbacks, no retry; mapped presentation records weapon and both
hand ownership separately from the existing per-eye draw guards. Geometry
observations include a host-tested optional `pre_native` snapshot of natural
root (element zero), the exact weapon's observed barrel element, and named
gate/drum from the same captured weapon before scoped overlay writes.
`post_overlay` uses JNI readback to check mapped root/barrel and named elements
against the tracked overlay targets. Both sources are observational, require
current weapon identity and rigid frames, and retain their provenance in the
event. An unavailable snapshot cannot establish mechanical motion. Same-frame
native reload status must be correlated before treating a `pre_native` sample
as eligible evidence of native mechanics; `post_overlay` and legacy events do
not qualify as native-motion evidence. No independent gate writer is enabled.

`tools/analyze_coj_manual_reload.py` reads collected evidence after `finish` and
writes a new JSON report outside that directory. Its host-tested correlation
requires valid native traces with the same player/context/weapon/hand before and
after insertion, increasing frame order, matching insertion/readback counts and
a completed native call. The preceding trace must observe manual waiting; the
following trace must still observe the manual wait or closing. Native closing
can follow the last accepted round synchronously. Disabled, unobserved, opening
or cleared follow-up states leave the insertion inconclusive, even with matching
counts and owner. Duplicate insertion frames remain inconclusive. An
uncorrelated accepted event cannot explain a transfer during waiting or closing. Loaded
count +1/reserve -1 is a unit readback observation, not physical acceptance.
Gate/drum distance and relative axis cosines remove global rigid motion from
mechanical comparisons without claiming a fixed open pose or independent writer.
The analyzer verifies inventory, build hash/identity, exact deployment coverage
and runtime marker order; it never writes control files or invokes native code.
Missing samples and incomplete runs retain their limitations.

Host tests execute emitted helpers for watchdog, single/multiple transfers,
full/no reserve, invalid/replaced/carried/dead/network owners, clock/veto faults
and zero-transfer cancellation. They resolve symbols against the installed
hierarchy and retain native save/load prefix order. Independent JNI fixtures
cover missing slots, exceptions, cleanup and cancel-before-player-release.
Pure policy tests cover transitions, gesture drop/retry, cancel/reopen,
unavailable/stale poses/input, held-button barriers and fail-closed Square.
These are stand-ins for native scheduling/ammunition and do not constitute
Chrome JVM, live animation, engine save roundtrip or physical validation.

Complete inventoried right-hand Peacemaker captures establish persistent
waiting beyond the original watchdog interval, correlated native unit transfers,
Square/armed-trigger/full-gun closing and coherent scoped presentation/restoration.
Operator acceptance includes independent hands, successive loading,
insertion-only haptics and exercised weapon/menu recovery. The analyzer accepts
runtime `(x,y,z)` vectors and fixture vectors, rejecting malformed/non-finite
data; reviewed captures have no unexplained transfer. None of this establishes
every interruption, mirrored/Frontier use or prolonged comfort.

Gate-to-drum metrics alone conflate both parts' motion and cannot isolate gate
opening. Source-qualified root/barrel `pre_native` observations are required;
`post_overlay` verifies mapping, not native mechanical advance. Native mechanics
remain the only writer until visible clearance and safe ownership are qualified.

The read-only diagnostic supplies a **bounded natural `READY` reference** before
the scoped weapon/hand overlay, with at most three geometry attempts and one
emitted reference per eligible player-generation/native-context/weapon/hand
identity. It requires manual policy `READY`, native observation and probe validity,
non-reloading native status 0 or 4, a recognized current weapon, matching armed
hand and an allowed gameplay context. A fresh native readback must still match
after the geometry snapshot. The event carries `reference_pose=1`,
`manual_session=0`, `source=pre_native` and native identity/status;
`hand_owner=pre_overlay_unverified` does not assert that the later VR hand write
succeeded. Phase change or disabled diagnostics clears the in-process attempt
cache. This observer performs **no game mutation**.

The offline analyzer accepts only rigid eligible reference geometry, keyed by
player generation, native context, weapon ID, armed hand and weapon model. It
compares that baseline with later same-owner, same-model, coherent same-frame
`pre_native` reload observations; `post_overlay`, a different hand/weapon/model
or uncorrelated traces cannot supply a comparison. Its `*_change_from_ready`
metrics include `gate_root_up_cosine_change_from_ready`; every row retains
`gate_open_confirmed=false`. Analyzer fixtures cover valid/rejected references
and owner mismatches. The observer/consumer are host-tested and have bounded
live same-owner
Peacemaker reference/comparison evidence. Natural `READY` gate-to-root up cosine
is approximately 1.000 versus 0.642788 while waiting, with a relative position
change around (-0.107, -0.145, -0.298) cm. Independent drum motion is observed.
The video does not establish visible port clearance. Keep
`gate_open_confirmed=false` and native mechanical ownership.

The offline consumer now also projects the complete gate/drum up and forward
axes into each weapon-root/barrel reference frame, orthonormalizes the sampled
bases, and reports a 3D rotation angle plus local translation relative to an
eligible same-owner natural `READY` pose. Synthetic host tests distinguish a
global rigid weapon motion from independent component rotations. Derived
same-owner live vectors measure approximately 50 degrees of gate
rotation relative to root/barrel and 0.346–0.356 cm local translation; the drum
rotates roughly 30–150 degrees with under 0.007 cm relative displacement.
These are offline calculations from bounded live telemetry, not proof of a hinge
axis, visible clearance or a safe writer. Per-sample data stays local.

The later operator report accepts the port's visible presentation; it does not
qualify the pivot as a phase-bound socket or change diagnostic admission flags.
The short support-thumb insertion gesture is implemented and host-tested. Only
the existing qualified same-owner native unit transfer starts it: thumb curl
.7 to .75 over 50 ms, followed by return to ordinary fingers by 180 ms. This
moves the measured Ray thumb pad about 1.45 mm left / 2.71 mm right, mostly across
the pad gap rather than along the cartridge tip. It grants no round, changes no
animation clock and preserves scoped restoration and the native support-hand
eligibility gate. Closing status suppresses the gesture. Owner/input/tracking
loss or another pickup cancels it without replay. An unclaimed continuation
token is not physical cartridge occupancy: it neither draws/pinches the round
nor cancels the active thumb gesture. The production adapter's occupancy rule
requires the matching support-hand claim and held trigger. Composed session and
finger-feedback tests cover the 50/180 ms timeline for both hands, closing,
interruption and immediate repickup. Runtime appearance is pending.

Unresolved: measured mouth clearance, convincing cartridge contact/axis/occlusion,
tracking/save/load/death/disable and held-input recovery, mirrored/Frontier use,
prolonged comfort and insertion sound. Mesh elements and offline ANM sampling
are useful observations; no `PauseAnim`/frame setter, new IK, connected-arm
change, physics simulation or proprietary asset is added. Retain the textured
CC0 visual and accepted flow while qualifying these contracts through
[Validation](../VALIDATION.md#persistent-manual-reload-candidate).

### Optional acceptance haptic — host-tested with scoped headset acceptance

The exact-game adapter qualifies feedback only after a completed, accepted
`TryInsertManualRound` call, using synchronous native observations from the same
player: matching nonzero weapon ID and armed hand, valid manual waiting before
the call and waiting/closing afterward, and exactly loaded +1/reserve -1. This
observation does not authorize a transfer, retain ammunition or retry the call.
Inconclusive readbacks produce no acceptance feedback. A failed scoped weapon/
hand restoration or lost presentation suppresses the captured event.

Only bounded event/hand/capture/input-epoch values cross to the presenter. The
existing OpenVR output can emit an 18 ms, amplitude 0.25, 120 Hz pulse in the free
hand after accepting the corresponding fresh stereo upload. Current focus,
tracking and native/input/resource epochs gate delivery; silent baselines,
100 ms maximum age and 80 ms cadence prevent old or duplicate pulses. Output
failure stays optional and cannot change native loading. Event diagnostics are
controlled by `reloadTraceEnabled`. Pure host tests cover unit readback rejection,
hand mapping, duplicate/stale captures, context/resource recovery and output
failure. A later correlated capture records successful free-hand output submissions,
and the operator confirms insertion-only haptics in the exercised manual context.
This establishes scoped delivery acceptance; broader recovery and prolonged comfort
remain pending. [Validation](../VALIDATION.md#persistent-manual-reload-candidate)
owns the current acceptance state, including weapon/menu recovery.
An independent opaque ownership epoch is authored in the game adapter from
latest valid player generation, native context, weapon ID and armed hand.
Replacement, missing observation, cancellation and failed presentation invalidate
queued events even when gameplay availability stays unchanged; the presenter
rechecks the published atomic epoch before output. Tests cover native replacement
without a controller intent and same-owner reacquisition without epoch reuse.
This guard follows sampled ownership; it cannot detect an unsampled native change.
The later host-tested zone cue is described below. No insertion-specific sound
call or independent mechanical writer is admitted.

### Installed ammunition resources — pickup meshes, not loose cartridges

Read-only inspection of the installed `Data0.pak` identifies
`Data/Objects/ammoshort.msh`, `ammolong.msh` and `ammogauge.msh` as ammunition
**pickup objects**: their respective `.def` files declare `JavaClass("AmmoPistol")`,
`JavaClass("AmmoRifle")` and `JavaClass("AmmoShotgun")`. Each mesh is 2,160 bytes,
has one named AmmoShort/AmmoLong/AmmoGauge geometry node with 24 vertices and 36
indices (12 triangles), and references a corresponding material; the pistol pickup
material declares `SRF_WOOD`. These are not evidence of an individual round of
revolver ammunition suitable for a free-hand VR cartridge. The installation also
contains `Data/Player/Equipment/Ammo/ShortAmmo.dds` and other ammunition textures,
but a texture alone is neither a standalone mesh nor a proven runtime attachment.

The revolver meshes expose the mechanical elements above, with no demonstrated
individual cartridge node. The first CC0 derivative was a **16-surface visual
proxy**, not an imported mesh. Its physical presentation was rejected: the operator
observed no convincing asset change/contact and a loading pinch on opening.
Correlated runtime events report the requested estimated overlay as unavailable.
The ordinary empty-hand gate rejects the reload's temporary two-hand animation
occupancy, even though the existing reload-recovery reader already distinguishes
it from an actual carried object.

The ownership correction has **host tests and bounded live delivery evidence**:
subsequent capture events report the estimated pinch applied and the full .44
geometry captured, while the operator still rejects the cartridge's appearance.
These events establish neither pixel quality nor finger-pad contact. A
bridge-owned manual opening/wait admits support fingers only after
matching native recovery and probe observations for the same weapon/armed hand.
Failed observation, foreign equipment, carrying, death and armed-hand requests
remain rejected. The pinch requires a held physical trigger claim; waiting with
no claimed round uses live curls or estimated authored rest. A replenished-ready
token alone does not request the pinch or a visible manual cartridge.

The manual visual centre now follows the midpoint of two **skin-derived offsets
on the verified displayed distal thumb/index bones** after the scoped finger write.
The offsets were estimated offline from the exact-game Ray skin at authored
thumb/index curl .7/.7 (roughly 1.1 cm between estimated pads for a 1.2 cm case).
Native cm are projected through the current camera basis into XR metres.
Invalid owner/bone frames, a pad gap outside 0.6–1.8 cm and failed restoration
hide the round. This is a **host-tested** contact estimate with **bounded live
delivery evidence**. The accompanying close-up does not establish convincing
finger contact. The accepted free-hand trigger pickup/release insertion gesture and
native ammo are unchanged.

The source reference is Pichuliru's [CC0 Flat Ammunition](https://opengameart.org/content/cc0-flat-ammunition)
(2022), `OBJ/Loose Ammo/44 Magnum.obj`: the inspected 122 vertices / 224
triangles have bounds X,Z +/-0.00653 m and Y -0.010396 to +0.030494 m.
The prior manual visual retained all **122 source positions / 224 triangles**,
with a right-handed OBJ-axis conversion and the same brass/copper/primer swatches
as the proxy. The source changed, but the material presentation remained flat;
the full-mesh candidate was also physically rejected for appearance.
The checked-in CC0 OBJ and generated runtime arrays are bound by source SHA-256
and a deterministic bake check. Attribution/license and regeneration instructions
are in [assets/models](../../assets/models/README.md). The old six-sided proxy
remains available for the separate legacy route and its regression fixtures.
The compositor batches bounded geometry into one upload/draw per eye, with
back-face rejection and far-to-near face ordering. Host WARP checks produce
binocular front/side/rear pixels and suppress malformed optional geometry without
losing the rest of the HUD. It does not read game scene depth, create an engine
ammunition object or establish visually correct contact. The source nose centre
retains the exported local Z -0.0475 m offset; the manual attachment translates
the complete visual around the displayed skin-derived midpoint. No proprietary game
asset is embedded.

The current correction uses [Revolver Game Asset](https://opengameart.org/content/revolver-game-asset)
by loafbrr_1 (CC0, 2021): only the loose `357Bullet` node from
`RevolverAmmo.gltf`, 83 positions / 92 triangles. A SHA-256-pinned offline bake
retains source normals and UVs with a cropped 128x160 albedo. Other scene nodes,
rigs and original placements do not enter the runtime. The renderer adapts the
orange case palette to brass and adds authored head-space preview light/reflection;
these are not native environment light or complete PBR. Source normal/roughness
maps are not used. There is no runtime glTF parsing or asset-file dependency.

This material correction has **scoped operator acceptance for visibility**;
the operator explicitly reports that the round still does not look held between
the fingers. Correlated live events identify the textured mesh and native unit
readbacks. WARP front/side/rear draws produce binocular pixels, distinguish
lead/brass colors and reject corrupted optional UVs/normals in both eyes. Optional
reference-image output uses the actual compositor; it is not a headset capture.
The old proxy retains its separate raster/cache; the accepted trigger/release
insertion and native ammunition are unchanged. The skin-derived anchor has host tests and bounded live delivery evidence;
visual grip remains unaccepted.
Neither imported model
is a demonstrated historical/calibre match. Scene-depth occlusion, native lighting,
visual finger fit, orientation/scale, appearance quality and comfort remain open.

### Finger-contact boundary — visibility accepted, grip unresolved

The current estimated pinch interpolates the shared authored rest/fist endpoints
at thumb/index .7/.7; it is not the original loading finger pose. The last
live-observed attachment used bone-local skin-derived reference points and
retained controller grip orientation. The current host-tested candidate replaces
that orientation with the displayed contact tangent in the next section; its
visual fit has no fresh live evidence. Offline vertex measurements are not
runtime proof of skin contact. The compositor draws the cartridge after the
captured scene without scene depth: native fingers cannot correctly occlude it, even with a better
geometric attachment. A complete grip correction therefore needs qualified finger
pose/contact/axis and a demonstrated hand-occlusion or scene-depth boundary.
The operator's visibility acceptance does not accept this grip.

A read-only offline replay using the recognized Ray mesh, existing skin weights,
authored rest/fist endpoints and the audited native ANM sampler shows that the
native Peacemaker loading finger pose differs from this estimate. This is a
candidate source of finger motion, not proof of a stable runtime loading pose or
successful cartridge contact. Temporary meshes, sampled poses and replay images
stay local under ignored `work/`; no proprietary asset is distributed.

The default-off `manual_reload_finger_reference` event is **host-tested and
bounded live-tested**. Reviewed native/displayed snapshots accompany
applied/visible and idle/hidden transitions and coherent native unit insertions.
The supplied close-up still appears superimposed rather than demonstrating
finger-pad contact.
At a newly visible physical pickup, it snapshots the
pre-overlay native and verified displayed distal thumb/index frames, each
expressed in its own Hand-local centimetre basis. It includes weapon/player,
hand and frame identity, positions and up/forward axes. The observed diagnostic
`weapon_id` is zero and cannot independently establish weapon ownership.
Capture precedes scoped
restoration, emission uses value-only data after successful presentation recovery,
and a mismatched capture sequence produces `unavailable`. It neither writes a
pose nor measures pads. Tests cover a rotated/translated hand map, separate
native/displayed references, changed frame rejection and post-restore rejection.
Keep the current accepted reload flow and visible mesh while qualifying native
finger-pose reuse plus a measured contact/axis reference; there is no new IK,
animation-time setter, ammunition state or independent mechanical writer.

### Displayed contact tangent and depth inspection — host-tested only

The revised visual frame retains the verified skin-pad midpoint and constructs
up from thumb toward index. Native distal +X axes point along each digit;
their mean projected perpendicular to the pad gap supplies projectile direction.
Mesh -Z follows it. The offline Ray replay at .7/.7 yields hand-local directions
approximately left `(-.05292,.99517,.08269)` and right
`(.09508,-.95800,.27053)`. These are derived pose measurements, not socket axes
or a new native animation. A degenerate mean/gap, changed live bone or failed
scoped restoration hides the visual. Native centimetres and orientation convert
through the current exact camera basis; the mesh centre meets the midpoint.
Tests cover both hands, camera rotation, invalid basis and post-restore rejection.
Runtime visibility/contact/comfort for this axis remain unobserved.
The root/barrel/gate/drum reader also brackets its synchronous sample with the
same weapon's finite `m_fRotate`; any change rejects the geometry. Native degrees
travel beside the explicit pre-native/post-overlay source. This host-tested
scalar correlation does not establish how `RotateElementWithAnim` composes the
authored drum animation, per-round indexing or individual chamber occupancy.
The revised finger-reference emitter also takes weapon/armed-hand/context from
the current native reload snapshot, not the ordinary idle admission reader.
This removes the source of the historical zero ID while waiting. Snapshot
validity is explicit; the changed emitter has no fresh live correlation yet.

The newer sparse pickup diagnostic is **host-tested only**. With the same verified
displayed finger snapshot it records skin-pad gap and whole-mesh transverse span,
then each pad point's unsigned distance to the actual displayed cartridge
triangles and its signed axial station from the rear-most mesh base toward the
tip. Conversion includes the displayed mesh centre and CoJ centimetres. A negative
station means behind the base; it is not negative penetration. Axial separation
and distance asymmetry can expose a longitudinal mismatch that gap/envelope
alone cannot describe. Edge-distance fallback covers degenerate triangles.
The triangle search runs only on a requested sparse pickup measurement; normal
frame presentation retains the existing pose. Invalid frames or incomplete/
non-finite paired measurements remain unqualified. The offline analyzer preserves
older logs without these optional fields. Neither an envelope overlap nor small
point/surface distances prove pad/case contact, the historical floating report's
cause, loading-port clearance or compositor depth. No extra position correction
or occlusion path follows from these measurements.

The renderer's read-only `manual_reload_depth` observer records target/depth
surface identities/descriptions, viewport/depth states and available fixed-
function view/projection at full eye completion. It samples at most six times
per manual opening around held appearances. Real host D3D9 tests establish
non-mutating observation and resource release before reset. This does not prove
Chrome's eye-depth lifetime, hand contents, shader matrices, sampleable format
or cross-API transport. `occlusion_admission=false` remains mandatory; no new
draw/depth-copy path is enabled.

Qualified held entry into the existing grip zone now supplies a separate 9 ms,
amplitude .10, 90 Hz cue. Initial pickup uses the insertion journey/time guards;
replenished cartridges require a fresh press. Withdrawal beyond 22 cm rearms
the 18 cm entry, with a separate 180 ms output cadence. The native-confirmed
18 ms/.25/120 Hz insertion pulse retains its own 80 ms cadence and priority.
Freshness/ownership/restoration fences apply to both. Host tests cover boundary
jitter, immediate acceptance after entry and reacquisition. No ammunition is
granted on entry and physical delivery of the new cue remains pending.

Square's released baseline is now tied to usable gameplay and observed player,
context/input generation and weapon. Lost availability or ownership invalidates
it. Fresh physical release still discharges an old claim after disabling manual
reload so the conventional path can recover. Host tests reproduce held recovery
boundaries; live/menu/disable coverage for this strengthening is pending.

### Original reload audio boundary

Peacemaker, Frontier, Walker and Cogswell ammo parameters select the original
`Frontier_Ammo_Open` buffer. Native `OnHandStateStarted_Reload` calls
`Weapon.Reload(ammoIndex,0)`, which starts this sound before the completion
transfer. Direct `PawnArmed.WeaponReload` is a separate count/reserve transaction;
its Boolean alone does not qualify an audible unit insertion. The native game
event is also not an audio acknowledgement. A future optional sound must follow
coherent same-owner loaded +1 / matching reserve -1 readback, use the original
sound-only route once and preserve acceptance/closing even on an audio fault.
No added sound is enabled: the existing clip's insertion-specific content and
overlap with native entry/animation audio remain acoustically unqualified. Keep
those checks within the ordinary combined reload session, without replaying a
reload callback, cylinder rotation or a second fallback sound.

The original Data2 inventory measures `Frontier_Ammo_Open.wav` as
30720/44100 seconds (about .697 s); PCM peak/RMS/envelope and nominal overlap
windows establish neither its insertion content nor actual playback duplication.
`SoundBuffer.Accept` also filters suffix length, beyond ordinary filename prefix
matching. For plain `Schofield_Reload`, the inspected `_Beg.wav`/`_End.wav` names
exceed its seven-character suffix limit, while `Schofield_Reload.wav` passes.
The begin/end files are byte-identical; that fact does not prove both are selected
or audible. Current VFS overrides/order, caches and native skin/event callbacks
remain separate evidence requirements before adding a one-shot.

The two-index families have different original defaults. Remington and SawOff
inherit `WpnAmmoShotgunRemington`: both indices have null body/end reload
buffers, with `Data/Sounds/weapon/Schofield`, prefix `Schofield_Reload`, assigned
to **begin**. Derringer and both Lemant ammo parameters instead assign
`Frontier_Ammo_Open` to body, with null begin/end. The original
`OnHandStateStarted_ReloadBegin` and `OnHandStateStarted_Reload` callbacks loop
over every ammo index, even when the eventual non-whole-clip transfer stops
after one success. Static call multiplicity is not proof of audible doubling.

`Weapon.ExecSound(weapon.GetAmmoParams(index).m_cSBReload)` is the separate
sound-only Java dispatch candidate: it respects native sound disabling, uses
one-shot false and reaches the original owner-attached sound route without
calling reload callbacks, ammo/reserve setters or `ReloadRotate`. For
Remington/SawOff the body buffer is null, so this candidate is silent; replaying
their begin sound is not a qualified insertion sound. For Derringer/Lemant the
Frontier clip's content, existing entry audio and overlap remain unqualified.
Use only a freshly proven same-owner indexed unit transfer for any future
optional call, preserve final closing and accept audio failure silently without
fallback or retry. Static routing alone enables no extra audio or weapon.
