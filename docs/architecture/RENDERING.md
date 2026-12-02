# Rendering and compositor contracts

[Architecture](../ARCHITECTURE.md) · [Validation](../VALIDATION.md)

## Exact-build integration

The active renderer uses D3D9Ex shared textures for D3D11/OpenVR transport;
classic D3D9 remains the compatibility reference. The exact observed MANAGED
texture/cube requests translate to DEFAULT|DYNAMIC; WRITEONLY VB/IB requests
translate to DEFAULT while preserving usage, format/FVF and size. This is bounded
compatibility, not generic MANAGED emulation. Successful BeginStateBlock returns
immediately reacquire owned hook slots because the engine can rewrite its vtable.
A periodic watchdog alone cannot protect the next engine call.

The optional hardware-depth and render-resource candidates require queryable
D3D9 device state. Their startup factory policy removes `D3DCREATE_PUREDEVICE` while retaining all
other requested behavior flags through classic creation and the Ex bridge or
fallback. The pre-create callback records requested flags and the post-create
callback receives effective flags. Ordinary factory policy preserves flags.
The same developer probe can retain point-sampled color/packed-depth previews
at the admitted terminal scene copy. Private paired FP16 images share the depth
lease's producer fence and ownership. A 512-pixel maximum axis bounds diagnostic
storage, readback and run-local export. The evidence collector inventories
committed and partial files. A manifest published after both planes supplies
frame/pose/eye/device-generation provenance and never grants temporal admission.

The renderer utility separately offers default-off `capture_color`: a private
full-size FP16 color copy per depth slot. It admits only native FP16 input,
includes both planes in the bounded storage budget, restores native state and
publishes both borrowed handles only after their common producer query completes.
No native color texture is shared. A retained immutable lease covers worker
access to both planes until consumer GPU completion; final producer release
remains on the D3D9 owner thread. Ordinary play keeps this option off; the
explicit `SampledSceneDepth` developer probe enables full-size color and a bounded
worker copy audit. The separate `TemporalSequence` mode retains reduced color,
depth and final-eye previews with the depth carrier, keeping full-size color
disabled. Preview observations cannot enter the full-color worker packet route.
The unchanged 256 MiB capture budget admits this mode at 2804×2860, whereas
the two-slot full-color mode exceeds it. The adapter exports source packets containing the
admitted frame, pose, owner, integrity, native generation and capture-resource
epoch. That epoch is not an input/settings/history authority.

`SceneDepthTransfer` retains one exact matching eye pair on the producer thread.
The worker receives only value metadata, shared handles and separate existing
producer-completion tokens for color and depth. Both copy acceptance and both
GPU retirement proofs are required for delivery; invalidation withdraws delivery
without granting early resource release. Stale completions are consumed once,
and ordering fences reject replay, including relabelled snapshots. Worker bridge
generation uses the monotonic capture-resource epoch so recreated pools retire
opened-resource caches even under an unchanged native device. Unproven teardown
quarantines the retained pair for process lifetime; callers must not recreate a
failed owner to bypass that backpressure. No game-source qualification, temporal
history admission or presenter-thread inference follows from this transport.

`SceneDepthWorker` owns its D3D11 device/context and optional NGX pair session on
one persistent thread. Startup is asynchronous and one outstanding job bounds
backpressure. Producer polling releases native sources after both GPU copies
retire, independently of slower inference on private worker textures. Explicit
shutdown joins outside render/presenter hot paths; unproven copies remain
quarantined. A stopped worker cannot silently restart its authority domain.
Copy-only jobs stop the optional reconstruction session and release upload
masks before source allocation. Returning to reconstruction restarts the helper
on the same worker thread with fresh history; restart failure faults the worker.
Blocking lifecycle work is followed by fresh authority and capture-age checks.
Existing unproven-GPU retirement quarantine remains authoritative.

Capture timestamps originate at scene entry and travel with each eye. Requests
must retain the oldest source time and supply an explicit age bound. Settings,
input and history authority are separate from resource epochs; any change or
unknown available authority revokes delivery. Restoring earlier values does not
restore an old result. Passive OpenVR input-authority reads do not consume
buttons. Worker reports contain only identified diagnostic samples, not image
handles for presentation. Reconstruction requires explicit qualified guide
metadata and per-eye current-color masks. The game audit exports diagnostic
observations and grants no reconstruction admission.
History also resets when native source identity changes or a reconstructed
result is rejected at delivery. The guide rejects reprojected samples outside
the previous clip volume before emitting motion or allowing history.

The developer probe sends matched source packets to the worker in copy-only
mode. Exact center pixels from both private FP16 source planes are compared
against worker color/depth samples, with native scope identity and independent
producer/worker thread IDs. The bounded schedule and preview exports remain
diagnostic. An optional final BGRA8 preview uses the same RT0 surface as the
successful native eye capture and attaches only to its matching frame, pose,
eye and device generation. HDR, packed depth and final color share the
diagnostic lease and its producer completion proof. Pause, tracking, settings
and native owner observations fence the
audit; reset/exit retire the worker before the source adapter. CPU wall-clock
timings are not GPU timestamps or game-performance evidence. Ordinary game
output and the compositor remain native.

The sampled source can export verified per-eye native optics with the
preview. The depth and final-color boundaries independently read the same
renderer's row-vector view-projection. The exact game adapter handles metre
conversion and finite versus infinite far depth. Missing or mismatched
optics remain unqualified diagnostic input.
The completed-eye read retains the active exact eye scope and its positive
scene-camera witness after native renderer-camera restoration; the scene copy
still requires a current renderer-camera match. Final-read validity and exact
depth-optics equality are distinct diagnostic fields. No earlier matrix is
substituted for an unavailable final read.
The startup-only temporal sequence variant uses two bursts of four adjacent
frame attempts under the same eight-frame budget. It exports preview sources
directly and releases their leases after readback. The worker copy audit has
its own startup mode. Pending GPU work can leave gaps in a burst, and the
evidence analyzer requires consecutive completed stereo sources with matching
optics before qualifying that capture.

Ordinary OpenVR runs sample elapsed CPU wall time around complete eye wrappers.
Frame, native owner, device generation, observation epoch and thread bind each
pair. Reset or an incomplete scope prevents mixed samples. Timing is bounded
and summarized at shutdown. The observer excludes capture and submission and
does not measure draw counts or GPU execution.

The native mixer owns listener selection and output. A future center-head
listener must supply pose at an audio-only boundary. Derived camera state
also drives native spatial queries before collection.
See the [camera research](../research/COJ_CAMERA_PATH.md#native-audio-listener-ownership).

Successful texture-allocation census callbacks, per-resource destruction hooks
and periodic address-space scans require the startup resource-probe opt-in.
Ordinary compatibility retains failed-result diagnostics and their address-space
snapshot, while omitting the successful-event formatting, file writes and
diagnostic resource registry. Translation, BeginStateBlock reacquisition and
owned restoration are independent of that choice.

The journaled `code.pak` patches target verified original classes only and retain
native fallback paths. The `Data0.pak` player-mesh partition is similarly hash
pinned. All original archives restore byte-for-byte.
World FX definition creation/release uses null tests rather than signed positive
checks in the exact FXEmitter derivative, preserving LAA heap-pointer bits.
Runtime emitter handles and damage/timer behavior retain native semantics;
[world-fire research](../research/COJ_WORLD_FIRE_DEFINITIONS.md) owns the boundary
and its unproven attribution to the invisible campfire report.
Optional quick/automatic save-preview capture is suppressed at its exact invocation while ordinary save
serialization remains native; see [save thumbnails](../research/COJ_SAVE_THUMBNAIL_PATH.md).
Pause entry also suppresses both optional capture/ForceRender branches of the
exact `TakeScreenshotsOnLevelBreak` helper. Its HUD restoration, input cleanup
and delayed native pause scheduling remain intact. The existing null-background
path releases/hides the pause screenshot rather than loading a missing/stale
image; manual saving removes any stale destination preview without copying the
omitted pause image. Native save serialization remains unchanged. This closes
an observed pause screenshot allocation path in source; physical recovery remains
a separate gate.
Full `vr_test prepare -BodyIkAtStart` defaults to the reversible exact-build LAA
transaction, matching the established gameplay recipe. Explicit
`-LargeAddressAware:$false` retains an intentional original-image diagnostic;
startup-only/non-body preparation keeps its existing default. The executable
SHA-256, backup and restoration contracts stay authoritative. This increases
the available x86 VA range on the host; it does not qualify arbitrary allocation
pressure or general high-address JVM/native behavior.

## Camera and stereo

`Camera -> View/Projection -> full ChromeEngine3 render-view wrapper -> D3D9 target -> presenter -> SteamVR`

The natural camera remains authoritative. Each eye uses a scoped transient
camera/view transaction and restores it afterward. The exact source basis is
right/up/forward/position; no cross-product reconstruction of its first axis.
Reflected/non-rigid bases fail closed. XR data stays in metres; only the CoJ
adapter converts to centimetres.

Both eyes execute full wrapper `0x00030FB0`, including its guard and post-core
work. Core-only `0x00030E00` cannot supply a valid second-eye result. Capture
reads each currently bound color RT0, not a swap-chain backbuffer that may echo
both eyes. Frame identity includes the exact HMD render pose/sequence submitted
through OpenVR explicit-pose submission. See [camera contracts](../research/COJ_CAMERA_PATH.md).

The .3 OpenVR projection correction follows the owning
[projection contract](../research/COJ_CAMERA_PATH.md#openvr-projection-conversion).
Complete-matrix and forward-menu host regressions cover asymmetric vertical
optics and symmetric PS VR2 controls. Community physical feedback confirms the
corrected Beyond gameplay view; a Quest report is positive without a specified
model. These observations do not qualify broad headset/controller support or
menu gaze alignment.

Scene target allocation remains engine-owned. Capture allocates from the current RT0
description, and native-stereo D3D11 eyes preserve that extent through equal-size
copies. OpenVR's cached recommended extent does not resize ChromeEngine targets.
Independent eye resolution must qualify native color/depth/intermediate ownership
before the full render-view passes, retaining desktop/theater and lease/reset
boundaries. [Resolution research](../research/COJ_VR_RENDER_RESOLUTION.md) owns the
source trace, memory constraints and incremental implementation criteria.

An explicit native-resolution trial may instead change the engine video setting
at startup, including menu/theater source dimensions, with byte-exact restoration
through `finish`. It retains ordinary stereo/transport and HMD optics, keeps the
independent bank off, and requires measured native draw/capture/output extents;
configuration or window size alone does not qualify rendering resolution.
The physical workflow additionally accepts explicitly opted-in startup
Auto/pixel-percentage/Manual proposals through the same video transaction.
The development workflow preserves resolution unless explicitly opted in; the
public launcher uses the saved preference, or Auto when none is saved.
Factory-only native caps checks reject
unsupported dimensions before application; unavailable queries preserve selected
size. This experimental route does not qualify Background/Scene recommendation
identity, theater allocations or x86 memory headroom for public releases.
See [profile contracts](../research/COJ_VR_RELEASE_RESOLUTION_PROFILES.md).
The existing launcher owns a separate bounded `resolution.json` preference;
the runtime's cinematic `settings.ini` and its saver stay unchanged. Selection
persists intent only. Installation/PrepareSession resolve and apply it while
closed, with a session video journal layered over the install-time FSAA journal.
Restore the session layer before replacing it or restoring installation originals.
Interrupted metadata publication retains a pending run identity for recovery.
The .3 product default is Auto only for a missing resolution preference; every
explicit saved choice, including Manual and Preserve, survives updates. Auto
uses the helper's recommended per-eye extent, not panel-native pixels. The
operator must start SteamVR before Install/update or PrepareSession for Auto or
percentages. Unavailable helper queries or incompatible caps preserve the selected
game size with a visible explanation, retaining intent for a fresh retry at the
next preparation. Explicit Preserve never queries a headset. This experimental
default does not qualify Background/Scene identity, memory or other headsets.
The exercised PS VR2 reference uses the operator's accepted Manual 2804x2860
preference as its local default. This does not impose that size on new users or
change the meaning of SteamVR-relative profiles.

An experimental startup-only private bank now implements fixed 2560x1440
isolation and 2560x1920 eye rendering with the original 2560x1440 desktop.
The exact adapter borrows registered CTexture payload fields only during the
full wrapper and capture, restores renderer matrices/material sources/cache
values and fog, and never writes native reference counts or queue containers.
Natural queue producer/playback witnesses qualify completed CPU command
consumption; GPU capture/consumer fences remain separate. Two eye histories
are private; other admitted scratch resources are sequential. The transport
prepares shared-only resources before native mutation. Four D3D11 output
textures reserve separate native/theater pairs for process lifetime; retained
ownership does not prove compositor retirement. Failed restoration retains
its preimage and resources, and vetoes Reset/ResetEx until retirement succeeds.
Actual native rendering, image quality and continuity remain physical gates in
[Validation](../VALIDATION.md); host GPU fixtures do not qualify the game or visor.
A startup-only, bounded read-only D3D9 binding probe brackets the exact full eye
wrappers and correlates device/generation/frame/owner identity. Reset/ResetEx
invalidation and conservative offline analysis do not establish allocation
ownership, programmable projections or independent-size admission. Disable the
opt-in probe for performance qualification.

The exact-build [PP target ownership map](../research/COJ_PPFX_TARGET_OWNERSHIP.md)
identifies alias-aware native buffer ownership and additional renderer color,
depth, default-target and viewport caches. Native reconstruction destroys the
old family before allocating; it is not an independent per-eye transaction.
Logical dimensions also drive screen quads, with different rounding from buffer
dimensions. These static contracts constrain a future private bank but do not
admit it without runtime correlation, effect/constant and retirement qualification.

The same default-off diagnostic now copies bounded native PP descriptors and
renderer cache identities through an exact-build game adapter and checked
own-process memory reads. No copied COM identity is called or retained. Begin/end
structural snapshots correlate with D3D9 bindings, preserving alias names and
unknowns without claiming atomic lifetime or independent resource ownership.
Two pair attempts are reserved per gameplay/settings/movie route within the
existing six-pair limit; absent routes remain unobserved.

## Presentation modes

`native_stereo` contains two game eye renders. `flat_theater` projects native
Present content onto a finite-depth head-anchored plane for startup, menus,
loading, scripted in-game movies by default and blocking native UI. Per-eye geometry and asymmetric optics determine
texture extents; identical centered images or fixed padding are insufficient.

A qualified immersive movie can render passive stereo while the bridge retains
a pending release from gameplay. Admission checks the current movie epoch after
cleanup against the captured sample. Camera, body and eye-resource restoration
remain publication prerequisites. Native skip and resumption of gameplay still
require cleanup. A skip edge blocked by pending release is consumed once. Missing
native movie ownership retains theater.

At the explicit 2804x2860 native trial size, positively observed existing global
`MenuMain` frames may carry a 2560x1440 presentation reference, only with verified
`IsActuallyVisible()` and valid native `GetThisID()` identity. The presenter fits
the captured aspect into the reference angular box inside the existing output
textures. D3D11 samples one source SRV texture onto those targets; no full-image
CPU resampling runs on the submission thread. Original capture pixels and native
cursor coordinates remain unchanged. Angular changes never change the allocation
key. Source capture and gameplay remain 2804x2860. Other flat routes keep their
existing layout. Reference/owner changes cancel pending UI pointer claims and
retain the existing release barrier; absent exact menu ownership uses defaults.
The menu compositor owns no output targets or retained output views. Its source
texture is keyed by actual source dimensions/device and retired with the presenter.
A failed menu preparation/draw disables this adjustment for the session and clears
its pointer geometry metadata, preserving the ordinary usable menu presentation.

Game callbacks produce captured frames; the presenter owns compositor cadence,
scene focus, repeat behavior and submission. Immediate flat capture reserves a
mono SYSTEMMEM ring, with both eyes borrowing one producer lease. Consumer
completion permits owner-thread unlock/reuse. Matching same-device Reset retains
the reservation with fresh generation metadata; incompatible replacements defer
until leases release. No persistent DEFAULT resource or duplicate CPU eye image
is retained for this path.

## D3D9 native-stereo transport

`RT0 -> StretchRect shared D3D9Ex DEFAULT ring -> handle/pose/lease mailbox -> D3D11 OpenSharedResource/CopyResource -> owned OpenVR textures`

Three slots hold separate non-MSAA eye textures and a D3D9 event query. One
bounded FLUSH poll can submit commands, but the producer never waits. Ready pairs
publish atomically. A D3D11 completion query retains the producer lease until
both consumer copies complete. Ring exhaustion skips production; replacement or
failure releases leases only when safe. A failed D3D11 completion-query poll
quarantines all pending GPU leases and rejects further copies; those leases remain
held until a separate completion proof; terminal abandonment never grants reuse.
On the same immediate D3D11 context, the bridge queues one fresh EVENT query
after every old copy. Its first GetData allows one submission check; later polls
use DONOTFLUSH without waiting. Only S_OK with completed=true retires the entire
quarantined batch and clears the opened-resource cache for subsequent copies.
A failed recovery query stays quarantined without repeated recreation or lease
release. Bridge destruction abandons unproven leases without setting
consumer_done: the producer still rejects invalidation/reuse of those slots.
Dropping session/COM references alone is not retirement evidence. Safe resource
teardown/recreation after device removal needs its own qualified boundary.
Original failure counters remain nonzero after successful recovery.
If ownership cancels a pair after eye copies but before `EndFrame`, the next
capture reuses only that unfinished, unfenced, unpublished slot. Subsequent
copies on the same D3D9 device follow its earlier commands in order. Pending
producer fences, failed-query quarantine and consumer-owned slots remain
ineligible; a movie/menu transition cannot permanently strand an unfinished slot.
Context/device mismatches and stale/unknown producer epochs reject; source or
consumer replacement defers while old copies remain pending. Rebinding and cache
reopening require retirement first. Rebuild/invalidation defers while a consumer
owns a slot. OpenSharedResource itself does not copy. These are renderer-owned
contracts; they do not establish exact-game device-loss or reset recovery.
If a D3D9 producer event-query poll fails, its pending slot is quarantined from
collection and reuse; other slots can still publish completed frames. A
quarantined producer frame is counted as invalidated once, including when its
resources are later torn down. Producer resource-generation transitions remain
subject to the D3D9 device/reset boundary and need exact-game loss/reset coverage.

This removes native-stereo CPU readback/LockRect/UpdateSubresource; immediate flat
capture remains separate. The classic CPU stereo path is diagnostic compatibility,
not the active performance path. Telemetry separates production, new submissions,
repeats, drops, frame age and query retirement from compositor refresh.
Per-frame producer/consumer lease event logs sample the first eight frames and
each 90th frame; copy ordinals preserve sampled lease-to-fence association,
including retirement during shutdown drain. Aggregate counters remain unsampled.
Up to three completed D3D11 event queries are reused on the same immediate
context. Only a query that proves its own copy completed enters the cache.
Recovery retires its quarantined copies through separate proof and discards
their queries. A consumer device or context change clears the completed cache.
Independent recovery emits begun/completed/failed events with the affected copy
ordinal range and retained failure counts. The final GPU summary and local
performance summary include recovery, identity rejection and transition deferral
counters. A recovered error does not satisfy the normal zero-failure verifier.

The game producer cap follows the HMD display-frequency property. One bounded
cancellation-aware CPU schedule covers stereo and flat modes, rebases at rate/reset/
pause changes and samples latest tracking afterward. Valid HMD timing selects
IMMEDIATE presentation to avoid monitor-vsync double wait; desktop mode remains
native. Failed Create/Reset restores caller parameters and does not commit cadence.
Missing timing retains the last valid cap; late timing can require native Reset.
The cap is not compositor phase lock; WaitGetPoses owns presenter cadence.

The primary D3D9/OpenVR route preserves the game's native desktop pixels at
Present after the stereo/theater capture. A former opt-in black-backbuffer
transaction was retired after the operator reported black screenshots and
desktop flicker and telemetry demonstrated native/black alternation. The
restoration changes only the desktop presentation; game eye captures, SteamVR
submission, pacing, ownership and the original native Present semantics remain
independent. Current-source screenshots and desktop behavior still require a
normal game-session check. The discarded black-surface approach is retained only
in Git history, not an active selectable feature.

The opt-in frame luma probe marks already queued eye samples at each retained
device Present route and marks its desktop sample when that readback queues.
The mark binds the frame or Present sequence, render pose, D3D9 device and
generation to the same Present. Marked samples bypass sparse brightness logging.
The route budget, private readback slots and non-flushing polls still bound the
diagnostic. After logging Present, an accepted pair can transfer that identity
once to the exact published frame. The OpenVR presenter logs its upload and
first successful new Submit even outside the normal log cadence. This value-only
metadata does not authorize presentation. Reset discards pending readbacks and
producer associations.

Refresh-rate policy does not scale native movement or jump by the HMD frequency.
The adapter retains shaped native movement magnitudes, digital jump edges and
elapsed-time smooth yaw. Host fixtures cover 72/80/90/120/144 Hz input/pacing;
they do not replace the original simulation clock/physics or establish real
distance, jump height or wall-clock progression under lower native frame rates.
Per-device optics use OpenVR projection and eye transforms; default bindings
share logical actions while retaining device-specific physical routes. Physical
qualification remains separate for each controller/runtime combination.

Native sprite/flush boundary hooks are optional resource diagnostics, separate
from HUD presentation and text capture. Register their observer only with the
startup `renderResourceProbeEnabled` opt-in, alongside the render-pass observer.
A retained HUD diagnostic callback also checks current diagnostic permission
before forwarding to D3D state queries/logging. Ordinary community sessions
must not install these diagnostic hooks while the resource probe is disabled.
Removing this work does not establish a performance improvement on a headset.

The separate HUD batch collector uses actual natural boundary/depth/owner and
hook-epoch witnesses, with six passes and 64 per-pass state queries/records.
Existing draw ingress supplies pre-call state and the original returned result;
no diagnostic lock or getter reference crosses forwarding. Per-draw permission
is a cached owner read with an independent epoch, not file polling. Native device
generation, continuity, frame/Present/thread and hook identities stay distinct.
Faults, nesting, reset, changed ownership and missing/overflowed closure retain
incomplete metadata. The compiled host fixture covers these metadata boundaries.
The collector observes no pixels and cannot qualify alpha/coverage,
depth contents, resource lifetime, native HUD capture or compositor retirement.

The offline resource analyzer independently correlates complete HUD batch rows
with the four native sprite/flush boundaries and the sampled right-eye exit
RT0. It requires the same pass, device, native generation, continuity epoch,
frame, Present, thread and owners, option zero, and a batch row after the flush
begin marker (the producer can drain before the flush end marker or later).
The `hudBatch.targetCorrelation` report preserves unmatched passes and conflicts
and counts represented draws by sampled RT0 address, extent and format agreement,
different address or descriptor mismatch. This is a sampled metadata comparison;
address agreement does not establish allocation lifetime or pixel coverage.

Periodic native FX-global/emitter walks and duplicate shot/barrel comparisons
also require that resource-probe opt-in. Repeated skeleton element discovery is
restricted to `movementTraceEnabled`; it is not proof of body ownership. These
integration observations are separate from functional bow shot counters,
muzzle/hand verification, exact-build admission, restoration and fault reporting,
which retain their ordinary safety/behavior roles.

## Physical-candidate image quality

An experimental, opt-in D3D11 spatial processor runs once on each fresh ordinary
native-stereo pair, after source upload and before VR reticles/HUD/handheld mesh
composition. It provides contrast-adaptive local sharpening, spatial smoothing
of diagonal stair steps and isolated high-contrast features, and
contrast/saturation/gamma controls. It is not AMD CAS, FXAA,
DLAA/DLSS, temporal reconstruction or supersampling; it retains native eye extent,
pose and generation. Native HUD already baked into captured color cannot be
excluded by this ordering. Theater/menu captures, repeated frames and the
independent-eye private bank bypass it.

The shared graphics owner initializes
`%LOCALAPPDATA%/CoJVR/CallOfJuarez/graphics.ini` once per process, separately from
cinematic `settings.ini` and launcher `resolution.json`. The strict version-5
file requires all eleven keys exactly once (complete seven-key version 1,
eight-key version 2 and ten-key versions 3/4 remain readable); missing, unreadable, oversized or
invalid files initialize processing off and log the reason. Native Options > Game
edits and saves the ten controls, applying the spatial tuple to the next fresh
native pair without restarting. Cancel/highlighting/default staging do not apply
graphics changes. Disabled or enabled-neutral controls are an exact bypass without
processor GPU resources. The optional
[`source example`](../../assets/graphics.ini.example) remains available for manual
startup configuration; external file edits require a game restart. Its proposed
sharpening value is an experiment, not an accepted visual preset. `sharpness` accepts 0..1, `contrast`
0.5..1.5, `saturation` 0..2 and `gamma` 0.5..2; color neutrality is 1, sharpening
neutrality is 0 and `edge_smoothing` is a lowercase boolean.
`reconstruction` is `native`, `dlaa` or `dlss_quality`; it records intent only until
the exact-game temporal source and compositor path are qualified.
`render_scale` selects Auto, 75%, 100%, 125%, 150% or 200% via values 0..5;
`horse_comfort` selects off/mild/strong via values 0..2. A positive mounted-motion
input observation publishes a 150 ms lease; unavailable input, loading, frozen
time or expired lease disables the mask. The compositor dims the periphery of
fresh native pairs before overlays, independently of color-filter enable. It
changes neither horse speed nor camera/FOV.
The mask uses one head-forward angular cone at infinity, projected through each
physical eye's asymmetric FOV and complete eye-to-head rotation. Its reference
radius is the largest such cone inside both physical frusta; eye translation
does not introduce finite-depth disparity. Equal head-space rays receive equal
attenuation even when their texture UVs differ. Missing/invalid optical pairs
reject before GPU allocation or either-eye writes. Scope masking retains
precedence and Off/expired-motion captures retain exact native pixels.
Mild uses clear/full-dimming fractions .42/.78 of that shared tangent radius;
Strong uses .28/.60, retaining .55/.85 maximum dimming. The head-forward centre
and alpha remain unchanged. WARP pixel tests cover asymmetric/canted eye rays,
both strengths, invalid pairs, non-square/actual eye extents and fresh exit.
The previous equal-UV circles had a demonstrated binocular geometry mismatch;
these host checks do not qualify the revised mask's physical appearance.
Comfort and physical visibility of the expanded native editor remain unqualified.

The renderer validates both same-device, distinct, equal-size private BGRA/BGRX
UNORM outputs before writing. Shared/misc-flagged endpoints are rejected because
different COM objects can alias one shared allocation. One reused source scratch texture processes the eyes
sequentially, capped at 128 MiB (32,077,760 bytes at 2804x2860). Private D3D11.1
context state isolates and restores caller bindings. Unsupported devices/formats
or allocation/setup failures disable effects until a deliberate new options
acceptance permits another setup attempt, retaining the native pair. A detected
removed device terminally revokes old/new
submission cadence and stops the presenter through common cleanup. A later CPU
upload cannot revive that consumer; no automatic recovery is claimed. Sampled
telemetry correlates capture/device/generation and reports CPU command-queue
time and scratch allocations, not GPU timing or a performance improvement.
Spatial output quality, headset comfort, sustained pacing and allocation/device
recovery remain physical gates in [Validation](../VALIDATION.md).

An original experimental `cojvr_dlss_client` library and separately built x64
`tools/dlss_host` implement the helper pattern researched in FarCry2VR. The helper
uses official NVIDIA NGX D3D11, the consumer adapter LUID, separate features per
eye and private NT-shared RGBA16F color/output, R32F standard depth, RG16F motion
and R8 current-color bias. A fixed-width versioned pipe protocol validates both
process identities and bounds. Idle waits monitor parent/pipe lifetime without
expiring a healthy paused session; message completion has a bounded deadline.
Failed startup drains pending connection I/O before rolling back the owned child.
The owned hidden helper has kill-on-close lifetime;
it never owns the game or SteamVR. CPU-completed shared fences precede
acknowledgement/output admission; timeout/exit is not GPU completion. Uncertain
client allocations are quarantined rather than recycled. Missing helpers,
runtime, capabilities and incomplete guides reject reconstruction.

Protocol 2 sends NGX into a single private FP16 scratch texture. A compute pass
copies reconstructed pixels into the current eye's shared output and substitutes
bilinear current color where the nearest R8 mask texel is fully marked. The mask
and color sample the same jittered location. The wire offset describes the
rendered image shift in input pixels, with positive X right and positive Y down.
The helper fences NGX and the resolve together before acknowledging the eye.
Both eyes reuse scratch after retirement and keep distinct shared outputs. A
failed completion check requires independent retirement proof or observed
device removal for orderly NGX teardown.

The separate experimental `DepthHistoryMask` pass compares current R32 device Z
with the reprojected previous eye depth entirely on D3D11. It requires adjacent
frame/pose identities, the same device/generation/owner/extent and unchanged
settings, history epoch and input context, plus distinct nonzero capture tokens.
Current and previous jitter map through the unjittered camera transform with
opposite sampling offsets. Explicit previous finite/infinite optics convert
depth to axial metres; a caller-supplied relative tolerance determines agreement.
A bounded zero-to-two-pixel max filter expands current-color exclusions and
rejects out-of-image neighborhoods. Native partial exclusions remain partial.
Both eyes validate before writes; failure withdraws both published masks and
caller pipeline state is restored. Inputs remain immutable through retirement;
the pass does not retain or commit history. Its private R8 storage is four input
pixel planes. Depth agreement cannot identify same-depth or transparent motion, so
native dynamic/material exclusions remain an independent requirement. Explicit
tolerance/halo experiments are not a qualified game preset.

An opt-in `DepthMaskHistory` owner now connects this pass to `PairSession` and
the persistent worker. The active game adapter leaves the option disabled.
First/reset pairs use fully current-color masks. Later pairs use private R32
depth from the last complete stereo reconstruction and value-only optics,
matrix and capture-token metadata. The session prepares masks before inference
and commits depth only after both eye outputs are available. Copies and later
reads remain ordered on the serialized immediate context; no native capture
lease is retained. Any failure/cancellation withdraws publication and mask
history. Policy changes reset both eyes; source settings/epoch/context fences
still apply. Unsupported executors reject enabled masking before evaluation.
Infinite-far masking requires standard or packed device Z; the existing axial
guide conversion has no infinite-projection contract. History and seed masks
add ten input-pixel bytes to the four-plane mask pass, fourteen in total. The
worker accounts for this optional storage in its guide/output allowance;
reset/disablement retires cached mask allocations before new feature/guide
allocation. This is not a bound on whole-process or driver residency. Ordinary
supplied-mask reconstruction and the copy-only native audit retain their defaults.

`runtime/temporal_reconstruction` provides unjittered row-vector reprojection and
history admission/reset policy. `temporal_guides` privately generates paired
depth/camera motion/current-color guides on D3D11, rejects unqualified sources,
restores caller state and exposes no stale guides after rejection. This library
is exercised by host fixtures, not linked into the active presenter. Its source
qualification bit is an adapter obligation, not a depth-content detector.
CoJ still transports presentation color without a qualified sampled geometry-depth,
motion/jitter or temporal-input lease contract. The optional existing resource
probe can now sample 16x16 HDR-alpha values from a currently COM-owned pixel texture
binding only when it matches the exact-build `1B_16` descriptor. The bounded
observer now attempts copying at the matching native draw, while the COM-owned
binding is still present, and reports missing consumers at scope end. Actual
registers are queried across 0..15: material user sampler 10 is a logical name,
while collected consumption used registers 0/2. The earlier fixed-register
observer produced no pixel samples even in the long exercised session.
Samples have bounded copied lifetime and explicit
`temporalAdmitted:false`; they are diagnostic, not depth transport. The
extended observer has live RGB/alpha delivery for three consumers per eye in
stable gameplay windows. Its optional scope-local write-call witnesses count
successful RT0 draw/Clear and typed native StretchRect destination-copy intents, retain
alpha write masks/last-writer shader identity, and expose read failures. Counts
are not proof that fragments modified pixels or that all MRT/copy paths were
covered; live copy rectangles retain partial/full extent explicitly. Borrowed
surface arguments remain scoped to the synchronous hook callback; copied numeric
addresses never authorize COM access. Diagnostic copies are excluded from their
own ledger. Scope-end totals
can expose writes after a sampled consumer. No source qualification follows.
The same frozen copy-producer snapshot now retains up to four distinct vertex
programs from its first 64 draws and the first draw's 256 float constant registers
per program. Program bytes and raw constant bits are immutable copied values;
COM getter references retire in the callback. Omitted draws, read failures and
unavailable constants remain explicit. This is a bounded material-investigation
witness, not per-instance motion, fragment coverage or temporal admission.
The [postprocess ownership findings](../research/COJ_PPFX_TARGET_OWNERSHIP.md#hdr-alpha-depth-candidate)
own material semantics and remaining coverage gates.
Live copy witnesses now separate pre-copy consumer contents from the subsequent
equal-extent FP16 scene copy and stable later samples. The bounded collector
requires that observed complete copy within the current eye scope before
selecting a phase; partial/scaled/self/non-FP16 copies, later observed source
writes, reset and read uncertainty withdraw readiness. This is observational
readiness with explicit coverage limits, not source/eye/depth qualification.
Consumer ordinals remain local and are renumbered after filtering. Copied grids
stay 16x16 and cannot become a full-size temporal-input lease.
The filter's subsequent delivered pairs retain an unresolved split-alpha pattern
despite differing RGB. Bounded upstream RT0 clear/draw, alpha-write-mask and blend
call witnesses now freeze at native copy time; absent/unreadable producers remain
unknown. Their counts do not establish fragment writes, depth or material coverage.
The first blend-enabled alpha draw per bounded producer additionally freezes
effective alpha blend factors/operation and up to4KiB of its owned shader program.
No logged address is revisited. Incomplete/oversize/failed bytecode reads remain
unknown, with one attempt per producer and no new GPU allocations. Offline alpha
algebra/program digests do not qualify material coverage or temporal input.
Camera-only motion reconstruction does not describe independently moving
hands/NPCs/foliage. Actual CoJ capture, scoped jitter, dynamic masks, per-eye
presentation/history commitment and reduced native raster work remain pending.
No saved DLAA/DLSS menu request launches the helper or changes game rendering.
The official SDK/runtime is an ignored, pinned external dependency prepared by
`tools/bootstrap_dlss.ps1`; the x64 helper and NVIDIA binaries are excluded from
normal game staging/releases. Local host experiments do not qualify distribution.
Shared sun shadows also
need independently demonstrated Chrome light/cascade/caster and atlas lifetime
equivalence. Both techniques stay outside the spatial processor.
The [FarCry2VR comparison](../references/VR_PROJECTS.md#selective-follow-up)
describes the transferable diagnostic and transport ideas.
Native video options already expose anisotropic trilinear filtering; its native
mode is not evidence of a forced 16x factor. No sampler override is introduced.

`prepare` preserves the selected game resolution and stages FSAA 0 unless the
operator elects to keep video settings. Original video configuration is journaled
and restored by `finish`. Intervening video edits are retained as verified,
journaled conflict copies before original restoration; conflicts or concurrent
edits that cannot be preserved retain recovery state. Source resolution, eye target extents and runtime optics
retain explicit provenance; no silent supersampling/performance preset replaces
native ownership. Frame-generation experiments remain separate from the active
stereo path. Sustained pacing, recording compatibility, resource loss and broader
campaign behavior retain independent gates.

## Optional Neural rendering

Neural/DirectNR is a deferred optional experiment. Its tested inference path is
retained for explicit developer use, default Off, with no external dependencies
staged by ordinary preparation. The operator finds no worthwhile image benefit;
the live retained-frame presentation remains rejected for cadence/quality.
Core VR work does not depend on resuming this track. The implementation below
records its existing boundary, not an active development or support commitment.

DLSS and Neural feasibility work is deferred in the optional roadmap. The
retained offline image lab can compare one-to-four consecutive NR model passes,
reports effective whole-eye coverage and separates D3D12 timestamp averages
from CPU roundtrips.

The optional `cojvr_neural_lab` library and separate x64 `tools/neural_host`
companion adapt Penumbra DirectNR over a versioned CPU-pixel pair protocol.
Standalone probes and an explicitly opted-in D3D9/OpenVR candidate consume it;
it is not a Super Resolution consumer. Pair identity includes frame/pose/device/generation,
settings revision and history epoch. Pending input remains immutable until
completion; warmup is asynchronous and disposable, and late output is drained
and discarded before fresh history. GPU resources are process-private. The D3D11
fixture composes the proxy residual onto an untouched full-resolution original,
preserving encoded-color semantics and source alpha. See the
[laboratory instructions](../../tools/neural_host/README.md) and
[validation boundary](../validation/RENDERING.md#standalone-neural-laboratory).

The candidate presenter reads `cojvr-neural.ini` once at startup; absent/invalid
configuration keeps Neural unavailable. A separate persisted native Options > Game
Neural Off/On request defaults Off and does not change Super Resolution requests.
The visible status/count reports actual startup, warmup, processing, commits and
fallback, independently of saved intent. Graphics preferences migrate through v5
with legacy files retaining Neural Off. F8 is no longer the operator control.
Only fresh native stereo with valid captured HMD/physical-eye optics and current
tracking/focus is eligible; theater, scopes and the independent bank bypass it.
HMD and eye rotations compose in runtime coordinates and FOV stays in radians.
Recenter, requested artificial turn, metadata gaps and source changes reset history.
Model startup/warmup keeps original stereo. The renderer owns aspect-preserving
proxy capture with nonblocking maps and one retained query per captured pair.
Begin/Poll capture, inference and resolve preserve the original private colors,
pose and value-only HUD metadata until completion or explicit discard; polling
never restarts the work. Pending work holds the already displayed native pair
within the existing 100ms capture-age fence; the native mailbox can drop newer
same-context packets, releasing their producer leases. A different generation,
mode, scope, input context or settings revision cancels publication. A completed
residual commits only to that same displayed frame, after which comfort/overlays
are recomposed once using its own metadata; no native source copy, haptic event
or frame-upload event repeats. No D3D9 lease or borrowed source pointer is retained.
Warmup output remains disposable and does not hold native presentation.
Cancellation drains GPU work before private images/queries are reused. A late
response is never painted onto a newer capture; repeated failures disable
processing until an explicit Off/On retry. Device removal revokes submission rather than admitting a
partial pair. Neural runs before native comfort/scope and mod HUD composition;
game HUD already baked into source color remains part of the experiment.
This retained-frame candidate is physically rejected for image cadence and
perceived quality. Artificial turn cancels its pending work and releases the
hold, so stick-dependent smoothness is not evidence of successful Neural pacing.
The current code documents an experimental implementation, not an accepted
presentation contract. A replacement must preserve fresh native delivery and
exact source/result identity together; an old residual cannot be attached to a
new frame merely to remove the hold.
Preparation journals/restores the UTF-16 developer configuration and records
external helper/model/forwarder hashes per run. They are not public package assets.

The separate `CoJNeuralImageLab` executable consumes supplied RGBA crop pairs
offline with explicit model scale and effective settings. It has no presenter or
game hooks. Human/head selection belongs in the exact-game adapter; visible-pixel
masks, native-density crop transport and same-source completion remain independent
requirements. See [human targeting](../research/COJ_NEURAL_HUMAN_TARGETING.md) for the
shipped NPC query evidence and unresolved visibility boundary. A model's automatic
skin control does not provide that game-owned mask or eliminate full-scene cost.
