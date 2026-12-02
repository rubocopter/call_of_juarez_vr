# Roadmap

## Current gate

The v1.0.0 target is the original campaign from New Game through the ending on
the intended Steam/D3D9/OpenVR player configuration. The latest headset feedback rejected the leg overlay and accepted scoped
revolver turns. The 2 December staged candidate disables the leg overlay. Isolate
the native gait before restaging it. Retain the accepted bidirectional touch-and-flick
flourish. Qualify stationary Gatling comfort and the Remington Sawed-Off with
empty support in the final chapter. Continue qualifying the revised Schofield
sequence. Keep campaign, player installation and sustained pacing as release
gates. [Validation](VALIDATION.md#current-state) owns current
evidence and the [physical checklist](VALIDATION.md#pending-headset-checks).

## Development backlog

| Priority | Work | Engineering exit |
| --- | --- | --- |
| 1. Release baseline | Build and verify a player ZIP from the intended clean revision when ready for qualification. Retain host skips and initialization results in its build evidence. | Reproducible Release/Win32 OpenVR provenance and real player install/update/recovery before publication. |
| 2. Room-scale body | Isolate native clip selection, phase and grounded placement. Use native stick motion as the reference for a replacement physical gait. | Both eyes consume the same grounded pose, native stick/crouch and recovery retain authority, and the captured hierarchy is restored on real transitions. |
| 3. Campaign interactions | Investigate intermittent dual Schofield ejection and retain native readback across the dual wrist close. Qualify deferred Winchester opening after a shot and test newly encountered exact profiles opportunistically. | Preserve native phase, hand ownership and ammunition conservation across cancellation, close, regrip and fresh fire. |
| 4. Rendering and lifecycle | Measure representative pacing. Flicker monitoring is deferred unless the operator reports a recurrence. Qualify SteamVR Quit/relaunch and reset/device loss, retaining any affected retirement receipt. | Link eligible samples to producer frame, eye pair, Present, new/repeated Submit and resource-retirement receipts. Distinguish CPU work, GPU and compositor timing. |
| 5. Cinematic ownership | Qualify the movie-local reference, refused skip and unexpected theater transitions in eligible scenes. | Correct authored viewpoint, stable rendering at refusal, coherent owner/recenter invalidation and ordinary recovery. Hunt01 opening subtitle fusion is deferred. |
| 6. Fit, scoped aiming and HUD | Use measured contact for hands and loading geometry. Correlate optical ray with native impact. Collect overlapping samples of native HUD flush, draw targets and eye exit. | Same-owner contact and scoped shot receipts, alpha/coverage and retained target lifetime before graphical HUD capture. |

## Mechanics still requiring native boundaries

- **Loading and fit.** Keep exact-class unit, indexed and clip policies in
  [reload ownership](research/COJ_RELOAD_OWNERSHIP.md). Verify loading faces and
  indexed correspondence on newly encountered families. Preserve Henry's
  right-only gate, distinct Remington/SawOff slots, Derringer/Lemant indexed
  storage and separate scoped Winchester optics. Native phase must define
  whether a loading port can accept a transfer. Per-chamber identity, LeMat
  mode/port selection, independent levers/gates/cylinders and legacy classes
  require their own native contracts. A Schofield empty-click animation requires
  evidence of the corresponding native animation boundary.
- **Grip, holster and whip.** Correlate the distal finger, support/socket and
  rendered placement. Bind any holstered mesh to the actual equipment object
  and body mount through stow, draw and interruption. Keep Billy's read-only
  whip aim/attachment observation until the native target, hand and release
  agree in a paired-eye run. [Equipment contact research](research/COJ_EQUIPMENT_AIM_AND_CONTACT.md).
- **Mounted and other movement.** Preserve exercised Walk/R1 behavior while
  testing reverse, terrain, camera ownership and interruption. Physical
  climbing and ladder exit remain opt-in research with native traversal as the
  campaign route. Independent hammer cocking needs evidence of a separate
  native action.
- **Compatibility.** Preserve neutral action and release policies while
  investigating Quest grip/reading panels, varied bindings, DPI, user-folder
  synchronization and wider allocation/device behavior. The PS VR2 release
  gate has a separate scope.

## Next implementation gates

| Gate | Next prerequisite |
| --- | --- |
| G1 — cartridge contact and occlusion | Correlate cartridge axis/scale/roll and native finger contact. Qualify per-eye depth coverage, format, pose/generation and lifetime before any renderer-owned occlusion. |
| G2 — precise insertion | Match predicted and rendered geometry, supported phase and index first. Deliberate aligned release must produce one native transfer. Misses or stale/closed/wrong owners must leave counts unchanged. |
| G3 — graphical HUD | Collect overlapping live sprite/flush, per-draw RT0 and eye-exit receipts. Use the naturally scheduled pass once. Establish alpha, coverage and target lifetime. |
| G4 — transport and pacing | Preserve uncertain leases until real retirement proof. Qualify failed-query recovery, reset/recreated generations and representative frame-age/repeat tails, including recording only when requested for comparison. |
| G5 — evidence workflow | Exercise successful full-profile collection during an eligible run. Retain ordered canonical markers, input hashes and rejection persistence through original restoration. |

## Parallel engineering tracks

- **Native image quality.** Optional spatial processing and its graphics
  preferences have host coverage. Assess visor comfort, quality and sustained
  cost with the relevant option enabled. Attribute foliage/shadow changes to
  measured native draws before changing culling or sampling.
- **Observation.** Profile per-eye wrapper, producer/consumer retirement and
  compositor activity as separate stages. Keep the audio listener on the
  native path until an audio-only interception point is demonstrated.
  [Rendering contracts](architecture/RENDERING.md).
- **Reference work.** Existing host fixtures cover the comparable Penumbra
  owner-replacement, recenter, stale-pose and held-input recovery cases. The
  offline leg analysis now separates left/right distal phase changes, and
  stereo summaries expose gaps in sampled submission cadence. Next, isolate
  native gait ownership and collect overlapping live HUD receipts (G3) and
  representative frame timing (G4). Optional bounded compositor diagnostics
  need a separate candidate; retain the current presenter and transport
  policies until those measurements exist.
  [Pinned sources and transfer boundaries](references/VR_PROJECTS.md) ·
  [Evidence tools](validation/EVIDENCE_TOOLS.md).

## Optional future work

- **DLAA/DLSS.** Retain isolated NGX, bounded game-source and mask evidence.
  Resume only with native dynamic/material exclusions, scoped jitter, continuous
  same-source stereo delivery and measured cost. A DLSS performance claim
  also requires reduced native raster work and a net gain.
  [Rendering validation](validation/RENDERING.md).
- **Independent eye rendering.** Rejected/default-off. Reconsider same-size
  isolation, compatible controls/menus, ownership, restoration and retirement
  before any resize. [Independent-resolution research](research/COJ_VR_INDEPENDENT_RESOLUTION_DESIGN.md).
- **Neural/DirectNR.** Deferred after the operator rejected the useful-quality
  and cadence outcome. Preserve the standalone lab and default-Off developer
  path. Reopening requires useful representative quality, exact source/result
  identity and fresh native delivery. [Neural validation](validation/RENDERING.md#standalone-neural-laboratory).
- **Other runtimes, games and wearables.** OpenXR remains experimental.
  D3D10, additional games, mod-added DLC and bHaptics remain future/deferred
  tracks. Each needs its own native, runtime and physical evidence.

## Milestones and stabilization

Core native stereo, tracking, body following, hands, controls and several
campaign interactions have scoped physical evidence. Use the
[current feature state](VALIDATION.md#current-feature-state) for those verdicts.
Advance toward a reproducible release with an end-to-end campaign, reversible
Fractal installation and representative pacing. Wider hardware support is a
separate milestone.

## Release direction

The current player recipe defaults to installed manual reload on new installs,
retains choices on update and exposes native reload through Off. It omits the
development Schofield motion, Winchester receiver, dynamite motion, physical
gait, revolver flourish and render-resource probes. Windows x64 distribution retains the x86
game/runtime, Windows PowerShell 5.1 and an inventoried offline package.
Preserve saves/preferences and any permitted separate texture overlay through
install, update and removal. Existing package history belongs in
[release notes](../release/RELEASE_NOTES.md).
