# Rendering validation boundaries

[Validation](../VALIDATION.md) · [Pending headset checks](../VALIDATION.md#pending-headset-checks)

## Production D3D9Ex startup/reset gate

Primary GPU transport and normal shutdown passed their bounded physical gate.
Arbitrary reset, abnormal shutdown, sustained pacing and campaign transitions
remain open. A skipped classic shared-texture environmental test is neither a
pass nor physical validation. Transient host D3D9 CreateDevice failures have also
been observed; their cause has not been established.
Implemented hardening retains producer leases on a failed D3D11 copy-fence poll
and moves lease bookkeeping ahead of copy submission. Sampled lease telemetry
tracks copy ordinals and accounts for shutdown-drain retirements. The Release
build and GPU transport host test pass. Test-only injected GetData failures on
real queued D3D9Ex/D3D11 copies verify retention through pending proof, ResetEx
and device replacement. A separate event query on the original immediate context
proves retirement of all quarantined copies before cache reopening and fresh
generation admission. The fixture covers multiple retained leases, repeated
recovery, D3D9Ex/D3D11 replacement, mismatched endpoints and stale generations.
The GPU fixture also covers reuse of a completed copy query on the same
consumer device and context. The bounded cache discards queries on replacement
and leaves recovery queries and quarantined fences separate.
If that independent query also fails, cache reset, later polls and shutdown keep
the uncertain lease; the fixture explicitly drains physical GPU work before
destruction. Destroying a failed bridge does not mark consumer_done: a real
producer fixture retains its occupied slot, rejects generation replacement and
defers invalidation/shutdown after the consumer disappears. Original errors
remain counted, and the canonical verifier persists a failure even when recovery
succeeds with matching copy/completion totals and
zero pending/abandoned leases. This is host-tested consumer-query recovery;
native device removal, resource teardown/session recreation and runtime/headset
performance remain unverified. No timeout or skipped frame grants lease reuse.
A separate test-only D3D9 producer GetData failure while a real GPU copy is
pending now verifies quarantine of the affected ring slot, successful collection
through a healthy successor, and a single invalidation count across shutdown.
The fixture drains its GPU queue before teardown. Both failure injections run
only in the dedicated host test target. Earlier successful Release runs retain
their original fixture scope. The [current snapshot](../VALIDATION.md#current-state)
records the transient D3D9 initialization failure and the host rerun. Production
device-loss/reset behavior after an actual failed query remains unobserved.
The host startup contract additionally exposed partially restored factory slots
already pointing to retained originals. Cleanup now acknowledges those exact
targets without a write, preserving foreign conflicts and protection-failure
recovery. A deterministic regression and repeated host startup checks cover this
case; the external restorer and exact-game lifecycle effects remain unobserved.

## Image-quality profile acceptance

The native vertex-program diagnostic has bounded live delivery at 2804×2860.
Both eyes delivered selected program and constant readbacks tied to the native
FP16 scene copy. Observed draws identify skinning, wind deformation and
animated sky UVs. Actor and fragment ownership, previous poses, dynamic masks
and sustained diagnostic cost remain open.

**Experimental spatial processing, host-tested only:** strict independent
graphics preferences and WARP-rendered paired-image fixtures cover exact neutral
bypass, separate eye colors, preserved alpha, grayscale/gamma/detail/edge behavior,
caller-pipeline restoration, resource reuse, shared-endpoint rejection and
rejection before a first-eye write when the second endpoint is invalid. The
high-contrast cutout fixture exercises both polarities of isolated pixels and a
one-pixel strip while preserving a straight silhouette, both eye alpha channels
and the disabled pass. Actual foliage shimmer remains a physical comparison.
A cadence
regression establishes terminal old/new submission revocation on reported
consumer loss; actual device removal/recovery is not exercised. Ordinary presenter integration applies
the pass only to fresh native captures before VR overlay composition; repeat,
theater and private-bank paths bypass it. Missing/invalid configuration initially
disables effects; the source template is disabled. Native Options > Game now
exposes nine English/Spanish graphics selectors. The reconstruction request
offers Native, DLAA and DLSS Quality, with explicit pending/native-active feedback.
Version-1 graphics files migrate to native reconstruction; version 2 persists
the requested mode. Host bytecode/archive/JVM,
JNI and persistence fixtures cover ranges, separate readiness, staged defaults,
Cancel/reopen, conflicts, precise-value preservation, save errors/retries and
coherent publication without the renderer taking an editor/disk lock. The
sixteen whole selector rectangles have host nonoverlap checks; glyph fit,
controller reach/readability, actual live application and restart persistence
remain unqualified in the visor. The earlier exercised comfort menu acceptance
does not validate this expanded layout. No game/headset run or performance gain
is established by these fixtures. A future opted-in combined candidate must judge
clarity, diagonal shimmer/halos/softening, color/black levels, eye consistency,
unchanged VR HUD readability, expanded options/Cancel/Defaults/save behavior,
live changes after acceptance, cinematic/menu transitions and sustained pacing/
memory. Restoration/fallback after actual allocation pressure or device loss
remains unqualified. Existing Manual 2804x2860 acceptance below stays scoped to
its exercised ordinary path; it does not accept these effects.

**Experimental DLAA/DLSS backend, implemented and host-tested only:** an original
x86 client and x64 NVIDIA NGX D3D11 helper evaluate real DLAA and DLSS Quality on
controlled paired GPU fixtures, including GPU-generated standard depth/camera
motion/bias guides and independent per-eye outputs/history. Host fixtures verify
finite distinct output, mode/extent changes, incomplete-input and stale-output
rejection, missing runtime, early child exit, retained features across an eleven-second
idle interval, fixed IPC bounds and GPU completion
before output admission. This does not validate temporal image quality or speed.
Math/history and WARP guide fixtures cover projection, depth conversion,
camera reprojection, masks, reset/discontinuity policy and source rejection.
The isolated GPU depth-history mask also has WARP coverage for moving occluders,
newly exposed background, camera reprojection, both image jitters, finite/infinite
previous optics, explicit exclusions and conservative halo borders. Rejected
source/authority pairs withdraw both masks without changing the first output.
Real NGX fixtures preserve newly exposed current color with the GPU mask in
both DLAA and Quality. Inventoried reduced CoJ sequences also evaluate offline
with these GPU masks and preserve their protected output pixels exactly against
the full-current reference. Floating-point sampling/depth boundaries can differ
from the earlier double-precision CPU classification; mask equality and dynamic
material qualification are not claimed. This pass remains separate from active
game scheduling, native exclusions and presentation. Native-size sustained cost
and headset quality remain unqualified.
The experimental paired session and persistent worker now support explicit
opt-in transactional mask history. Host fixtures cover all-current first/reset
pairs, private previous-depth survival after input overwrite, independent eyes,
invalid policies/tokens, policy changes, unsupported executors, second-eye and
commit failure, cancellation during preparation/evaluation/commit, and mask-cache
retirement before a new workload allocates. The real NGX worker preserves exact
native center color on reset and newly exposed background while retaining source
retirement and authority resets. Recorded reduced CoJ sequences also run through
the integrated session in DLAA and Quality with same-source protected-color
checks. This does not enable the active game presenter, prove native dynamic
exclusions or qualify continuous scheduling, full-size cost or visor quality.
The opt-in native HDR-alpha diagnostic has D3D9Ex GPU coverage for copied FP16
values, bounded queue, source mutation after capture, provenance and preserved
target/viewport. Inventoried game evidence now delivers complete paired post-copy
grids and upstream producer witnesses, including complete shader programs and
effective blend state for the first alpha-blended draw. Observed RGB-only draws
and differing alpha blend operations prevent promoting that channel to qualified
depth from finite samples alone. Scene/hand/sky/transparent coverage remains
unqualified; shader source identifies a candidate, not full coverage.
The paired draw witness has bounded live delivery of exact vertex/pixel bytecode,
alpha/blend/color/depth state and secondary-target binding, frozen at the native
FP16 copy. It samples the first eight draws and every sixteenth through 1024.
Both eyes contain exact paired programs for skinning, wind, cloud UVs and
vegetation cutout. A standalone GPU fixture preserves RT0 bytes while writing
a secondary marker with those captured pixel programs and representative
RGB-only additive and source-alpha programs. A8R8G8B8 clamps overlapping
additive marks to one in the fixture. FP16 can accumulate values above one.
Multiplicative blending can change RT0 without writing the marker. A separate
standalone D3D9Ex owner verifies a leading full clear, opaque overwrite and
depth rejection, copy identity and bounded fence retirement. Both tested
blend modes preserve native bytes when mixed with opaque writes in that owner.
Unknown writes, incoming producer blits and secondary producer bindings
reject the mask. The read-only witness is host-tested for clear rectangle
mode, viewport, scissor state, incoming `StretchRect`, secondary target
bindings, `ColorFill`, `UpdateSurface`, `UpdateTexture` and patch draw ingress.
A device write into the current copy withdraws its currency until a later full
copy. The diagnostic also observes the producer and `1B_16` allocation
arguments and return identities, and the engine's initialization fill result.
The analyzer joins these receipts to inventoried same-device, same-generation
stereo scopes and post-copy consumers. One ordinary live capture qualifies ten
pairs at 2804×2860 and bounds the successful zero-color full fill for the same
texture between its creation and the first observed consumer. Earlier fills at
reused interface addresses are excluded by the texture-creation boundary.
This bounded verdict is independent of the full interaction verifier, which
did not observe the required left lower-body IK chain in that session. Full
resource lifetime, complete draw coverage and object or material ownership
remain pending.

A standalone D3D9Ex/D3D11 GPU fixture delivers two FP16 colors and two BGRA8
masks behind a common producer fence. It verifies full-size byte identity,
consumer retirement before reuse, pair rejection, revocation and quarantine on
fence failure. Inputs and faults are controlled. A separate packing test
preserves the eight-bit mask channel across the two APIs at native extent. A
single-slot fixture packs that channel during the real producer pass, skips
frames when either fence or the private reader owns storage, and resumes with
byte-exact stereo output. Shared and private image banks each require about
138 MiB at native extent, before sources, depth and allocation overhead.
Runtime integration, sustained cadence, memory budget, device loss and native
ingress remain open.
Actual CoJ depth transport, material/moving-object coverage, scoped camera jitter,
atomic eye-pair presentation and history, native raster reduction, menu activation,
reset/device loss, sustained memory/cost and headset quality remain unimplemented
or unqualified. DLAA/DLSS requests are saved and explicitly pending; game rendering
remains native. The standalone backend is not staged or linked into the presenter.
Shared sun-shadow work remains research.

The alternate hardware-Z source is implemented as the explicit
`-SampledSceneDepth` developer candidate. D3D9Ex/D3D11 GPU fixtures validate
native D24-range depth packing, retained leases, partial-clear rejection,
terminal copy and restoration. The explicit x86/x64 NGX fixture evaluates
DLSS Quality from D3D9Ex color and packed hardware depth in both eyes. The
game probe now has bounded live evidence of matched left/right hardware-depth
captures at 2560×1440 with the same frame, pose, owner and generation, successful
producer queries and grid readbacks. The state-query startup correction is
confirmed by actual device creation flags and successful acquisition. This
establishes source delivery in the exercised scopes.

The renderer's separate default-off full-size color/depth transport is
host-tested at 64×32 and 2560×1440. D3D11 worker readback preserves exact raw
FP16 HDR/negative channels and packed D24 after source overwrite and producer
retirement, with common producer/consumer completion proofs, bounded slots and
native state restoration. The real NGX fixture also consumes these immutable
private color/depth copies for three controlled stereo pairs. This qualifies
renderer infrastructure only. Ordinary play does not request the full-size
color option; the explicit sampled-source diagnostic now requests it for a
bounded copy-only worker audit. The collected game run now establishes scoped
live worker copies at 2560×1440 with exact native/worker center samples and
completed source retirement. This checks sampled pixels rather than a full-image
comparison. Dynamic motion, jitter, color/postprocess ownership and continuous
temporal presentation remain pending.

The optional exact-scene packet export and bounded paired worker handoff are
also host-tested. GPU fixtures at 64×32 and 2560×1440 copy both FP16 planes through
the existing shared bridges on worker threads. They reject mixed source stamps,
foreign device/generation/thread, aliased eyes and replay; independent completion
and in-flight invalidation preserve the producer leases. Missing copy acceptance
or a stale current stamp discards delivery without resurrecting an old result.
Ordinary play keeps packet export off. The persistent worker and source/input/
settings authority fencing are now implemented and host-tested: controlled slow
startup/inference never runs on the producer, source slots become reusable while
inference is blocked, restored authority cannot revive old work, timestamps
cannot be renewed at submission, unknown authority revokes, and partial/expired
results stay unpublished. Three real NGX Quality stereo jobs complete at controlled
extents on one persistent worker with reset history and explicit full-current
masks. These fixtures do not establish game reconstruction or frame-rate benefit.

The bounded `SampledSceneDepth` game probe now compares full-size private native
color/depth center pixels against the persistent worker's copies. Both eye stamps,
source/worker threads and shutdown retirement are logged; ordinary visor pixels
remain native. A collected run now passes this bounded live transport gate with
matched source/worker identity and complete retirement; it supplies no inference
or presentation output. The read-only `tools/analyze_sampled_worker.py` verifies inventory
hashes, deployment/run identity, matched eye records, exact sample checks and
shutdown counters. Its copy-audit verdict remains separate from the canonical
verifier, headset acceptance and reconstruction admission. It does not rewrite
manifests or turn an unobserved loading-select or menu-back route into PASS.
The latest collected copy run also supplied two reduced-size real game pairs
for offline DLSS Quality. NGX evaluated both pairs with zero motion and reset
history. The game path still presents native color.

The sampled-source diagnostic now includes a live final native BGRA8 eye preview,
joined to the same native HDR/depth snapshot by frame, pose, eye and device
generation. Host tests verify source overwrite survival, rejection of foreign
eye identities and inventoried paired previews. Collected stereo previews
confirm matching final-color and depth silhouettes in reviewed interior and
exterior gameplay, including hands, weapons, people and horse. The read-only
analyzer counts complete final-color pairs separately from worker copies.
NVIDIA NGX evaluates the recorded final BGRA8 eyes offline in DLAA and DLSS
Quality after channel reordering and normalization to FP16. Every evaluation
resets history and supplies zero motion. Wider visibility, display transfer,
temporal quality and live reconstruction remain unqualified.

Sampled native optics export is implemented and host-tested. The pinned
projection was exercised offline in both finite and infinite far variants.
The probe records one matrix per eye at depth capture and can correlate it
to final native color. The worker's controlled NGX sequence exercises
consecutive-frame history and resets on hook integrity and authority changes.
A GPU fixture rejects motion into invalid previous clip depth. An earlier
collected temporal run failed final-color optics equality despite passing its
canonical transport profile. Depth-only offline reprojection and native
camera-restoration emulation are diagnostic geometry evidence.
The optional `-TemporalSequence` preparation selects two four-frame source
bursts while preserving the total eight-frame attempt limit. Its analyzer
requires a consecutive stereo transition with matching source identity,
optics and recenter sequence. Rejected or pending source copies remain gaps.
The established `-NativeResolution 2804x2860` profile admits this option in a
separate run with the automatic resource census disabled. Explicit census and
sampled-depth requests remain mutually exclusive. This combination has host
workflow coverage. Its first live run requested full-size color and exceeded
the two-slot storage budget before any depth substitution. It supplied no
qualified temporal frames. The corrected temporal mode disables the full-size
color copy, retains immutable reduced HDR/depth/final previews and reports those
observations separately from worker packets. A native-size GPU fixture covers
retained pixels, optics equality, state restoration, retirement and rejection
from the full-color packet path. Game-source capture remains pending.
The completed-eye read now preserves active eye/frame/pose after the native
renderer restores its prior camera and independently validates the matrices.
Fresh collected evidence qualifies eight reduced stereo pairs with matching
final-color/depth optics and six adjacent transitions. Offline DLAA and DLSS
Quality exercise history reuse using camera reprojection and zero jitter. In
this replay, a spatial depth-disagreement bias mask and a full-current mask
produced byte-identical outputs despite verified delivery of distinct masks.
Resetting history changed the outputs. Protocol 2 now replaces fully marked
pixels explicitly after NGX. Its separate GPU readbacks check partial and fully
marked regions, both jitter axes and distinct fenced eye outputs. Offline
replay of the recorded zero-jitter pairs verifies the marked outputs against
the corresponding full-current reference. This qualifies preservation of the
provided mask in the isolated helper. Scoped game jitter, dynamic-object mask
semantics, temporal headset quality and full-size cost remain open.

The diagnostic candidate also implements joint FP16 color/packed-depth previews
from the same `1B_16` boundary. They are point-sampled to at most 512 pixels per
axis and retain one immutable producer lease until readback. Host tests cover
aligned near/far color-depth patterns, native state restoration, source overwrite,
retained lifetime and manifest-last export. The collector hashes these run-local
files without changing acceptance. Collected previews now show bounded
color/depth correspondence for native hands, weapons, people, horse, ground,
structures, foliage cutouts and sky in the exercised outdoor scene. Other
transparent effects, broader scenes and animated-object motion remain open.

An offline evaluation accepts those reduced native color/depth inputs in real
NGX DLSS Quality and returns complete left/right outputs. It resets history,
supplies zero motion and full current-color bias, and therefore establishes
input compatibility only. Native-size transport, scoped jitter, qualified motion,
continuous histories and game presentation retain their independent gates.
Neither coarse grids nor diagnostic previews admit a production temporal consumer.
See [hardware depth ownership](../research/COJ_PPFX_TARGET_OWNERSHIP.md#hardware-depth-candidate).

**Headset-validated, scoped:** the operator accepts ordinary native stereo with
Manual 2804x2860 after repeated play with perceptibly improved clarity, coherent
stereo and no perceptible performance issues during the tested resolution scenes.
It is the chosen local Manual default for the PS VR2 reference
setup. Prior effective-size evidence supplies full-size color/depth/viewport draws
in both eyes, equal-size captures, distinct measured 2804x2860 D3D11 outputs and
successful matched-pose submission. This is actual world raster resolution,
not window/mirror enlargement. Do not require another identical physical test.

The isolated, visible and native-identified global MenuMain uses the 2560x1440
angular reference while preserving capture aspect and native cursor coordinates.
The operator accepts the main-menu GPU/angular correction and confirms that the
menu-only GPU replacement resolves the severe slowdown.
The rejected CPU resampling variant is superseded; it is not an alternate active
route. Pause, loading, movies and native stereo keep their established layouts.
See [menu ownership](../research/COJ_UI_MOUSE_PATH.md) and
[resolution evidence](../research/COJ_VR_RENDER_RESOLUTION.md#explicit-native-resolution-trial).

Ray's exercised 8 cm horizontal visual setback with the retained distal-coat
partition has operator acceptance. Retain that partition and scoped pelvis
restoration, without camera, actor/collision, hand-target or Billy adjustment.
This closes the requested fit check, not a cloth-physics or whole-campaign gate.

**Implemented/host-tested:** saved launcher profiles, startup-only application,
query/caps bounds, pixel-count scaling, separate session/install video journals,
conflict preservation and interrupted preparation/recovery. An isolated exact-game
host sandbox exercises profile reapplication, updates and original restoration.
These tests do not qualify other dimensions, headsets or GPU/CPU memory limits.
Missing or incompatible queries preserve the selected native settings with a
visible explanation and retain profile intent for retry next preparation. In .3,
a missing preference uses Auto; every explicit choice persists, including Preserve
and the operator's Manual 2804x2860. This product default does not qualify memory,
Background/Scene identity or other headsets, and publication does not extend the
physical acceptance carried forward from .2.

**Open:** quantified sustained frame timing, recording compatibility, reset/device
loss, memory/VA/loading headroom, general
Background/Scene recommendation equivalence, other profiles and broader campaign
continuity. Full-scene white flashes were reported earlier; subsequent exercised
sessions are symptom-free and sampled source data has no detected white jump.
The intermittent cause remains unknown. On 30 November the operator ended active
flicker monitoring after no noticed recurrence. Retain the default-off luma
observer for use only if the symptom is reported again. The independent
private-bank prototype remains rejected and off. Archived general-verifier
failures retain their own verdicts.
An offline join of the inventoried 2804×2860 material run found five sampled
producer submission rejections on recenter poses during returns from flat
theater to native stereo. Both native eye captures completed and D3D9 Present
succeeded. All five matching 16×16 desktop RGB
grids were black, with nonzero samples on the next desktop sequence on the
same backbuffer. A second run's saved luma analysis contains both black and
lit samples after producer rejection. The sparse archives leave the rejected
frames' eye pixels and visor output unobserved, so the translucent flicker
and the branch that rejected the producer submission remain open.
The reusable offline route analyzer also associates eight of the archived 32
accepted routes with a unique presenter upload and successful new OpenVR Submit
receipt. None of the five sampled rejected routes has that association. This
host-side correlation leaves the actual headset pixels and intermittent
translucent flicker unqualified.

The revised opt-in `-FrameLumaProbe` retains available same-route eye and desktop
readbacks independently of brightness changes. D3D9/D3D9Ex fixtures exercise
exact pending sample identity, saturation and generation retirement. An
accepted route can tag the exact published pair once. The presenter retains
the upload and successful new OpenVR Submit receipts for tagged pairs.
The analyzer joins these receipts by Present, capture, render pose, device
and generation and reports combined coverage. Host tests reject duplicate or
regressing Submit sequences, a second or late `new` receipt for one upload,
and tagged `repeated` receipts. Sparse legacy repeated-only evidence remains
eligible. Historical replay preserves all eight upload/new-Submit associations
among 32 accepted and five rejected routes. Pending, dropped or out-of-budget samples
leave the route incomplete. A fresh affected game interval and physical
observation remain required for attribution.

Head-turn stability with Steam recording off and good current gameplay have
operator acceptance. Recording-associated microskips remain an observation without
an established cause; no additional recording test is requested here.

Resource/luma probes are off in the selected ordinary candidate; retain optional
diagnostic tools and recovery tests for those open boundaries. The existing bounded
reload trace remains separate from resource/luma sampling. A diagnostic prepare
with binding census can qualify new dimensions, but cannot establish performance.
Normal profile selection is not a request to replay the campaign or redo accepted
2804x2860/Ray checks. Original video bytes and installed assets retain their
transactional restoration, with intervening edits preserved separately.

## Independent rendering isolation

Independent eye resolution remains rejected and default-off. The private-bank
attempt failed native queue admission before eye mutation/capture and did not
establish usable gameplay fallback; monitor-only pause is not accepted VR UI.
Do not bypass guards or advance B1 until same-size B0 isolation, usable controls
and menus, restoration and native ownership/retirement are qualified.
Read-only live binding/native descriptor correlation and synthetic GPU rollback
tests establish structure only, not allocation/lifetime, shader constants,
alpha/coverage, shadow contents or submitted OpenVR output retirement.
New sizes require fresh per-eye draw/capture/pose evidence, real additional detail
at unchanged optics, bounded memory/pacing and functional continuity. The accepted
ordinary native 2804x2860 route is separate. Reject stale/foreign generations,
failed restoration, uncontrolled growth or missing effective-size evidence.

## Standalone Neural laboratory

**Disposition — deferred, optional experimental:** the operator judges the
current visual benefit insufficient to justify further development. Preserve the
default-Off request and developer opt-in; ordinary preparation does not stage
its helper/model/config. No Neural quality candidate is requested. The evidence
below records completed work and rejected quality/pacing, not an active work queue.

The separate `tools/neural_host` companion and Win32 D3D11 probes are implemented
and host-tested. Synthetic fixtures cover two-eye byte identity/known edit,
residual preservation of fine source detail/alpha, encoded UNORM and sRGB inputs,
request/pose/device/generation/revision/history validation, repeated-frame rejection,
asynchronous warmup discard, timeout recovery with fresh history, stale responses,
child failure and session restart. Explicit local-model runs complete DirectNR
inference on synthetic pairs with distinct eye outputs and a nonzero RGB edit,
while retaining source pixels and source alpha. No diagnostic mode substitutes
for a missing/failed model in those runs.

Standalone real-model evidence uses a 256px transport stage and inherited 25% scale;
the 64px diagnostic stage caused device removal in an attempted model run. It is
not a qualified model input. Warmup is polled separately from ordinary frame waits;
both warmup and late-frame output are discarded before a fresh history is used.
CPU readbacks and lab deadlines do not qualify render-thread pacing. These tests
do not establish sustained inference, representative-size performance, atlas seam
or binocular quality, real scene/HUD behavior, game integration or headset comfort.
An opted-in D3D9/OpenVR presenter candidate now consumes this path. Host GPU
fixtures additionally check BGRA/BGRX/RGBA, sRGB, aspect preservation, graphics
state restoration, invalid-second-eye pair preservation and candidate dimensions.
A synthetic native-size 2804x2860 presenter probe with aspect-preserving
376x384 transport and inherited 25% model scale delivers repeated current-frame
real-model pairs and exercises the off toggle. This establishes host integration,
not live game application, visual quality or headset comfort. Query/readback and
inference add measured cost; there is no demonstrated FPS benefit.
Ordinary preparation without the developer opt-in keeps Neural off. Physical
qualification must compare menu Neural On/Off at the same scene, inspect both eyes,
near hands/weapons, text/HUD, motion and comfort, and verify native fallback across
pause/loading/dashboard/recenter and off/on. Preserve scoped ordinary stereo
acceptance. Shader/model completion and nonzero RGB edits do not qualify quality.

The first operator candidate produced no visible F8 difference. Collected game
telemetry confirms receipt of On/Off toggles but no applied Neural sample; companion
logs end with zero processed frames. The observed game path stays at
`capture_pending` before model warmup. This rejects functional application for
that candidate, not the model's visual quality. The same-frame proxy readback
that passed idle host fixtures did not complete within its bounded capture window
under game load. This motivated retained matching-frame transport and explicit
actual-state feedback. Increasing an arbitrary timeout does not establish a
correct low-latency pipeline; sustained game GPU latency remains unmeasured.
Native/DLAA/DLSS Quality selection does not enable or tune this Neural path;
Native remains the appropriate unchanged reconstruction setting for its tests.

The corrected candidate retains one private color/proxy/query and value-only
frame/pose/HUD packet through asynchronous capture, model submission and resolve.
Host fixtures exercise readiness spanning more than the rejected 2ms window,
immutable source images, cancel/drain, replacement identities and graphics-state
restoration. Native-size model fixtures complete multiple retained pairs with
their original metadata. The native menu now stores a distinct default-Off Neural
request (graphics v5) and displays actual state and committed-pair count. These
changes are host evidence only; they do not supersede the first live failure.
Physical acceptance must establish actual application and judge the added image
hold/cadence, motion comfort, binocular quality, original-image fallback and
off/on/scene/tracking/settings transitions. A nonzero count alone is insufficient.

The corrected candidate has now been exercised in the headset. Presenter telemetry
confirms committed Neural pairs and companion logs confirm real-model inference;
functional application supersedes the earlier zero-inference result for this
candidate only. The operator reports poor performance, image stutter and no
appreciable improvement in nearby faces or the environment. Quality and pacing
are rejected. Holding the camera stick reduced the perceived stutter. Source
inspection establishes that artificial turn invalidates pending Neural work,
releasing the native-frame hold; this explains the reported direction of the
change without qualifying unrelated turning behavior.

The recorded model input passes through an aspect-preserving proxy and a second
25% model scale. Residual composition preserves the native image but cannot
establish restored fine detail from that low-resolution model input. Counters and
synthetic RGB edits remain functional evidence only. Keep Neural Off for ordinary
play. Before another physical quality candidate, demonstrate useful changes on
representative scene inputs and a presentation design that preserves delivery of
fresh native images without applying an old result to a different frame.

The subsequent human-focused work remains isolated laboratory evidence.
`CoJNeuralImageLab` validates paired RGBA files, explicit scale/settings, source
alpha, missing-runtime failure and diagnostic separation. Real-model runs on
original-asset head previews establish output and offline cost only. Those
previews lack native scene shading/eye material/animation and duplicate mono
inputs; they cannot qualify human or binocular quality. An independent synthetic
supplied-mask crop/patch fixture preserves source texels, alpha and occluded/
outside pixels, and rejects late results while native frame identities continue
to advance. It has no model, NPC detector or live transport. These results do not
reopen the rejected retained-frame candidate or establish a human-only game path.

A later operator-positioned flat game window provides a real near-face source
with native scene lighting. Its manually selected source-density crop has been
processed by the real model at inherited and intensity-matched style settings.
The resulting still images show skin/detail/contrast changes; the operator judges
the benefit insufficient to justify continuation. The window capture is JPEG, includes a
baked crosshair over the face and duplicates mono input for the pair laboratory.
It supplies no native-buffer, moving-character, binocular, visibility-mask,
runtime-integration or game-performance qualification. No new headset candidate
follows from that static comparison alone.

The exact-percentage image laboratory is host-tested for strict range/alias
conflicts, even-rounded model extents and preserved diagnostic identity/alpha.
Real-model static controls at 60% scale and 90% intensity complete alongside
single-variable intensity/scale/preset controls. The operator's later Deus Ex
profile uses runtime Default rather than the previously suggested preset 1;
external descriptive-to-numeric selector mappings remain unverified. These
comparisons retain the same JPEG/mono/static limitations. Whole-eye processing
normalizes the requested ellipse/400px feather to rectangle/zero feather; old
laboratory metadata reported ignored defaults. See the corrected
[profile and crop semantics](../research/COJ_NEURAL_HUMAN_TARGETING.md#operator-profile-and-crop-semantics).
No runtime quality or cadence gate is promoted.

The optional DLSS/Neural track is deferred. Its image lab exposes bounded
one-to-four model passes and reports completed
D3D12 timestamp averages separately from blocking CPU roundtrips. Synthetic
one-to-four-pass pixel/alpha/order fixtures and real-model one/two-pass runs are
host-tested. Static CoJ JPEG crops and reduced flat-frame proxies show changes
and measurable added second-pass cost, without qualifying binocular quality,
native eye-size performance, game integration or fresh-frame cadence. The rejected
retained-frame presenter remains deferred/default Off; no physical gate is promoted.
