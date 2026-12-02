# Gameplay validation boundaries

[Validation](../VALIDATION.md) · [Pending headset checks](../VALIDATION.md#pending-headset-checks)

## Detailed acceptance boundaries

Earlier dated observations retain their original scope. The
[current snapshot](../VALIDATION.md#current-state) distinguishes subsequent
changes, physical verdicts and remaining checks.

The mounted native-state observer is implemented and host-tested for explicit movement tracing.
It reads reciprocal mount ownership, gait, requests, turn rate and cached velocity
without driving the horse or advancing simulation. The x86 D3D9/OpenVR proxy
builds; focused fixtures cover JNI failures/cleanup, ownership changes, LAA IDs,
nonfinite or drifting cached values and diagnostic cadence/budget. Host checks
are separate from live evidence; no mounted steering/speed/comfort verdict follows.
Source-only optional spatial telemetry records the player's JNI world-position
and unmodified camera position/heading with a double-read and stable-generation
gate. Its offline analyzer retains compatibility with earlier logs; valid nearby
endpoints yield displacement chord speeds and signed camera yaw, not instantaneous
speed or input causality. The current combined candidate includes this observer;
its spatial extension has no new live or headset evidence.

The read-only offline analyzer accepts a **collected, inventoried** run directory:

```powershell
python tools/analyze_coj_mounted_motion.py "<collected run directory>" --output "work/mounted-motion-analysis.json"
```

Choose a new output path outside the evidence directory. It verifies run/build
markers, deployment and inventory hashes; rejects malformed observations;
reports bounded comparable native-cache samples, R1/run changes, reins sign and
gaps, plus spatial endpoint pairs when those fields are present. Unknown owners,
failed reads or unavailable inputs break comparisons.
Cached physics velocity can predate the captured input, and rider cache excludes
parent motion. No same-frame causal inference or headset acceptance follows;
actual mounted response and comfort require a supervised physical session.

The 27 October Steam operator session confirms visible campfires and encountered
world effects, and accepts the corrected horse peripheral effect in the exercised
PS VR2 context. Mounted steering remains difficult; the operator reports better
response while holding R1, which also increases speed. This accepts the observed
mask presentation, not steering, reduced nausea or general mounted comfort.
The supplied Winchester reload clip reconfirms precise/awkward insertion and
intermittent unnatural support-hand poses; reload ergonomics remain rejected.
Native transfer telemetry and successful insertions do not qualify contact or
hand presentation. The completed canonical telemetry profile still rejects the
eye-baseline comparison; scoped operator acceptance does not override it.

For subsequent candidates, the sampled `camera_native_stereo_frame` event
records physical and render eye offsets, render-device identity/generation,
the natural camera basis/position, tracked head centre, predicted applied
basis/position, and source/derived position readback after the native camera
update for each eye. Missing or non-finite readbacks are recorded as
`unavailable`. Focus can intentionally change the render offsets. The canonical
verifier checks the declared scene magnification against both copied eye
offsets, including preservation of their binocular centre, and checks their
applied baseline in centimetres. It still requires unmodified physical baseline
samples from at least two distinct frame sequences. Older logs without transform
telemetry retain the original comparison. The geometry gate rejects duplicate
or inconsistent optical fields, non-finite frusta and reversed or collapsed
frustum bounds. Synthetic regressions cover the intended 2x reduction,
invalid, missing or duplicate magnification, incorrect offsets, incorrect
applied baselines, repeated physical frames and invalid projections.
The baseline rejection retains the complete offending sample and
its expected distance, applied distance, error and tolerance in centimetres.
The historical rejection and unresolved physical gate remain unchanged.

The exact GOG build has scoped operator functional acceptance, including loading
existing Steam saves. This is experimental compatibility of the tested build,
using the same mod, not a second supported campaign/hardware target. Installer
Steam/GOG discovery and exact original-file admission are implemented; standalone
installer interaction remains distinct from the earlier local GOG deployment.

Acceptance applies only to the specific PS VR2 Sense / D3D9 / OpenVR scenes
reported by the operator. **The combined candidate has now been exercised;
corrections made after that feedback still require a new headset session.**
No prepared build, host test, source revision or offline
Java derivative establishes new physical acceptance. The accepted 2804×2860
startup reference does not validate the current candidate's resolution.

- **Scoped Winchester:** two-hand hold and R2 firing retain exercised acceptance.
  The operator now accepts the large reticle/scope view and controller aiming,
  superseding the earlier binocular-fusion rejection for that presentation.
  Head rotation is defective: horizontal response is inverted and vertical
  response absent. A later exercised candidate still moves aim inversely with
  horizontal head rotation despite the controller-owned render view. That gate
  remains rejected. Current source additionally suspends HMD-driven actor yaw
  while the exact native scope is visible, retaining the controller tracking
  reference; this upstream correction is host-tested only. **The 26 October .6
  session reports the zoomed reticle center differs from actual bullet impact**;
  precise shot agreement is physically rejected. Verify the native shot/impact
  path against the optical ray before adjusting constants. Square reload and
  recovery remain open.
  Source/bytecode audit and projection characterization additionally establish
  finite-depth parallax between the fixed reference marker and nearer/farther
  points on its own pre-spread muzzle ray. This does not attribute the reported
  miss: the retained report lacks the firing-time ballistic/impact witness.
  Native spread/velocity and the actual hit must remain separate from that
  optical limitation; no speculative reticle offset has been applied.
- **Ordinary Winchester:** the 26 October .6 PS VR2 session confirms unscoped
  R2 now fires correctly, superseding the earlier basic-zoom/no-fire report.
  Manual reload is accessible but insertion is awkward: the accepted release
  target is very small and does not coincide with the visible loading mouth.
  Firing is headset-validated in this context; ergonomic insertion is rejected.
  That run used a generic 14 cm weapon-grip zone. The host-tested successor
  expands it to 18 cm while retaining the grip centre.
  Prior passive loaded +1/rifle-reserve -1 evidence does not by itself qualify
  this session's exact transfers or interruption recovery.
  Offline topology now identifies a receiver exterior lip independently in both
  exact Winchester meshes. It is 18.52 cm from Holder in bind geometry, while
  GunLoader's pivot is 2.66 cm from its summary centre. The inspected original
  player reload clip has constant weapon channels, confirmed against the
  isolated original engine reader, and does not establish opening clearance.
  These findings justify a displayed lip/gate/tip observation, not an active
  socket, arbitrary radius increase or physical acceptance.
- **Horse comfort:** the 26 October .6 rider session remains severely
  uncomfortable due to apparent speed/large mounted motion. The peripheral
  mask looked unfused in binocular VR ("balaclava" effect) **while the option
  was enabled**. The operator then disabled it because of the discomfort.
  Retained telemetry samples show only comfort Off and zero dimming, consistent
  with that later setting; the retained log cannot show the enabled-mask pixels
  or identify the binocular mismatch mechanism. R1 is the
  native mounted gallop/hold action, which may amplify motion; separate native
  speed, rider camera, rein and mask ownership before changing behavior.
  A source/GPU regression has since demonstrated that the old equal-UV circles
  attenuate corresponding head rays differently under asymmetric eye optics.
  The corrected mask uses a common head-space angular cone projected through
  each physical FOV and eye rotation; WARP checks cover asymmetry, cant,
  preserved alpha/central view, Off/idle, invalid pairs and scope precedence.
  The later 27 October Steam session accepts the corrected effect visually.
  Horse speed, rider motion, R1 handling and reduced nausea remain unqualified.
- **Public installation:** the operator completed the .6 installer and collected
  a local report, but found the menu/command-line workflow unintuitive. A
  Western-themed WinForms installer has since been implemented locally, with
  source/launcher host tests and an inventoried local ZIP smoke verification.
  The operator reviewed the first GUI as clearer than the numbered menu; the
  Manual resolution Save action subsequently surfaced an unhandled PowerShell
  `CommandNotFoundException` (`if`) in the generic child-process completion
  callback. That callback is corrected and now has host regression coverage for
  both success and failure exits, including control re-enablement. A subsequent
  operator test of Save resolution and Install/update using source-checkout
  scripts failed: both attempted to load the ZIP-only `release-manifest.json`,
  displayed CLIXML error serialization and left the exit code blank. A blanket
  source-folder rejection then blocked the operator's main GUI actions; that
  restriction is superseded by automatic verified local packaging. The GUI's
  repository bridge retains the existing native build provenance and the public
  manifest/game/restore checks. Preference-only saves require no packaging.
  Public package preflight also requires the portable native build manifest to
  agree with the release source commit, Release/Win32 native stereo target and
  verified artifact inventory before existing installation recovery begins.
  Host fixtures reject conflicting identities, missing/duplicate artifacts and
  mismatched hashes, sizes and roles. This check retains legacy .7 compatibility.
  Child processes now produce UTF-8 text for information, warnings and errors,
  retain their native handle and forward explicit exit codes. Host tests include
  real asynchronous children, failed actions, inherited foreign module paths
  and control re-enablement. Opt-in exact-game integration through the encoded
  GUI command builder passed all actions, fresh sessions, Manual size changes,
  reload on/off and preserved updates, uninstall and injected-failure rollback.
  Separate Windows PowerShell 5.1 WinForms UI checks at the current Windows DPI
  exercised Verify, Manual 2804x2860 Save, Install, PrepareSession, Status,
  Diagnose and confirmed Uninstall on an isolated original-game copy, plus
  Browse selection and real Steam rescanning. Original game/video bytes were
  restored, and the actual Steam installation's binary/archive hashes remained
  unchanged. These are host/UI results; operator confirmation of the revised
  installer interaction and physical gameplay remain separate gates.
  The native Options > Game manual-reload selector now has host coverage for
  Install default/Off/On, persistence and safe transitions. Installed capability
  and runtime intent are separate. Live switching and widget readability remain
  pending.
- **Mounted Gatling:** firing and right-stick X/Y traversal were exercised and
  functional. Precision/reticle accuracy, exit and interruption recovery need
  separate evidence; an earlier inability to fire has been superseded.
- **Manual revolver reload:** a later long session recovered *one exercised
  revolver* with ten native single-round loads, matching reserve debits and
  operator confirmation. An earlier original-campaign failure remains relevant
  to broad compatibility, not the latest result for that weapon. Cartridge
  contact and reliable loading across the admitted models remain open.
- **Schofield base:** exercised manual whole-clip loading has scoped functional
  operator acceptance: offered amounts follow missing rounds, with six correlated
  native transfers and matching reserve debits. Retries and ugly bundle geometry
  remain rejected/unresolved. A held empty-trigger opening immediately closing
  on its own hold has a source correction and host regression; release-only
  carry failures remain unattributed. Current source replaces its old proxy
  bundle with repeated imported textured cartridges; appearance/contact remain
  physically unqualified. No acceptance extends to Schofield A/B or all models.
- **Floating reload coaching:** the operator reports pronounced flicker during
  loading. A host regression reproduces optional-button-icon expiry removing
  a still-current instruction from repeated eye images. Source now refreshes
  only controlled text as a semantic fallback, preserving captured layout,
  native HUD and the original owner/deadline fences. Text deadlines use the
  presenter's clock; gesture continuity retains its high-resolution clock.
  This closes a demonstrated host path, not all physical instability/readability.
- **Other reload families:** current source integrates Winchester/scoped
  Winchester and Volcanic native unit cycles, Remington/SawOff/Derringer/Lemant
  selected-index unit loading, and Schofield A/B whole-clip insertion into
  the manual option. Ordinary Winchester firing and approximate manual
  insertion have the limited .6 verdict above; the remaining extensions have
  no live/headset verdict;
  published .5 behavior is unchanged. Generic grip-zone interaction, provisional
  ammunition/bundle presentation, per-model mechanics and recovery still require
  physical qualification. See [exact reload research](../research/COJ_RELOAD_OWNERSHIP.md).
- **DLAA/DLSS:** saved options and x86/x64 GPU helper tests do not modify the
  game's native output. HDR-alpha/source-coverage/depth/motion ownership and
  atomic stereo reconstruction are unqualified. The independent-resolution
  prototype remains rejected and disabled.
- **Campaign/recovery:** original-campaign New Game/loading, chapter transitions,
  checkpoints, recovery after death, secret scrolls, a distant campfire, exercised
  cinematic recovery and specific locomotion/body/holster/bow/Hands interactions
  have scoped positive reports. Unencountered effects, broader horse contexts,
  recording stutters and the full campaign run retain separate gates.

Build/test snapshots and canonical per-run verdicts are retained with local
evidence. Host checks do not establish physical acceptance; a canonical failure
for an unobserved menu route does not override scoped operator observations.
See the [evidence policy](../VALIDATION.md#evidence-policy) for preparation and
collection. [Release notes](../../release/RELEASE_NOTES.md) record earlier
package behavior.

## Host verification boundary

Host fixtures cover runtime policy, exact adapter rejection/restoration, archive patches and evidence tooling. Their results establish implementation behavior under the tested conditions, not physical acceptance, performance or campaign coverage. Preserve the existing scoped operator declarations separately; current post-.5 changes still await their physical checks.

Cross-refresh host coverage now includes 72/80/90/120/144 Hz input and producer
pacing, constant native movement magnitudes, one jump press/release and equal
elapsed-time yaw through repeated production phases. All five default controller
profiles have logical-action and critical semantic-route checks. Non-Sense
profiles remain experimental: the fixtures do not measure native distance,
simulation-clock/wall-clock ratio, jump apex/flight time, real input availability,
grip alignment or device comfort. A meaningful cross-rate comparison needs the
same save, stance, stick input and native character permissions, without Focus,
pause or time dilation; measure actor displacement and native/game versus wall
time, jump trajectory and actual producer cadence, including any reprojection.
Do not infer universal headset parity or request a repeat of accepted Sense
controls solely from this host audit.

The remaining-weapon offline laboratory additionally executes separate Winchester
and Volcanic bytecode derivatives under modeled scheduling/transfer, inventories
original authored animation metadata, and tests native index-choice prediction
for Remington/SawOff/Derringer/Lemant. A separate in-memory selected-index helper
has interpreted coverage using original count/reserve setter bytecode, untouched
slots/pools, callback reentry and partial-failure quarantine. It remains uncalled
from original gameplay and has no supervised wait/gesture/animation admission.
A further in-memory session derivative composes that unit helper with the native
request/pre-Clear wait, watchdog and zero-transfer closing. Interpreted checks
cover its ticket/veto ownership, native clock, event readback, both indices and
hands, final reserve, cancellation/reentry and partial-exception quarantine.
Late callback invalidation is checked before writers/events using the retained
Java fields; exhausted waits close on the retained machine even without a new
unit. The session's post-close vector now also guards the three original counter
maxima and direct ammunition backing fields; modeled counter/owner/ticket/state
mutations, reentry and exceptions quarantine ambiguous results. All four
exact-class derivatives pass the shipped JVM's `-Xverify:all`, while a corrupted
helper is rejected with `VerifyError`. These are interpreted and JVM verifier
checks, not native callback or headset evidence.
The explicit indexed body-cycle laboratory additionally has interpreted and
shipped JVM verifier coverage for all four exact indexed classes. Each verified
selected unit may restart its retained body21, withdraw readiness until a new
native wait, and preserve the other count and every reserve pool. Fixtures cover
original Started/storage bytecode, repeated Lemant pistol/rifle units, shared
reserve, reentry, self-Clear scoping, watchdog, partial exceptions and probe loss
through native retirement. CLI exports remain non-installable; the production
manual variant now reuses the guarded cycle with exact indexed profiles, typed
Status1 feedback and replay/release recovery fixtures. Native scheduler/skin/audio endpoints are
modeled; no live mechanical playback or additional physical gate is accepted.
Cancellation/disable fixtures also reproduce and correct the support-trigger
release being re-added as a persistent claim by the gesture's consumed-release
sample. That sample stays consumed while the next fresh press recovers ordinary
fire. A replacement context/input/player tuple establishes a neutral baseline,
retires the old gesture clock and retains physical claims until a fresh available
release in the current source. Duplicate, unavailable, inactive, regressing,
stale-gap or retired-source samples cannot discharge them. Sequence reset and
Square rearming have host coverage; physical interruption recovery remains open.
The isolated lab outputs remain non-installable. Current source separately
composes their guarded transactions into the production manual variant and
connects the shared gesture; per-unit indexed animation, measured geometry and
physical coverage remain separate. No source change alters a deployed candidate,
qualifies native mechanical playback or establishes live ammunition transactions.
A regression demonstrates that naive
body21 replay invalidates the manual session despite suppressing extra transfer.
An optional lab body-cycle transaction now has interpreted coverage for original
transfer/state bytecode, guarded self-Clear, subsequent native wait, final closing,
reentry and partial-exception quarantine. Native skin/storage/scheduling remain
modeled. The exact normal and scoped Winchester derivatives independently pass
the shipped Java 1.4 `-Xverify:all`, each with an intentionally corrupted bytecode
control rejected. For **each exact class**, a modeled ten-round sequence ends at
12/12 loaded, zero reserve, ten events and native end22. The scoped rifle's
different ammunition class and optics remain separate from this shared
single-index/12-capacity accounting. An injected reserve change during the native remaining-ammo query
previously restarted body21 before fault detection; renewed readback now blocks
that transition. Additional native callback fixtures reproduced an extra round
when the probe vanished during body Clear or body start, or immediately after
the game event; an extended self-Clear veto plus same-owner native end22 abort
prevents the second debit in both exact-class modeled cases. Abort is scoped to the retained
hand, machine and weapon and does not qualify loss of all owner/state references.
Both class-specific lab outputs carry SHA-256 manifests under ignored `work/`.
These checks do not qualify actual Java game playback. The new combined manual
derivative now changes source admission, retaining separate unit/indexed/clip
paths; ordinary non-manual and wait-probe variants keep their earlier boundaries.
Square prepares a manual session when that option is installed; no new headset check or
acceptance is inferred from this offline work. Exact contracts are recorded in
[reload research](../research/COJ_RELOAD_PROFILES.md#offline-remaining-weapon-laboratory-and-authored-animation-boundary).

Additional offline coverage includes bounded ANM cubic/rotation/matrix sampling,
original Ray/Billy leg profiles, exact holster-frame recomposition and copied
bow/arrow geometry. The opt-in leg writer has separate focused host coverage.
Live mesh consumption, attached holster meshes, arrow pose ownership and
physical contact remain open.
The bow arrow object also feeds native dropped-ammunition position/direction,
so moving it cannot be assumed to affect presentation alone. Native tutorial
presentation helpers and archive integrity are interpreted-tested; dialogue/JVM
behavior, new glyph presentation and dispatch diagnostics await combined compiled
verification and relevant live/physical checks. No new acceptance follows.

The separate HUD batch collector has passing compiled host fixtures for bounded
sampling, hook/native-boundary witnesses, partial state reads, forwarding and
interruption/closure. Live decoder delivery and native-content semantics remain
separate gates.
The pass verdict qualifies only metadata continuity under those checks; capture,
alpha/coverage, eye/hand depth content and physical acceptance remain unevaluated.
Its offline analyzer component has interpreted synthetic/CLI coverage for schema,
canonical intervals, budgets, partial reads/closure and malformed claims.
A replay of inventoried historical live evidence contains six HUD batch rows,
four complete and two incomplete because no flush draw was observed. Three
complete eye pairs were present, but none correlated with a complete sampled
sprite pass; the target-correlation gate remains open. Parser success is
separate from the current producer's compiled behavior and graphical/physical
qualification.
The offline `hudBatch.targetCorrelation` component has synthetic coverage for
exact pass/owner/epoch matching, independent sampling and partial overlap,
producer log ordering, repeat-weighted draw counts and RT0 descriptor conflicts.
An observed correlation establishes sampled address/extent/format agreement
or differences only. Live overlapping samples, alpha/coverage, depth content
and retained lifetime remain unqualified; capture and occlusion stay unadmitted.

## VR settings and cinematic choice

Post-.5 source retires the held-Options quick editor and its renderer resources.
Native Options > Game owns cinematic/turning/weapon-guide/manual-reload edits and migrates the
existing saved version-3 preferences to version 4. Options acts on a fresh press, with no hold
activation or release replay. Startup/focus/owner release barriers remain separate
from editing. The retired overlay's earlier scoped acceptance is historical; it
does not require retesting or establish acceptance of the changed press timing.

The operator reports that buttons skip movies in theater but do nothing in
immersive presentation. Source review identifies both the proxy's cleared UI
edges and the camera-only early return. A separate skip intent now reaches the
original native Escape consumer while gameplay stays blocked. This correction is
implemented/host-tested for fresh input routing, one-sample consumption, native
eligibility, module/movie identity and JNI fault cleanup. Physical acceptance
remains pending; it must preserve
native unskippable scenes and cannot claim a completed fade from delivery alone.
Owner-stamped UI edges reject an earlier gameplay request on movie entry, and a
temporary natural-output fallback retains strict movie dispatch instead of generic
pause/navigation. No prior request is retried after a native rejection or fault.
Movie-to-movie owner replacement additionally invalidates pending input even when
presentation flags remain unchanged; its JNI identity epoch is tested separately.
The neutral release gate and fresh-press Options timing have offline coverage for
held startup/recovery, absent bindings, owner/time changes, unavailable trigger/
wheel history and nonfinite sticks. Preference persistence, native menu patch,
archive/JVM and bridge fixtures pass after quick-panel removal. These are host
contracts; the changed press timing has no new physical acceptance.

The boxing death report was an unresponsive native menu, not a demonstrated
renderer/process deadlock: fresh frames and normal shutdown continued. Exact
module bytecode identifies Space/ Escape as menu 38's native consumers; generic
UI Enter/mouse delivery does not reach that continuation. Visibility/type-gated
native dispatch and failure cleanup have host regressions. The latest operator
confirms death presentation/recovery worked in the exercised boxing context;
broader retry/exit and held-control transitions remain unaccepted.
Theater remains the default. Opt-in immersive movies use camera-only stereo:
gameplay/body/weapon mutation stays blocked, and invalid/dead/mission-end/frozen
owners retain theater. Immersive subtitle transport is now implemented/host-tested:
the exact module writer caches its normalized key/ID/movie, and the reader checks
active module, movie, native ID, visibility and subtitle setting before copying
localized Unicode into the captured pair. Wrong-ID hides, lifecycle/reentrant
callbacks, stale owners, JNI faults and the shipped JVM verifier have host coverage.
Theater retains its naturally rendered native pass. Subtitle visibility and
clearing have operator acceptance in exercised play; the later short test also
accepts readability of the revised presentation as recorded in the latest report
above. The report does not establish the subtitle rendering route for every
scene. Broader mode/campaign coverage remains unqualified. Host tests do not
qualify immersive comfort or recovery.
An earlier immersive trial reported intermittent wrong-image flashes lasting
about a second. After the continuity corrections, the operator reports no problems
while toggling cinematic presentation and entering movies, and no persistent flat
presentation afterward. The operator now explicitly declares the Hope stereo
recovery fixed and **headset-validated**, across multiple exercised cinematics,
entry/exit, hot theater/immersive switches even mid-sequence, different weapons,
headset recenter and continued gameplay. This is declared operator physical
evidence, not a newly collected telemetry result. It supersedes the earlier
Hope-specific physical gate without changing archived rejections. All-campaign
cinematics, unreported subtitle modes/timing, full comfort coverage, extreme
device/tracking loss and other headsets remain open. Continued gameplay does not
independently qualify every hand/reload interruption. No repeat physical tests
are requested for these accepted cinematic checks.

Retain the following protocol for later changes or unexercised contexts; it is
not a request to repeat the accepted settings/cinematic baseline:

1. **Settings:** press Options once for native pause; native Options > Game
   changes Cinematics. Holding Options must not open a second panel or replay a
   pause on release. Preserve available-release barriers after owner/focus loss;
   no wheel, shot or reload may leak through navigation.
2. **Physical melee:** the current contact route has scoped visor acceptance after
   defeating three enemies with Hands. On a later naturally available fight,
   broaden left/right hand, punch-shape and tracking/menu/recenter recovery
   coverage. Do not repeat the accepted fight solely to reconfirm basic damage.
3. **Movies:** set the mode before a naturally encountered scripted cinematic.
   Check theater and immersive when scenes are available, including native
   subtitles in theater, head tracking, coherent eyes and ordinary input after
   the movie. In unreported modes, broaden localized text timing, clearing at
   native hide/skip/end and subtitle-setting behavior; no previous movie's line
   may remain. Basic appearance and accepted recovery are not repeat gates.
   Do not replay a long campaign segment merely to repeat an accepted baseline.
   A fresh immersive Options/Circle/Cross/trigger selection should reach native
   skip when the scene permits it; a held entry/repeated frame must not skip again,
   fire or open pause after exit. This is a new input check, separate from accepted
   recovery. Frozen/unverified owners retain theater as the conservative fallback.
4. **Persistence:** after normal quit, prepare a fresh candidate for any later
   session and confirm the chosen mode was retained. A displayed save failure
   means the selection applies only to the current session.

Native Options > Game now includes cinematic and smooth/snap selectors using
the original game's widgets/fonts and original main/pause routes. This is an
implementation with host verification and scoped operator headset acceptance:
the native options work correctly in the exercised session. Individual widget
paths not described by that report remain unobserved.
An additional localized VR comfort selector controls holster guides, off by
default; the operator accepts the exercised guides and assistance on/off.
Unreported visual comfort, persistence and recovery remain separate gates. Labels
follow
the game's startup locale, with English/Spanish host coverage and English fallback.
The shared preference store preserves version-1 cinematics, defaults turning to
smooth, reads version-2 choices with guides off, and writes strict version 4.
Version 1 through 3 files retain install-default manual reload. The added Manual
Reload selector has localized Install default/Off/On choices and host coverage for
local edits, Cancel/defaults/reopen, invalid values, revision conflicts and failed
save/retry. Its expanded whole-control layout and live session transitions remain
physically unqualified; earlier native selector acceptance does not cover this row.
Cinematic-only changes preserve other choices. Invalid/unreadable startup files
remain preserved; edits can apply for the session with visible save failure.
Host fixtures cover editor conflicts, native OK request consumption/completion,
Cancel/defaults, missing resources, failed saves, scoped JNI cleanup, per-Show
recovery and preference preservation after quick-panel removal.
The shipped Java 1.4 verifier also accepts the transformed menu without class
initialization and rejects a deliberately invalid helper. This is JVM bytecode
verification, not native widget rendering or game execution. The positive
operator usability report does not separately establish both callers, native
text/font fit, selection by pointer, OK/Cancel/Defaults, persistence, switching
turn modes or held-input recovery unless specifically exercised.
Resolution remains startup-only: native options save Auto/75%/100%/125%/150%/200%
for the next candidate preparation; no live resize is added.

The launcher reports known startup-resolution fallback causes and the latest
identity-matched preparation outcome, separately from the saved next-session
profile. Reporting fixtures do not observe effective raster dimensions or add
headset/profile acceptance. Unsupported or unavailable requests still preserve
the selected game resolution through the existing reversible transaction.

Mounted peripheral comfort is implemented with host pixel/ownership coverage,
off by default and physically unqualified. The exercised guide option and
assistance toggle retain scoped acceptance; broader comfort and recovery remain open.

## Persistent manual reload candidate

Use one eligible single Peacemaker/Frontier with an empty support hand, missing
rounds and reserve. Prepare with `-BodyIkAtStart -LargeAddressAware -ManualReload`.
The support **trigger**, not Grip, carries/releases the cartridge.

Additional Frontier, Walker and Cogswell exact profiles are implemented/host-tested
for the same native unit-loading route. Cogswell observes rifle reserve; the
other admitted revolvers observe pistol reserve. Current source additionally
integrates the indexed, native-cycle and Schofield whole-clip manual routes in
[the implementation boundary below](#manual-reload-implementation-and-remaining-qualification).
Unknown variants retain their separately qualified native fallback boundaries.
Exercise each new model only when available in the combined campaign session:
Square opening/closing, one loaded round/matching reserve decrement per release,
proper capacity/no-reserve closure, both hand assignments and recovery. Existing
Peacemaker acceptance does not promote these profiles or their loading geometry.


The exercised flow is `READY -> OPENING -> MANUAL_LOAD -> CLOSING -> READY`.
Fresh left Square prepares; native opening enters a supervised wait without
automatic transfer. Weapon and independent hands retain controller ownership.
Pick up at waist with the free trigger, carry to the existing weapon-grip zone
and release. Each accepted insertion calls native `WeaponReload` once; native
inventory/capacity/reserve remain authoritative. A fresh pickup/claim can repeat
the process. Square again or the armed trigger closes early; that closing trigger
press must not fire. Release and press again to shoot. Full/no reserve closes
without another round. Unsupported positively identified contexts retain native
reload; observation failures do not authorize that fallback.

Operator acceptance covers Square preparation/closure, no automatic loading,
tracked hands, successive loading, insertion-only haptics and the exercised
weapon/menu interruptions. Complete inventoried right-hand Peacemaker captures
correlate accepted insertions with `loaded +1 / reserve -1`, sustained waiting
beyond the original bounded probe interval, coherent closing and scoped recovery.
The offline analyzer found no unexplained transfer in the reviewed captures.
These findings do not accept every weapon, interruption or comfort condition.

The operator still reports a floating cartridge rather than convincing finger
contact. Convincing grip remains the next visual priority. Offline contact replay
finds slight pad/case overlap, not a gap justifying another position offset;
this does not establish runtime skin contact or occlusion. The short support-thumb
gesture is implemented and host-tested, with no live/visor acceptance. It begins
only after a qualified native unit transfer, flexes from .7 to .75 and returns to
ordinary fingers by 180 ms while the cartridge stays hidden. Native closing
retains priority, so an immediate final-round close can suppress this gesture.
The adapter now distinguishes a continuation token from a physically held round;
composed host tests retain the full thumb gesture while that token is unclaimed,
and cancel it on a fresh pickup, owner/tracking loss or native finger rejection.
Physical acceptance must judge its timing and appearance on both support hands,
including interrupted insertion and immediate repickup; no replay or extra round
is permitted.

The manual candidate uses an 18 cm grip-proximity zone for readiness
and insertion. The operator reports improved loading in this revision, with
correlated native Schofield clip and Winchester unit transfers. The earlier
14 cm guide and hand pose retain their scoped acceptance. With the new zone,
exercise a release near the outer edge and a miss just outside, and verify the
readiness cue agrees with the transfer. For the base Schofield with ammunition
remaining, tap Square immediately after firing and after returning to idle.
Live observations show the base Schofield shot-tail press opening one manual
session after ordinary idle admission and reaching a native clip transfer.
Verify that changing weapon or losing tracking during the wait drops the request.
The grip carry rejects adjacent translation exceeding 12 cm or 3 m/s for either
hand, including release-only jumps. These are gesture UX bounds; sampled host
paths at 90/120/144 Hz retain ordinary transfers and continuation. Physical
fast/slow carry comfort and valid-pose tracking-relocation rejection join the
same batch, with no haptic/insertion replay or lost physical release barrier.
The read-only root/barrel/gate/drum observer has bounded live evidence of changed
native gate pose and independent drum motion. The six-mouth pivot-ranking diagnostic has
bounded live observations, but the gate element origin is an unverified pivot:
`gate_open_confirmed=false` and `socket_admission=false` remain mandatory.
The geometry observer brackets its reads with the same weapon's finite
`m_fRotate` and rejects phase changes. It emits native degrees beside each source
frame. The base Schofield now has bounded same-owner live observations of native
phase and displayed rear-mouth geometry during its ordinary manual waiting
phase. This establishes a diagnostic transform reference. Visible clearance,
binocular fit and true per-chamber state remain open.
No independent native gate/drum writer or authoritative per-chamber state is
implemented. The new Schofield source derives aggregate spent/live case visuals
and a short ejection fall from verified shot/unload receipts. Live queue receipts
and successful physical ejections were observed, with intermittent dual ejection
still open. Detailed visual fit remains unqualified. See [exact reload research](../research/COJ_RELOAD_OWNERSHIP.md).

Optional acceptance haptics require coherent native unit readbacks and fresh
capture/tracking/gameplay ownership. Host tests cover duplicate/stale captures,
replacement, release barriers and output faults; live submission records and
operator feedback accept insertion-only delivery in the exercised context.
The revised zone-entry cue is implemented and host-tested, without live/visor
acceptance; insertion-specific sound remains pending. The soft cue signals a
qualified held approach, grants no round, and does not delay the stronger
native-confirmed insertion cue. Withdrawal hysteresis and separate cadences
prevent boundary jitter from repeatedly pulsing.

`manual_reload_pinch` and `manual_reload_cartridge` have bounded applied/visible
and idle/hidden observations. The optional `manual_reload_finger_reference`
reader has bounded live snapshots of native/displayed distal fingers; its
`weapon_id=0` diagnostic field cannot independently prove weapon ownership.
The revised host-tested emitter uses the native reload snapshot instead of
ordinary admission (which is unavailable while waiting), with explicit snapshot
validity, armed hand and context. New correlation remains pending runtime.
Joint observations do not measure skin contact. The current compositor lacks
scene-depth occlusion; improved anchor position alone does not qualify the grip.
The new optional `skin_pad_gap_cm` samples verified displayed skin-pad separation
before restoration; host analysis rejects nonfinite/out-of-range values and
correlates snapshots conservatively. Whether the .357 visually fits between the
fingers remains pending headset observation.
The optional `case_span_cm` measures the displayed CC0 mesh's full local +Y
transverse envelope (centimetres). The offline signed gap-minus-envelope margin
is a geometry comparison, not an intersection test or headset contact verdict.
An optional, sparse pickup-only triangle-surface probe now samples both verified
displayed skin-pad points before hand restoration. The exact CoJ adapter maps
them into the same mesh-centred local basis used by the rendered CC0 cartridge,
including its axial centre offset, and measures each point's nearest unsigned
distance to the imported triangles (`thumb_mesh_surface_distance_cm`,
`index_mesh_surface_distance_cm`). The offline reader validates both together,
preserves older snapshots and reports the unsigned distance asymmetry. This is
sample-point proximity, not full finger skin/volume intersection, signed
penetration, visible occlusion or a physical contact verdict. Live correlation,
the visual grip and headset acceptance remain open; no anchor offset is tuned.
The same optional pickup sample now also reports each displayed skin-pad point's
signed axial station in centimetres relative to the imported mesh's rear base
(positive toward the tip), plus their longitudinal separation. These stations
distinguish a grip displaced along the cartridge from a lateral surface gap;
they do not establish casing contact or depth ordering. The offline analyzer
rejects partial/nonfinite station pairs and still accepts legacy distance-only
records. Physical interpretation remains pending a correlated headset sample.

<a id="consolidated-candidate-batch--host-tested-awaiting-runtime-and-visor"></a>
## Manual-reload implementation and remaining qualification

The current manual-option source is implemented and host-tested for sixteen
exact firearm classes through common native opening/wait/closing ownership.
New Winchester/Scope/Henry1863/Volcanic
insertions replay the guarded authored body cycle. Remington/SawOff, Derringer
and Lemant use a captured ammo index: one selected count rises, the other remains
unchanged and exactly one matching reserve decreases. No native whole-clip loop
is used for an indexed unit. Each verified indexed unit can replay guarded native
body21; readiness and cartridge presentation withdraw until its next completed
wait. Exact typed Status1 feedback, fresh pickup and cancellation/release have
host regressions. Schofield base/A/B deliberately load the native
remaining clip amount once, with a matching textured cartridge bundle, then
close. Base Schofield has scoped functional evidence as described above; the
textured replacement remains a source candidate. Rifle and shotgun profiles
have host-tested shape, pinch anchoring, stereo appearance and acceptance-pulse
selection. LeMat holds the appearance for the selected reserve through the
gesture. Physical appearance, per-barrel loading contact and per-unit indexed
mechanical animation still require a headset run.
Keep support slots empty; release the long-gun support grip for loading and
freshly regrip after closing. Indexed weapons require Square preparation, since
empty-trigger index ownership is not established. Existing revolver acceptance
remains limited to its exercised earlier route; it does not accept the combined
new derivative or all of its callback paths. Host regressions cover probe loss
combined with a thrown initial validator, event or body callback, including
the first heartbeat before any insertion, actual-weapon replacement and partial
indexed writes. They require no late
native transfer, preservation of the original Throwable, cleared transient
scopes and ordinary reload recovery after the retained body retires. Shipped
JVM verification checks the combined derivative and rejects a corrupted helper;
neither check establishes native scheduling or physical playback.

This source batch combines a native-confirmed support-thumb gesture, a
displayed-finger tangent axis for the CC0 cartridge,
qualified zone-entry feedback, stricter Square rearming after ownership/input/
tracking loss and native Square recovery after disabling manual reload. Native
ammunition authority remains game-owned; the manual gesture uses its 18 cm
generic insertion zone and existing body presentation.
An additional Winchester/Scope observer has host coverage for transformed
measured receiver geometry, the current textured nose/axis, synchronous native
phase/owner correlation and publication after accepted submission/mirroring and
native/graphics restoration. Suppressed cartridge overlays cannot report a
displayed nose. A retained Java object binds both trace reads and the geometry/
pinch callbacks; matching numeric IDs alone cannot validate a replacement.
JNI fixtures reject actual/active replacement, player/generation changes,
non-rigid or mismatching displayed frames, missing accessors and exceptions.
The analyzer preserves malformed or promotion-claiming rows as rejected.
These observers add no new headset evidence: loading clearance, release trajectories,
miss/retry ergonomics and precise cartridge-to-port contact remain open. The
ordinary Winchester receiver's native transfer is physically accepted, while
the earlier generic insertion's visible fit was rejected. Include its bounded trace in the existing combined loading check;
no separate headset run or repeated accepted firing/grip check is required.
Both-hand geometry and rotated-camera tests, fresh/duplicate/invalid gestures,
haptic priority/freshness and context/disable barriers have host coverage.
Host regressions cover a missed indexed release followed by immediate pickup
and a new manual request while the previously applied native reload action is
still held. The four unit profiles that replay the native reload body now check
the exact body instance, hand and reserve type. A retained completion veto
blocks a late automatic transfer until the replayed body retires. The archived
JVM verifier and interpreted callback cases cover the production derivative.
The bounded read-only mouth/tip prediction is host-tested for Winchester,
scoped Winchester, Remington and SawOff. It awaits live comparison with the
rendered geometry and clearance. Remington reports can compare the queued
shell tip and axis with the rear rim indicated by the original firing scripts.
During a focused loading check, collect both selected indices where possible.
The actual gesture still uses the grip zone.
Host settings fixtures cover migration to the install default, rejection of
missing or mismatched archive provenance, lookup of all manual endpoints on
the loaded player class, preservation by native menu edits, and per-channel
release after disablement and positive native retirement. Silent incomplete
cancellation keeps ownership and the control barrier until readback recovers.
The visible native menu selector is implemented and host-tested, including the
production archive composition and shipped-JVM verification. Live interruption,
disablement during loading, fresh-release recovery and native layout/readability
checks remain pending. On remains intent and never substitutes for verified
archive and loaded-class capability.
Direct native completion without an observed closing sample now discards pending
continuation tokens. Failed start/fresh preparation also clear them; a new
session requires its own initial waist pickup. Host regressions reproduce and
cover the former cross-session continuation and the former stale synchronous
ownership result on native insertion failure. Rejection versus invocation fault,
recenter, sample gap and regression have explicit cancellation reasons. No live
or visor acceptance is added by these regressions.
The read-only D3D9 depth observer is host-tested against a real host device,
including absent depth, attached D16 state and subsequent reset. It has no
exact-game observations yet and cannot authorize occlusion.
Offline same-frame depth pairing is host-tested against complete, missing,
reversed, duplicated, cross-generation/device and invalid-metadata fixtures.
It reports correlated/incomplete/rejected diagnostic groups without granting
capture correspondence, scene/hand coverage or a physical occlusion gate.

The sole physical checklist is [Pending headset checks](../VALIDATION.md#pending-headset-checks).
In its naturally encountered manual-loading and recovery checks, examine
cartridge/pinch alignment, the soft held-zone cue versus the stronger
native-confirmed transfer cue, thumb relaxation, drop outside the zone, fresh
pickup after a completed session and held-input release barriers. Check
tracking/menu interruption, manual preference disable, left-L1 interactions,
and visible HUD priority only when those contexts occur. These checks need no
separate micro-test or repeated proof of already accepted behavior. Compositor
finger/scene occlusion, exact port fit and broad interruption recovery remain
unqualified.

The default-off trace records zone entry/withdrawal, visual position/tip axis,
native insertions and submitted haptic type. Up to six `manual_reload_depth`
observations per opening record each eye's current target/depth/state at initial
held appearances; matching layout is not proven content. The offline analyzer
keeps these distinctions and never promotes a physical gate.
