# Collected evidence tools

[Validation](../VALIDATION.md#evidence-policy)

## Analyzing a collected run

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


## Dynamite observation

For a collected dynamite candidate, `python -B tools/analyze_coj_dynamite.py <evidence-dir> --output <new-report.json>` verifies the inventoried run/build/process before reporting gesture, attack-begin and native-release observations. The report must be written outside the evidence directory. Its 90-frame gesture-to-begin and 900-frame begin-to-release horizons are provisional offline analysis bounds, not game timing or gesture thresholds. Both native callback serials must be observed without gaps within each player generation; any skipped counter invalidates that receipt and its candidate pairing. Even a unique ordered sequence is only an observational candidate; gesture and native receipts have no shared causal identifier. Headset fuse, trajectory, owner and interruption checks remain pending.

## Physical-walk observation

Use `tools/analyze_coj_lower_body_render.py` on inventoried evidence. It compares
entry, eye returns and post-restore samples. Adjacent frames must be complete
and retain the actor, renderer generation, element layout and a non-regressing
pose sequence. Getter readback establishes sampled cached transforms. Visible
skinning, foot contact and comfort require paired-eye and headset evidence.

Schema 3 also correlates `body_physical_walk_pose` receipts to complete render
frames with the same actor generation and frame sequence. A unique applied
receipt must precede the pre-eye observation. Rejected, duplicate, incomplete
and unmatched receipts remain explicit. Pre-eye sampling follows the gait
write, so an entry-to-restore delta can represent deliberate overlay removal.
The report does not include a pre-write baseline or prove native restoration.
The additive `physical_walk.measurements` section summarizes correlated samples
only: phase quartile counts (a rounded phase of 1 belongs to the last quartile),
weight range and maximum pelvis-relative leg displacement/rotation between the
eye returns and from pre-eye to post-restore. Each maximum retains its frame
and element. Empty samples report null ranges/maxima. These are sampled getter
deltas, with no acceptance thresholds or inference of full gait-cycle coverage.

`physical_walk.phase_trace` retains direction, tracking displacement, speed,
accumulated distance, native locomotion state and phase-clock freshness,
eligibility and discontinuity flags. Observed track counts include every
phase observation; correlated track counts require a unique observation in
a complete render frame with the same actor generation and pose sequence.
A unique applied write must precede the phase observation, which must precede
pre-eye sampling. Phase agreement allows the rounding difference between the
six-decimal write receipt and the nine-significant-digit phase clock. Read-only
and ineligible observations cannot qualify an applied write. Missing or
conflicting associations remain explicit in each observation. Historical logs
without the phase event produce an empty trace. Direction and distance derive
from tracking; they do not establish steps, foot contact or mesh consumption.

For offline authored direction comparisons, `coj_walk_transitions.py` also
reports left and right distal displacement/rotation maxima independently for
same-phase, best-position and blended/abrupt paths. Each directional track
includes `distal_phase_steps`, comparing successive fixed-pelvis samples
including the cycle wrap. This distinguishes which leg contributes to a
discontinuity and helps select phase candidates for physical comparison.
It does not classify support, measure ground-relative drift or alter runtime
phase selection.

## Native stereo cadence observation

The schema 2 native stereo summary adds `sampledCadence` for the unique
run/build interval. It counts sampled successful native fresh/repeated and
theater submissions and rejected timing rows. Duplicate indices remain visible
as rows and have a separate count. Missing indices, sequence restarts, duplicate
indices, mode changes, rejected rows and inconsistent capture/pose identity
break observed continuity. `contiguousFreshPairIntervals` measures differences
in submission indices between fresh samples with uninterrupted observed rows;
`longestObservedRepeatStreak` counts consecutive observed repeats. The timing
rows lack explicit device/generation identity, and sparse sampling prevents
deriving elapsed time, FPS, complete repeat rates or display-drop counts.
`compositorTiming` remains null until independent compositor evidence exists.
The report is descriptive and does not qualify the pacing gate.
