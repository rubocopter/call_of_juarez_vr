# Validation

## Current state

Snapshot reviewed against current source and collected evidence on 27 November
2026. The table distinguishes earlier exercised behavior from unexercised
changes in the current checkout.

Validation states remain distinct:
`planned → implemented → host-tested → live-tested → headset-validated → supported`.
The exercised PS VR2 run confirms the sharper native 2804×2860 presentation and
substantially improved tree visibility during turns. Exact test totals, run/build IDs,
videos and deployed hashes belong under ignored `work/`, not this durable state.
Publication and a staged manifest do not establish headset or campaign support.

| Boundary | Current durable verdict |
| --- | --- |
| Core VR already exercised | Native stereo/head tracking, recenter/body following, ordinary menus/HUD/effects, secret-scroll pickup, Gatling, correct duel posture, basic bow firing with one arrow, functional manual reload and cinematic recovery retain their scoped operator acceptance. The detailed limits below still apply. |
| Campaign progression and recovery | The operator confirms chapter transitions, checkpoints, recovery after death and secret scrolls work in the exercised campaign. End-to-end campaign acceptance remains pending. |
| Subtitles | Immersive Hunt01 `E09_D01` and the readable `E09_D03` control now have captured native/composed crops from accepted stereo pairs. Each sampled native crop has no visible caption, and composition adds one panel per eye at matching height and size. The affected scene's binocular fusion remains unresolved. The imagery does not support suppressing a duplicate native subtitle. |
| Movie presentation and skip | The operator reports an exterior view of Billy in Hunt01's opening immersive scene. The correlated movie sample carries almost a metre of displacement from the older gameplay tracking reference into the authored camera. Current source acquires a movie-local positional reference and host-tests entry and owner/recenter transitions. That correction awaits headset validation. Native skip and remaining theater transitions retain separate gates. |
| Reload contact and guides | The operator reports improved loading with the 18 cm zone and confirms manual reload in the latest PS VR2 session. The collected Schofield clip transfer added three loaded rounds and debited three from reserve. The exercised Winchester retains its earlier functional acceptance. Deferred Square presses during the base Schofield shot tail have bounded live evidence through manual opening and transfer. Precise cartridge-to-mouth contact and broader interruption recovery remain pending. |
| Left hand and grip | The operator reports aligned hands in the latest PS VR2 session. Earlier intermittent free-left index posture and grip intersections remain separate from that scoped verdict. Native-completion cleanup recovery is host-tested for a verified idle rifle. The Quest free-left tilt remains a separate open observation. |
| Monitor output and flicker | The operator reported no flicker during ordinary play in the 10 November 2026 native 2804×2860 diagnostic session. The bounded eye and desktop pixel samples met no bright-jump threshold. Sampled rejected submission callbacks still occurred after both eye captures completed. The earlier report of desktop silhouettes and visor flicker remains unattributed. Earlier capture-pressure failures could skip right-eye replay and invoke a natural-camera fallback. The old blackout transaction remains retired. |
| New exact reload profiles | Sixteen exact firearm profiles are runtime-integrated and host-tested. Henry is a pinned right-owned 12-round Winchester alias. Latest correlated transfers include Winchester and base Schofield; neither establishes all models, contact, playback or interruption recovery. |
| Schofield unload and chamber guide | The finished tilt-back run records 13 intact transfers to reserve, 10 capacity refusals and eight gesture closes with native phase 3 and unchanged ammunition, across both hands. That run did not record a wrist-close request with two revolvers equipped. The operator confirms visible loaded and empty positions in the exercised model. Host regressions cover shorter wrist strokes, rebounding motion, interrupted cadence, capacity refusal and retained Square exit. Paired-revolver wrist closure is now host-tested for either selected hand before and after ejection, with independent loaded/empty trigger and companion-fire recovery; native close and ammunition conservation with two revolvers still need visor evidence. The A/B variants have host coverage under the same exact-class transaction. |
| Winchester receiver | The operator accepts the ordinary rifle's manual loading. Correlated native readback confirms successive side-port transfers with matching reserve debits, intermediate re-entry to wait and native closure on filling. The lever gesture was retired. The Square route and fresh shot after early closure have host coverage. Support regrip, scoped Winchester and exact visual fit remain open. |
| Schofield motion in visor | The operator accepts single-Schofield chest loading. A finished dual run records five chest bundle transfers across both hands with the companion's ammunition unchanged. The operator reported a visually empty open cylinder after transfer and native reload with a solo revolver. The native dispatches occurred in alternate-fire idle. The paired wrist-close guard has been corrected after that run and awaits a new headset check. The corrected fallback and per-hand display, dual tilt and spent-case cycle are new host candidates. Verify their playback, click audibility and A/B presentation in visor. |
| Bible and dynamite motion | Ray's Bible now has an exact-owner controller-mounted hand/book candidate. The optional right-hand dynamite backswing-to-throw path retains the native trigger, fuse and owner guards. Both have source and host verification; tracked mount fit, deliberate throw, release, trajectory, and interruptions await a physical run. |
| Player ZIP and Winchester reload after firing | An interactive Steam installation on the development PC exercised the public configuration. Three base-Schofield bundle transfers matched reserve debits. The public configuration omits Schofield motion and the receiver/lever option, so the reported absence of Schofield gestures and chamber displays does not exercise those features. In the same run, three ordinary Winchester presses at 9 or 10 rounds fell through to native reload during the observed shot tail. The exact right-owned Winchester now reuses deferred manual opening in host tests. Verify that path in visor. Fractal and the campaign remain separate gates. |
| Pacing of the reload candidate | The operator reports poor pacing while another task ran on the development PC. Telemetry shows repeated submissions and timing outliers with the gameplay shared transport active. Core telemetry checks passed. This run establishes the exercised reload transactions and leaves representative pacing and the source of the stalls unresolved. |
| Duel and bow instruction | The operator confirms the bow and guide work on foot and confirms mounted shooting with the exact native alternate-fire route. The collected run records mounted ready-state shot requests. Mounted movement interruptions and broader weapon, guide and duel-coach coverage remain unqualified. |
| Horse and scoped aiming | The operator confirms substantially improved mounted control after the shallow-reverse correction. Default Walk and optional R1 acceleration retain scoped comfort acceptance. Wider terrain, deliberate reverse and scoped reticle-versus-impact retain their separate limits. |
| Vegetation clarity and visibility | The operator reports markedly less aliasing and attributes the main clarity gain to native 2804×2860. Most tree popping during turns improved in the combined candidate with full camera restoration. The later paired-shader session confirms some far trees still appear and disappear with head turns. The sampled draws do not identify the affected instances. Distant shadow transitions remain open. The Hunt01 material parse warning disappeared with the local `Grass08` override. The texture pack and spatial filter were present in the same run, so their individual visual effects remain unisolated. |
| Mountain rock appearance | The operator reported unusual rock textures while climbing in the paired-shader session. The sampled HDR draws carry no affected material or asset identity. The symptom and its cause remain unisolated. |
| Community Quest 3 report | The tester identifies package `v0.1.0-prealpha.7` with Virtual Desktop and a VDXR selection. They report working roomscale, tracked weapons and manual reload and confirm pause with right stick up + click. Follow-up screenshots show upward tilt on the free left hand with the right pistol aligned, and a holster tutorial near the view edge. The active runtime bridge and behavior of the newer reading panel on Quest remain unconfirmed. |
| Pause after zoom and reading panels | The operator again confirms responsive pause after zoom on PS VR2. The collected log confirms native Escape dispatch from stereo gameplay. Earlier stable/readable menus and notices retain their scoped headset acceptance. Reading panels retain a captured world anchor and fit both eyes, and main-menu reference changes acquire an anchor at committed upload. Broader save/back/recovery paths and the separate Quest reading report remain open. |
| Persistent reconstruction worker | At 2560×1440, matching live source bursts support offline NGX history reuse. The 2804×2860 temporal run rejected initialization because two full-size color/depth slots exceeded the capture budget. The corrected preview-only temporal mode now has GPU coverage at that native extent under the same budget. Fresh game-source capture, continuous reconstruction and compositor delivery remain unqualified. |
| Native HDR producer ownership | Bounded live diagnostic evidence at 2804×2860 correlates ten stereo pairs with the producer and `1B_16` texture allocations, a successful initialization `ColorFill` before the first observed consumer, and same-device, same-generation copy/use receipts. Native material coverage, source admission and headset reconstruction remain open. |
| Head audio and render work | Collected transport passed and bounded per-eye wrapper timing has live samples for gameplay, settings and movies. The prior audio candidate recorded zero listener updates. Offline inspection found a native spatial consumer of the derived camera fields before listener collection. The candidate is retired and its startup switch is rejected. Listener-only interception remains a research gate. Render timing measures CPU wall time. GPU cost and culling savings remain unmeasured. |
| Player package on a separate Windows PC | The package's recorded proxy identity matches the installation and run records. Retained telemetry shows native stereo at 2804×2860, normal shutdown and occasional capture-ring saturation. The report retains the final 4 MiB of the log, so canonical verification requires the full run interval. Reload gestures, image quality and sustained pacing remain unqualified by this report. |

## Maintenance audit acceptance

| Audit finding | Current evidence and remaining gate |
| --- | --- |
| INST-01 — concurrent Video.scr ownership | Host-tested exclusive ownership, shared-target exclusion in both install orders, distinct targets, lock contention and alias rejection. |
| INST-02 — interrupted installation recovery | Host-tested isolated exact-game recovery, injected deployment failures and refusal to continue when restoration evidence is damaged or ambiguous. |
| INST-03 — preferences across rollback | Host-tested update and retry, explicit reload overrides, retained choices and resolution preferences, and restoration of original bytes. |
| DIA-01/02 — diagnostic reports | Host-tested bounded attachments, unreadable/truncated inputs, private-path redaction and explicit ZIP failure reporting. Recorded launcher and installed identities are separate. |
| DIST-01 — package identity | Host-tested portable build identity and artifact consistency checks, legacy compatibility, status/report identity and updated player instructions. |
| DIST-02 — OpenVR provenance | Host-tested actual public Release/Win32 OpenVR-only build recipe, cache mismatch rejection and portable package verification. |
| VR-01 — stereo geometry | Host-tested Focus-aware verifier and camera telemetry. The historical canonical baseline rejection remains open pending fresh physical evidence. |
| VR-02/03 — runtime close and relaunch | Lifecycle policy and native shutdown fixtures have host coverage. Actual SteamVR Quit, resource retirement and fresh-process relaunch remain pending. |
| GP-01 — scoped reticle/impact | Prior discrepancy remains rejected. A correlated observation of the optical ray and native shot/impact is still required; no speculative correction has been accepted. |

The audit's host gates do not advance the physical validation ladder. Batch
the remaining audit checks with the consolidated candidate using the checklist
below; no new headset evidence has been collected during this offline pass.

## Current host-tested changes awaiting physical checks

- **Skip refusal:** retained camera-only stereo requires a positively unchanged
  admissible Movie/sequence epoch. A native key call, including a throwing call,
  may change camera/fade and always retires the old image. Native permission,
  hint/loading/death/mission blockers remain authoritative; no forced end callback.
- **Reload target:** a receipt from the current insertion gesture supplies the
  marker's centre, readiness, owner, pose/time and capture identity. Cyan
  locates the provisional target; green reflects release readiness. Neither ring
  size nor color proves a free chamber, caliber, opening clearance or native index.
  Bounded measured-mouth observers remain research rather than production HUD.
- **Reload animation continuity:** a fresh armed trigger closed a base
  Schofield during native opening in the exercised session. The host-tested
  correction consumes trigger presses during opening and cartridge replay
  through release. Square remains an explicit close. Three native dispatches
  from the Schofield attack-body tuple motivate a bounded same-owner deferral
  to normal idle, now host-tested. Alternate-mode and occupied-support
  fallback retain their native route. The fix awaits headset verification.
- **Measured reload geometry:** the trace requests a same-frame render sample
  for carried rounds and missed releases on both Winchester and both Remington
  models. For an indexed miss it retains the pre-release index for observation.
  The receiver option exposes its exact pre-transfer geometry. Qualified live
  pairs and the relationship between Remington ammo indices and rims are pending.
- **Desktop output trace:** the opt-in Present route can report which producer
  check rejected a captured stereo pair. The reason is tied to the same route
  identity as the native wrapper and capture results. Live use during flat
  theater exit and the cause of the visor symptom remain pending.
- **Equipment and support guides:** pistol, long-gun and bow holsters have
  distinct low-coverage markers at the existing ergonomic zones. Availability
  follows the physical grip release barrier. The L1 fore-end bracket retains
  the measured acquisition point. Host projection and binocular pixels pass;
  readability, fit and behavior through interruption await headset evidence.
- **Finger recovery:** only positively observed terminal probe status4 plus
  repeated complete idle-rifle owner/state proof admits the retained-cleanup
  exception. Opening/waiting/closing, unavailable reads, attack, replacement and
  restoration faults remain excluded. Physical active-load shape remains open.
- **Coaching:** duel text respects native hints/interactions/countdown and current
  bindings. Its own owner/deadline retires retained text, including repeated
  frames. Only the exact pinned EN paused resource is adapted; unknown bodies
  retain native text. Bow guidance follows the owned same-frame native nock and
  disappears on cancellation/release; native shot/ammunition rules are unchanged.
- **Temporal source candidate:** final native color, paired sampled hardware
  depth and exact per-eye optics are correlated under source/pose/generation
  identity. Host tests cover history resets, invalid prior depth, and an
  optional two-by-four adjacent frame attempt schedule. Collected evidence now
  contains adjacent stereo sources and valid depth optics, but final-color
  optics equality was not established. The completed-eye observer correction
  distinguishes native renderer-camera restoration from an unavailable or
  changed final read; its fresh source correlation remains pending. This is
  a bounded diagnostic, not a game-integrated DLSS/DLAA mode.

The [pending checklist](#pending-headset-checks) owns the next physical checks;
[Roadmap](ROADMAP.md#development-backlog) owns remaining implementation.

## Detailed acceptance boundaries

The opt-in vertex-program diagnostic has bounded live delivery at 2804×2860.
Both eyes delivered complete selected program and constant readbacks tied to
the native FP16 scene copy. Captured bytecode and registers identify skinning,
wind deformation and animated sky UVs within the observed draws. The first
four distinct programs and first 64 draws per producer leave most draws outside
the witness. Actor and fragment ownership, dynamic masks, previous poses and
sustained diagnostic cost remain open. The operator's no-flicker observation
applies to ordinary play during this session. That session's legacy full
profile lacked the arm recovery witness after a recorded Create recenter.

Earlier dated observations below retain their original scope. The current
snapshot above and pending checklist distinguish later failures and untested
revisions; historical acceptance is not a blanket verdict on current source.

Neural/DirectNR is now deferred at the operator's request. Real inference and
game-pair application are demonstrated, but live quality/cadence are rejected;
the later face comparisons provide no appreciable benefit justifying further
work. It remains optional, experimental and default Off. This decision establishes
no new acceptance for core VR. Detailed limits remain under
[Neural laboratory](#standalone-neural-laboratory).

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
  physical qualification. See [exact reload research](research/COJ_RELOAD_OWNERSHIP.md).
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
Detailed feature states and pending gestures are the tables below; priorities
belong to [Roadmap](ROADMAP.md). Per-run chronology and hashes belong under
ignored `work/`, with older versioned text also retained by Git history.

States: `planned` -> `implemented` -> `host-tested` -> `live-tested` -> `headset-validated` -> `supported`.
The prealpha package line includes host candidates and scoped exercised behavior;
publication does not promote unresolved physical gates. Archived
`v0.1.0-prealpha.5` artifacts and their historical verdicts are unchanged.
Every subsequent physical candidate needs its own combined Release build/CTest
and evidence; interpretation/JVM checks do not substitute for an actual run.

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
[profile and crop semantics](research/COJ_NEURAL_HUMAN_TARGETING.md#operator-profile-and-crop-semantics).
No runtime quality or cadence gate is promoted.

The optional DLSS/Neural track is deferred. Its image lab exposes bounded
one-to-four model passes and reports completed
D3D12 timestamp averages separately from blocking CPU roundtrips. Synthetic
one-to-four-pass pixel/alpha/order fixtures and real-model one/two-pass runs are
host-tested. Static CoJ JPEG crops and reduced flat-frame proxies show changes
and measurable added second-pass cost, without qualifying binocular quality,
native eye-size performance, game integration or fresh-frame cadence. The rejected
retained-frame presenter remains deferred/default Off; no physical gate is promoted.

## Public prerelease policy

No whole-campaign or other-headset support is established. Community projection/startup/gameplay feedback is scoped observation. Pico/Virtual Desktop stutters and reported crashes remain unresolved; diagnostic opt-in corrections establish no measured pacing gain. Real OneDrive synchronization, general high-address compatibility, device loss and allocation pressure remain unqualified. Preserve exact-build rejection and transactional restoration. Recommend save backups; users start and close the game and SteamVR manually.

## Current feature state

| Boundary | Confirmed state | Remaining limits |
| --- | --- | --- |
| Current reload-target guide | Implemented/host-tested receipt from the same current gesture centre/readiness across all sixteen profiles, including Schofield. The conflicting mechanical-mouth locators are withdrawn. | Revised guide position/readiness/visibility await headset validation. Acceptance remains grip-centred; this does not fix physical mouth contact or fit. |
| Duel instruction | Optional contextual EN/ES coach and exact paused EN overview are implemented/host-tested, with native-text priority, bindings and separate owner/deadline. | Timing/readability and native hint coexistence await headset evidence; unknown paused resources/localizations keep their original bodies. Native duel mechanics are not replaced. |
| Native D3D9 stereo and head tracking | Headset-validated native per-eye rendering, 6DOF, recenter and room-scale movement in exercised scenes. Repeated Manual 2804x2860 clarity/stereo and no perceptible performance problems are operator-accepted on PS VR2, with prior actual raster/capture/output evidence. | Broad loading/device transitions, quantified sustained pacing and other headsets. |
| Cinematic stereo recovery | Headset-validated by declared operator physical evidence: recovery after Hope, multiple exercised cinematics, entry/exit, hot theater/immersive switching including mid-sequence, different weapons, headset recenter and continued gameplay. Earlier exercised cinematics skipped successfully; later button-triggered flicker/non-skip remains unresolved. | Some movies still present in theater despite Immersive selected; immersive presentation consistency remains rejected. The finished run contains both stale-stereo theater fallbacks while immersive movie ownership was active and a native-blocking movie frame without immersive admission; neither proves which fallback the operator saw. Source now classifies fallback entry by observed owner, native blocker, UI release barrier, settings capture or stale stereo, including selected cinematic mode and owner epoch in the entry log; this is host-tested instrumentation only and needs a later real movie observation. Broader comfort, timing and tracking loss remain separate limits. No dedicated repeat of accepted stereo recovery is needed; the failing skip/flash scene and new refusal correction remain pending. |
| Locomotion | Exercised native analog movement, jump parity, physical crouch and earlier snap turning accepted. The operator confirms careful-movement corrections, default smooth turn and continuous HMD body follow without the former cone in the exercised PS VR2 setup. Native option usability is accepted where exercised. | The drift report concerns the older published package; the current continuous-follow correction is accepted in scope. Other headsets/controllers, prolonged comfort and mounted/campaign contexts remain open. Physical-walk/turn leg animation is planned. Specific mode/held-input recovery is not separately qualified by selector usability. |
| Combined L3 and physical crouch | Host tests reproduce overlapping camera descents with the previous policy. The revised path preserves the greater of the two, including trackable descent before the physical Duck threshold, both input orders, rising while L3 remains engaged and controller release during native recovery. | In visor, toggle L3 on while standing, crouch physically and straighten, then toggle L3 off. Check eye height and controller alignment during each transition. |
| Body and hands | Independent tracked native hands/weapons with original torso/legs accepted in exercised contexts; head and connected arms hidden. An earlier free-left-finger correction had scoped acceptance; later recurrent poses reject general stability. The attached bimanual rifle path now forwards left finger data and host-tests a native/retained-owner gate for the pre-commit hand phase, including finger retarget and restorative rollback. | Latest extended session rejects stability of the free LEFT hand with long guns: the index intermittently freezes pointing upward, sometimes recovering. The current host fixes cover pre-commit support input, inactive desired pointers and terminal reload-cleanup ownership, with **no new headset acceptance**; native firing/alternate/reload and unknown owners still reject retarget. Sampled prior VR/native transitions did not prove all remaining pose causes. Connected-arm IK is diagnostic. |
| Weapons and whip | Right-hand pistol firing, muzzle/impact effects, water and destructible bottles accepted. Exercised whip use and approximate reticle alignment accepted. Dual reticles and Clyde draw/raise/fire have scoped operator confirmation. Duel pitch gates the physical gesture; the right stick retains native lateral aim. | Broader weapons/duels, exact ballistic agreement, whip reach/climbing and special optics. Current manual-option source integrates additional long-gun/indexed/clip candidates; physical playback remains unqualified. |
| Billy whip native observation (post-.5 source) | Implemented/host-tested passive `native_whip` telemetry after paired-eye and tracked-hand restoration. The exact owned active whip supplies separate native aim permissions/trace and actual clutch/hanging/rope-part/anchor state. JNI fixtures reject foreign or stowed weapons, stale or malformed aim, and read faults. | Same-run physical correlation of native collision, VR ray, clutch, drag in both directions and release remains pending. Trace pairing is explicitly unverified; no clutch-eligibility or attached stereo cue is admitted. |
| Indexed reload groundwork (post-.5 source) | Implemented/host-tested for exact Remington/SawOff/Derringer/Lemant two-index observation, native object/owner/hand stability, typed reserves counted once, JNI failure/null/cleanup and LAA-safe identities. A separate pure classifier checks a retained synchronous pair. Inventoried finished-evidence analysis now retains raw indexed observations and rejects malformed claims, invalid counts/pools and repeated numeric-owner clocks; sparse samples cannot qualify a transfer. | Current manual-option source separately integrates selected-index unit transactions/gesture dispatch. Passive observers grant no write authority; per-model phase/HUD, shell/port, animation and physical recovery remain unqualified. |
| Physical bow | The operator confirms drawing, firing and the native-nock guide on foot and firing while mounted. The mounted trace records the ready native gate and attack requests. The guide uses the current measured nock with owner/pose guards. | Mounted movement interruptions, arrow mesh/string agreement, concentration optics and guide occlusion remain open. |
| Physical duel posture | Correct hand-at-hip draw/raise and rejection of exercised incorrect/cheating positions have operator acceptance: actions were permitted only in the correct position. | Native early-draw timing, retry/recenter and ownership recovery remain separate where not exercised. Measured holster contact is not implemented. |
| Basic virtual holsters | Operator accepts exercised equip/stow gestures and the colored assistance after the zone-press consumption correction. Enabling/disabling the assistance works correctly in the exercised native options flow. | Earlier occasional kicks remain rejected history; broader conflicting/held-input and interruption recovery are unqualified. No attached weapon mesh or measured native socket contact; disabled during duels and mounted play. |
| Ammunition pickup assistance (post-.5 source) | Implemented/host-tested under the same default-off weapon-guide preference. Uses the real manual gesture source/threshold, fresh release, supervised native waiting and positive reserve; distinct cartridge icon replaces holster rings during the manual session. Real D3D11 host fixtures cover distinct binocular pixels, current-owner admission, disabled preference, invalid geometry and resource reset. | No live/headset acceptance of marker placement, readability or color semantics. Adds no physical pouch, ammunition permission, native transfer or manual rifle loading. Include it with the existing revolver contact/recovery check, without a dedicated run. |
| Binding-aware hints and reload coaching (post-.5 source) | Implemented/host-tested for bounded Unicode, semantic fallback, origin/cache invalidation, copied HUD translation, coaching and queued-text admission. Headless D3D11 tests also retire repeated-frame text after rebinding/owner loss/disabled guides/expiry, preserving subtitles and overlapping HUD. They cover reverse restoration, device/context/target mismatch, fresh-frame discard and BGRA/BGRX/RGBA UNORM/SRGB targets. Optional instructions follow actual support-hand/session state and yield to native hint/interaction text. | No live origin/rebinding, non-Sense presentation, resource-pressure, readability or contextual coaching acceptance. No arbitrary PC rebind/chord inference or graphical glyph replacement. Include one naturally encountered hint and pickup/carry/release sequence with assistance on/off in the existing combined session; preserve subtitles, current owner, expiry and release barriers. No extra run is required. |
| Two-hand rifles | **Remington bimanual grip is headset-validated in the exercised PS VR2 context:** the operator confirms it now works after the mesh-contact correction. Earlier free-L2 suppression is also accepted in its exercised context. Exact Winchester/Remington/SawOff transactions have host coverage for paired hands, muzzle/ray verification, replacement rejection, restoration and input guards. Scoped Winchester grip/discharge and large scope visibility retain acceptance. **Ordinary Winchester R2 firing is physically accepted.** The latest session notices longer Winchester/other long-gun presentation. | Reload mechanics work in exercised play, but visible cartridge insertion remains offset from the real loading opening; exact on-screen alignment is rejected. Finished-run offline evidence includes accepted native unit readbacks but does not prove accurate visible contact or model-wide recovery. Scoped zoom reticle vs impact remains rejected; other fingers, cycles and interruption recovery remain unqualified. |
| Mirrored rifle trigger routing (post-.5 source) | Implemented/host-tested: a sole exact Winchester/Remington/SawOff in either native hand consumes the empty hand's trigger. Both release claims are independent; unavailable input, repeated poses and changed equipment cannot release a consumed hold. JNI fault and post-classification owner-replacement fixtures reject stale verdicts. After failed parent/child restoration, verified cleanup permits ordinary-fire recovery through available release while tracked writes remain quarantined. | Earlier Remington free-L2 acceptance does not qualify the new free-R2 route with a left-owned SawOff. Confirm that case only when naturally available; no new bimanual or manual-reload whitelist is admitted. Unknown ownership withholds both ordinary triggers until available release. |
| Physical melee | The current knuckle-contact route is headset-validated in an exercised fight: the operator reports defeating three enemies with Hands, and says the combat felt much more responsive. | Scoped to that fight and configuration; left/right parity, broader enemy/campaign contexts, and tracking/menu/recenter recovery remain unqualified. |
| Menus and Sense controls | Automatic hand pointer, same-hand trigger selection, Cross/Circle, pause, confirmation dialogs and mouse coexistence accepted. Wheel selection/haptics, on-foot crouch, ordinary Focus and Create tap/hold accepted where exercised. The operator again reports Ray's Bible works in the latest PS VR2 trial, consistent with its scoped selection/use acceptance. On-foot kick retains scoped headset acceptance. | Dashboard/loading/held-input recovery, mounted routing, campaign permission changes and unavailable mechanics. |
| Native VR options | Operator reports native options work well, including enabling/disabling the holster assistance in exercised play. Shared preferences and cinematic/turning selectors retain scoped physical usability acceptance. Native Options > Game includes a host-tested Manual Reload selector, distinct from the public installer's capability switch. | Unreported restart persistence, OK/Cancel/Defaults variants, the reload selector's whole-control layout and live switching with held inputs remain open. |
| Public installer and diagnostic report | The operator completed public .6 install/prepare and saved a local support ZIP. Manifest identifies the exact known game/build, selected manual reload On, and the retained run log closes normally without compositor copy/open/submit errors. A separate candidate WinForms GUI wraps six verified actions, saved resolution profiles and advanced reload selection; encoded argument handling and launcher/release fixtures passed host tests. Steam AppID 3020 discovery checks cover additional libraries, manifest-defined install folders, ambiguity, deduplication and incomplete paths. The Western GDI+ header is implemented and included in .7. Exact Steam/GOG isolated integration covers installation, updates, saved resolution/reload preferences, fresh sessions, uninstall and injected-failure restoration. Clean-source release packaging retains its independent inventory/hash and dependency gates. | The operator found the numbered interface difficult and saw the initial GUI as visually acceptable and easier to navigate. The revised install selection/rescan UI, DPI/layout inspection, full interactive flow remain unverified; script/ZIP checks are not a user-flow test. The GUI does not implement native Options > Game Manual Reload On/Off. The operator's support ZIP is noncanonical (`headsetAcceptance=not_evaluated`); physical observations above remain separately scoped. |
| Secret-scroll chests | Conditional preservation of the same still-active native render level is implemented/host-tested for the reported null-level crash. Latest operator session successfully collected hidden scrolls from chests and continued play without reported issue: scoped physical pickup acceptance. | Original callback cause and unexercised failure/recovery paths are unobserved; no repeat chest trip is required. |
| Mounted Gatling | Scoped operator acceptance of grab/fire and right-stick X/Y progression in one section. | Aiming precision, reticle/impact agreement, exit, cancellation and retry recovery remain unqualified. |
| Mounted play and mod-added DLC | The exercised session confirms mounting, improved default Walk with optional R1 acceleration, substantially better control after the shallow-reverse filter and working mounted bow fire. | The report does not qualify deliberate reverse, mounted free-look or broader aim, DLC and interruption recovery. |
| HUD and subtitles | Encountered native health/ammo text, compass, equipment wheel, essential text and subtitles accepted. Latest session reports correct appearance/disappearance of subtitles, working continuation screens, coherent HUD/effects, no perceived flashes and apparently smooth visor presentation. Independent mission countdown, encountered objective/journal notices and corrected green direction/red damage marks have scoped acceptance. | Subjective fluidity is not a measured FPS or pacing guarantee. New Western wheel styling, wrist health styling, concentration glyphs and horse meters are host-tested only; unreported movie/special HUD contexts and complete graphical HUD capture remain open. |
| Interaction | Pickup/carry/put-down and drawers accepted through the previous HMD reference. | Latest left-Sense L1 ray and held-only cyan reference are host-tested, awaiting physical acceptance. The permanent HMD ring was rejected for comfort. |
| Persistent manual reload | Revolver unit loading and ordinary Winchester receiver transfers retain scoped headset acceptance. Subsequent native readbacks confirm selected Schofield dual-hand chest transfers without companion debits. The latest paired-hand wrist-close and case/ejection changes have host coverage only. | Check dual native close and case presentation, exact contact, scoped and post-shot Winchester replay, preference transitions, and broader model/interruption recovery. |
| Cartridge visual and pinch | Textured CC0 .357 visibility has scoped headset acceptance. Revised .7/.7 pinch and skin-derived anchor have host tests and bounded live delivery evidence. The later displayed-finger tangent is host-tested only. | The reviewed close-up predates that tangent and still appears superimposed rather than convincingly held. Contact, axis, scale, occlusion and comfort are unaccepted; scene depth and native lighting are unavailable. |
| Native loading port | Operator confirms the port looks correct in exercised reload. Read-only gate/drum motion and six-mouth pivot rankings have bounded live evidence. Generic tip/socket policy has synthetic host tests. | The default manual path uses the provisional 18 cm grip zone. Phase-bound exact mouth geometry, precise insertion and independent native chamber mechanics remain open. Schofield aggregate case/ejection visuals are host-tested pending visor confirmation. |
| Death and save/load | Corrected failure-screen visibility and latest exercised boxing death/recovery have scoped operator acceptance. Exercised narrated loading after reversible LAA correction and save/load with the thumbnail workaround accepted. | Broader retry/back/held-input recovery, manual-session save roundtrip and allocation pressure remain open. |
| Transport and shutdown | Primary D3D9Ex GPU sharing and normal shutdown have bounded headset/live acceptance. Independent consumer-query recovery, retained quarantine on failed recovery proof, ResetEx/replacement admission and cleanup hardening are host-tested only. | Sustained pacing, abnormal exit, arbitrary reset/device loss and Steam recording-associated microskips. Automatic continuation after a native failure is not live/headset-validated. |
| Ownership recovery | Global input release barriers/failed-poll rollback, partial stereo invalidation, pointer resize cancellation and latest manual-session recovery have host tests. Camera-owned pelvis/diagnostic-arm restores retain the original actor through failures; consumed bow R2 survives repeated owner-proof loss and input-source replacement. | Physical focus/dashboard/tracking/held-control and eligible resize recovery remain open; earlier menu/reload acceptance does not qualify these changes. Host fault injection does not qualify a live actor-replacement failure. |
| Persisted validation verdicts | Host-tested reporting and rejection policy; live-tested canonical rejection remains inventoried through collection and original restoration. | A failed telemetry profile remains failed alongside scoped operator acceptance. No automatic headset acceptance; successful full-profile workflow coverage remains separate. |
| Protected-target warning | Red aiming-cross alternative implemented and host-tested. | Visor visibility/target transitions; original warning was absent in visor. |
| Temporal image reconstruction | DLAA/DLSS requests persist. The isolated NGX helper evaluates reduced CoJ color/depth pairs with separate eye histories and camera reprojection. Protocol 2 explicitly preserves fully marked current color after inference. GPU fixtures and an offline replay of recorded CoJ sources verify that path. | CoJ game output stays native. Dynamic motion and mask semantics, scoped game jitter, full-size lifetime, atomic eye-pair presentation and measured GPU benefit remain unresolved. Independent resolution is rejected/default-off. |
| Optional Neural / DirectNR | Real inference and committed native game pairs are live-tested; isolated static face comparisons and transport fixtures are host-tested. | Deferred by operator decision. No worthwhile visual improvement accepted; live quality/cadence rejected. Default Off, explicit developer capability only; no integrated human-only path, FPS benefit or binocular/comfort qualification. |
| Other platforms | OpenXR experimental; D3D10 and additional games planned. | No physical support claim outside the active D3D9/OpenVR target. |
| Optional body feedback | Neutral QA-event admission and recording/fault-sink policy host-tested for freshness, duplicates, epoch changes, silent recovery and shutdown. | bHaptics provider, game event producers, software output and physical vest feedback remain deferred/unqualified at the operator's request. Controller haptics acceptance does not transfer to a vest. |

<a id="current-physical-gate"></a>
## Pending headset checks

For a new candidate, use one fresh canonical `prepare`/`finish` session when
eligible scenes are available. For an already prepared candidate, preserve its
existing run and staging until the operator has started and closed the game
manually; then use `finish` to collect evidence and restore originals. Do not
run `prepare` again while that candidate awaits the operator. If the operator
explicitly defers testing in favor of offline development, the unused candidate
provides no acceptance evidence. Before staging the consolidated revision, use
the existing transactional restoration workflow and assign a fresh run identity.
Unavailable scenes remain unobserved; no separate session is requested per row. Local run identity
and candidate-specific short checklists stay under ignored `work/`.
Implementation prerequisites belong in [Development backlog](ROADMAP.md#development-backlog).

The explicitly prepared sampled-source worker audit now has scoped live transport
evidence; do not request another identical session solely for that gate. A future
candidate changing its transport must retain matched native eye stamps, exact
color/depth center samples on a different persistent worker thread and complete
source retirement at shutdown. The collected-run copy-audit analyzer owns that
verdict separately from the canonical full profile. Reconstructed image quality,
continuous delivery, temporal motion, color mapping and frame-rate gains remain
independent pending gates.

Pause after zoom and ordinary menu/notice stability now have scoped local
headset acceptance; do not repeat a separate session solely for those changes.
Broader save/back/resume and ownership recovery remain part of naturally
available combined checks. Require no delayed click, shot or zoom action on
resume. Local acceptance does not qualify the community Quest package/runtime
or change hand-pose acceptance.

| Priority / opportunity | What remains to validate |
| --- | --- |
| Maintenance audit VR-01 | In ordinary stereo and Focus, collect the same-frame physical/render offsets, predicted camera positions and available native readbacks for both eyes. Require the canonical geometry verdict, including two distinct unmodified physical-baseline frames. Preserve any rejection sample and distinguish a transform mismatch from native camera readback. |
| Maintenance audit VR-02/03 | Exercise normal game close and SteamVR runtime Quit, then manually start SteamVR and prepare a fresh run before relaunching the game. Confirm shutdown, transport retirement and resumed tracking/stereo. If a hang occurs, retain its stage and stack evidence; a normal close alone does not qualify every runtime failure path. |
| Next ordinary session — monitor output | If taking a screenshot during normal VR play, verify that native desktop pixels show the scene and yield a usable capture, without earlier black flicker. Check this within an existing session. |
| Prepared temporal-source diagnostic | When the opt-in consecutive mode is staged, collect two bounded four-attempt bursts, requiring an actual adjacent stereo pair with matching owner, pose, optics and native source identity. Gaps are inconclusive; do not claim live reconstruction or force a dedicated session solely for this probe. |
| Later focused session — previously failing animation | One fresh skip request should either reach the permitted native consumer or leave unchanged immersive stereo stable after refusal. Record scene/button, skip versus native rejection, and any flash or theater transition. No requirement to force-skip an unskippable scene. |
| Schofield/Winchester guide | With Weapon Guides enabled and ammunition carried, require one marker at the active acceptance target, green only when policy is ready. Check one native transfer, no debit on a miss and disappearance on release, close, cancellation, owner loss or Off. |
| Schofield base/A/B with `-SchofieldMotion` | Open with a fresh Square press from level in normal-fire mode. Fire some rounds and reopen. Check dark brass for spent cases, the existing live-round color, and no transfer before a back tilt. After ejecting, check the fall and pulse. Verify chamber highlights while holding the hip bundle with Weapon Guides On, and verify a separate chest load from outside its zone. With insufficient reserve space, verify cases still eject, live rounds stay and the top-up hint appears. Check the down-forward close, Square recovery, both hands and A/B when encountered. In alternate-fire mode verify Square withholds native reload with Manual Reload On and ordinary reload is available with the preference Off. |
| Dynamite motion with `-DynamiteMotion` | With the modern stick equipped on the right, compare a deliberate back-to-forward throw with the normal trigger. Match native attack-begin and world release to the same stick, and check visible fuse, held-object retirement and initial trajectory. Moving slowly or interrupting the backswing by switching equipment, pausing or losing tracking must leave the gesture idle. Verify one native request per deliberate swing. |
| Two Schofields and empty triggers | In manual mode, bring the intended revolver nearer the chest and press Square before entering the chest zone. Tilt to eject and verify the companion stays equipped and retains its rounds. Load at the chest and look toward the back of the open drum for newly inserted rounds. Close with a deliberate down-forward wrist gesture while holding both revolvers, verify native phase 3, unchanged ammunition and independent shots after closure. Repeat with the other hand, including a completely spent cylinder (fresh empty-trigger click) and a full cylinder selected for unload. Check the wrist gesture both before and after ejection; retain Square as the close fallback. At zero ammunition check one audible click per fresh press with one gun and with two. |
| Bible | Equip Ray's Bible and move and rotate the owning controller. Check that the floating hand and book stay together and that the native Bible action still works. Check draw, stow and interruption or scene transitions. |
| Winchester with `-WinchesterReceiver` | Ordinary rifle side-port insertion, intermediate replay and final-round native closure have scoped acceptance. With the scoped rifle, start two rounds short, press Square after a shot, release a cartridge at the side port and wait for the renewed native wait. Check an early Square close, support regrip and a fresh shot. |
| Later focused session — LEFT fingers after completion | Close reload, release triggers and inspect the idle rifle support hand, then detach/regrip once. Distinguish waiting, carrying, closing and returned-to-idle failures. The terminal cleanup correction does not promise a fixed active-loading pose or grip fit. |
| Another immersive movie or sequence | Check the naturally encountered end-of-chapter movie in Immersive and note its chapter and transition if theater appears. At the next chapter opening, check binocular fusion and line clearing. Match the report to source, pose, generation and per-eye subtitle projection records. |
| Another duel | Assess optional EN/ES contextual coaching, current action labels and native-text priority during lower/center/wait/draw/physical raise/stick raise/aim/fire. The paused overview is adapted only for the qualified EN resource. Test early timing/retry/recenter only where naturally available; correct posture itself needs no dedicated replay. |
| Bow with Weapon Guides | Check the implemented small native-nock marker's position/depth/readability and disappearance on release/cancel/Off. Functional one-arrow firing is already accepted. String/hand animation, reticle agreement, haptics and concentration-expiry recovery remain separate. |
| Additional exact firearm encountered | Check a fresh Square after firing and the next normal shot after closure. Unit/body-cycle routes must wait for native replay. Indexed routes use Square preparation, one selected count/reserve and no held-cartridge redirection. Schofield uses the native remaining-clip bundle. Henry's manual route is right-owned. Legacy families retain action 31 where the exact owner is verified. Check per-model presentation and interruption recovery during normal play. |
| v1.0.0 campaign gate | Play from New Game through the ending on the intended Windows/OpenVR release configuration. Record chapter progress, Billy/Ray equipment transitions, firearms encountered, bow/duels, mounted and on-foot traversal, cinematics, saves/checkpoints and retry. Record any required workarounds or progression blockers. Use Manual Reload Off to distinguish a gameplay blocker from a manual-only issue if one occurs. |
| v1.0.0 player ZIP gate | On the player PC, extract and verify the candidate ZIP under Windows PowerShell 5.1, with the bundled Python and game-native dependencies. Install on exact clean Steam, prepare and launch manually, verify saved resolution and reload preferences, and confirm uninstall restores original hashes. Exercise update from prealpha.7 and interrupted-install recovery. The isolated host checks cover these transactions and the launcher lock race. Fractal's interactive installation and play remain required. |
| v1.0.0 pacing gate | With other heavy work stopped, record a continuous representative gameplay segment and report the headset refresh, native resolution, active probes and transport. Compare new game frames, repeated submissions, frame age and gaps separately from menu, theater and startup. Pair timing with the operator's comfort and recovery observations. |
| A natural interruption or reserve exhaustion | Release controls after wheel/pause/focus/tracking/dashboard/owner loss. Require no delayed shot/click/transfer/haptic, stale guide or cartridge. Zero native reserve must withdraw offers/carries; judge the brief close hint if shown. Native close/supervision must recover without replay. |
| Scope after a relevant source change | Reticle versus native impact and head-yaw/Focus isolation remain rejected/unqualified. Test only a revision addressing that boundary; preserve accepted ordinary Winchester R2 and exercised Remington/scoped grasp. |
| Horse with mounted comfort policy | On clear ground, check left/right from a centered stick, small diagonals during forward motion, deliberate turns and normal pace versus R1. If comfortable, check reverse separately. Bounded motion bursts correlate native reins, horse look direction and natural camera yaw. With the horse stopped and R1 released, check whether the bow can enter draw and release a single arrow. Then check the native refusal/cancellation behavior when movement resumes. |
| Broader recovery/HUD/compatibility opportunity | Remaining loading-select telemetry, held-input behavior during save/death/retry, device/reset/allocation pressure, full graphical HUD, other headsets/controllers, OneDrive and sustained/recorded pacing stay conditional gates. Native exception fixtures do not establish their physical behavior. |

For a collected dynamite candidate, `python -B tools/analyze_coj_dynamite.py <evidence-dir> --output <new-report.json>` verifies the inventoried run/build/process before reporting gesture, attack-begin and native-release observations. The report must be written outside the evidence directory. Its 90-frame gesture-to-begin and 900-frame begin-to-release horizons are provisional offline analysis bounds, not game timing or gesture thresholds. Both native callback serials must be observed without gaps within each player generation; any skipped counter invalidates that receipt and its candidate pairing. Even a unique ordered sequence is only an observational candidate; gesture and native receipts have no shared causal identifier. Headset fuse, trajectory, owner and interruption checks remain pending.

Already accepted checks need no repeat solely because source/candidate changed:
ordinary menus/options/HUD/effects, revised subtitle readability in its scene,
secret-scroll chests, Gatling basic use, functional bow firing, correct duel
posture, exercised manual transfers, body following, recenter and cinematic
entry/exit/hot switching. Report incidental regressions. Later complaints remain
open in their own scope; no whole-campaign or other-headset support is inferred.
Canonical telemetry verdicts remain independent: an unexercised requirement,
including loading selection or eye-baseline proof, cannot be marked passed.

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
[reload research](research/COJ_RELOAD_OWNERSHIP.md#offline-remaining-weapon-laboratory-and-authored-animation-boundary).

Additional offline coverage includes bounded ANM cubic/rotation/matrix sampling
and original Ray/Billy leg profiles, exact holster-frame recomposition, and copied
bow/arrow geometry. These establish mathematical/source behavior only; native
leg/arrow/holster writers and physical contacts remain unimplemented or unadmitted.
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
canonical intervals, budgets, partial reads/closure and malformed claims. No live
log from the new producer has been collected; parser success is separate from
compiled producer behavior and graphical/physical qualification.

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
and a short ejection fall from verified shot/unload receipts. That visual and
its headset fit remain host-tested. See [exact reload research](research/COJ_RELOAD_OWNERSHIP.md).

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

The sole physical checklist is [Pending headset checks](#pending-headset-checks).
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
only in the dedicated host test target. Full Release build and CTest have zero
failures; the host verification section records environmental skips. Production
device-loss/reset behavior after an actual failed query remains unobserved.
The host startup contract additionally exposed partially restored factory slots
already pointing to retained originals. Cleanup now acknowledges those exact
targets without a write, preserving foreign conflicts and protection-failure
recovery. A deterministic regression and repeated host startup checks cover this
case; the external restorer and exact-game lifecycle effects remain unobserved.

## Image-quality profile acceptance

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
See [hardware depth ownership](research/COJ_PPFX_TARGET_OWNERSHIP.md#hardware-depth-candidate).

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
See [menu ownership](research/COJ_UI_MOUSE_PATH.md) and
[resolution evidence](research/COJ_VR_RENDER_RESOLUTION.md#explicit-native-resolution-trial).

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
The intermittent cause remains unknown, so retain the default-off luma observer
without declaring a root-cause fix. The independent private-bank prototype remains
rejected and off. Archived general-verifier failures retain their own verdicts.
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

## Evidence policy

Use the canonical reversible workflow:

```powershell
pwsh -File tools/vr_test.ps1 prepare -GameDirectory "C:\path\to\Call of Juarez" -BodyIkAtStart -LargeAddressAware -ManualReload
# Start SteamVR and Call of Juarez manually; exercise relevant gates.
# Close the game normally.
pwsh -File tools/vr_test.ps1 finish
```

Each physical run needs fresh source/build/deployment/run identity. Never launch
or terminate the game or SteamVR automatically. Preserve staging/recovery
journals and original backups until `finish` completes. A historical run manifest
marked `staged` is not evidence of an active deployment; inspect canonical status
and the current journal. Host recovery tests do not establish headset acceptance.

Evidence collection, verifier success and operator acceptance are separate facts.
New routine full runs check exact deployment, ordinary native stereo and
tracking, active hand/body ownership, observed faults, and complete
restoration. Use `-InteractionRegression` with `prepare -BodyIkAtStart` for
directed checks of menu rays and input routes (including Circle to Back),
loading continuation, Create recenter and arm recovery, deliberate physical
motion/crouch, Options pause, fire ordering and tracking disable. The
run manifest records the choice. New directed fire checks require a native
press dispatch for a hand with a verified muzzle. Sampled idle success
rows and native firing outcomes remain separate. Earlier manifests retain
their recorded scope. The pending physical checklist still owns feature-specific
acceptance.
`analysis/validation-result.json` now persists the canonical verifier's telemetry
outcome and rejection reason, source/build/run identity, profile, requirements and
input hashes. `evidence-manifest.json` inventories that result and the build
manifest; `incomplete` continues to describe only runtime termination. Changed
log/profile/build/deployment/verifier inputs reject a stale executed verdict.
Collection without verification explicitly records `inconclusive` and
`verifier.executed=false`; recollection cannot invent a verifier execution.
Native run/build markers now require one exact start and at most one matching
later end. Duplicate, foreign, malformed or reversed markers reject; profile
checks ignore telemetry before the start or after the end. Invalid intervals
remain incomplete during collection, even with a matching structured summary.
If invalid markers prevent the required performance summary, collection still
retains raw evidence and the non-passing verdict; a valid interval retains its
summary requirement.
These correlation corrections are host-tested only and need no separate visor run.

This boundary is implemented/host-tested for startup's early return, full and
transport checks, canonical rejection, partial runs, absent verification, stale
inputs and ZIP/hash integrity. An isolated real `finish` fixture verifies that a
complete collected run and successful original restoration still retain/report
the failed verifier. A fault after proxy removal retains the journal; a
restoration-only `finish` retry preserves the original verdict and ZIP hashes.
Result-publication failure also cannot prevent original restoration. Missing
gestures required by the selected regression scope remain canonical rejection,
even if the operator separately records them as unavailable. Optional run-local
`operator-observations.json` is separately inventoried and cannot change telemetry
outcome. `headsetAcceptance=not_evaluated` is mandatory: neither `incomplete=false`,
matching hashes nor a dashboard-cycle summary accepts recovery or a visual gate.
The canonical rejection path is now live-tested: an inventoried, complete
native run retains its rejected full-profile verdict through collection and
original restoration. The missing loading-screen Sense continuation observation
remains a telemetry rejection; separately accepted HUD and Ray controls do not
rewrite it. Successful full-profile workflow coverage remains separate. This
diagnostic boundary does not evaluate headset acceptance.

After `finish`, inspect collected reload evidence without modifying it:

```powershell
python tools/analyze_coj_manual_reload.py "<collected run directory>" --output "work/manual-reload-analysis.json"
```

Use an output outside the evidence directory. The analyzer verifies inventoried
hashes, deployment coverage and ordered native markers; it separates correlated
unit readbacks from rejection/inconclusive observations. It never accepts a
physical gate or replaces the canonical verifier.
The same report includes read-only rifle support observations,
`winchester_reload_observations` (bounded, separately identified ordinary/scoped
Winchester native hand/animation/owner and reserve/readback witnesses with clock,
class and identity validation), and bow diagnostics.
Winchester `unavailable` rows delimit observation loss. `window_end` rows record
exhaustion, expiry, idle limit or restart, and bind the final index/clock/owner
to the preceding sample. Bounded fire/Square/native reload windows restart at
index one; discovery continues at 350 ms even after the 220-sample emission cap.
Class transitions close a sampling window even if the numeric weapon ID is
reused; legacy unlabeled window ends apply only to ordinary Winchester traces.
These are host-tested observation contracts, not scoped-rifle reload acceptance.
The report never treats `GetAmmoCount(0)` as verified
clip occupancy, observed reserve changes as native transfer proof, optional
support poses as a loading port, or sparse animation clocks as a validated phase.
`bow_draw_observations` separates reported shot requests, native attack-counter
maximum, gesture/dispatch cancellation reasons and external reset reasons. Missing
bow events remain unobserved. An attack-counter baseline is not an arrow count;
confirmed spawns and headset acceptance remain unevaluated. Older logs without
the newer optional counter fields remain readable. No extra visor run is needed
to analyze already collected evidence.

Version durable conclusions and acceptance limits, not run chronology. Keep only
compact unresolved inputs and necessary local provenance under ignored `work/`.
Once consumed, remove duplicate videos/frames/logs/dumps, frozen game archives,
obsolete builds and SDK extraction/download caches. Keep configured dependency
roots, the pinned offline bootstrap-test archive and useful current build output;
these caches are not shipped. Never remove
active recovery data or user assets as evidence cleanup.


<a id="hybrid-motion-reload-acceptance"></a>
<a id="cartridge-paced-reload-acceptance"></a>
<a id="bounded-native-waitzero-transfer-probe"></a>
<a id="revised-sense-control-acceptance"></a>
<a id="automatic-menu-pointer-acceptance"></a>
<a id="combined-menu-and-gameplay-regression"></a>
<a id="closed-locomotion-diagnosis"></a>
<a id="pc-mechanics-and-gameplay-hud-completeness"></a>
## Related acceptance boundaries

Legacy section anchors above are retained for existing links. Current acceptance is in the state table and pending checklist. Native controls and exact reload/weapon facts belong in focused research. Native permissions, original animation/ballistics and supervised inventory remain authoritative. Hybrid/cartridge-paced reload and the bounded zero-transfer wait probe retain their limited legacy evidence; none establishes physical chamber loading. Full graphical HUD capture, physical-walk animation and precise loading sockets remain unimplemented or unqualified. Schofield aggregate case display and visual ejection are host candidates, with no native per-chamber identity or physical ejection acceptance.

For ownership changes, combine menu/gameplay/wheel/pause/dashboard with available tracking, save/load and death/retry. Hold then release controls before fresh actions; require no queued shot, click, transfer or haptic and coherent stereo. Eligible resize recovery is separate. Host fault injection cannot qualify physical recovery. Mounted corrections remain host-tested; mount/dismount acceptance does not qualify reins, gallop, free look or mounted HUD.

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
