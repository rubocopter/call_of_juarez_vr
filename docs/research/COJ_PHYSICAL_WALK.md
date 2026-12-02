# Physical walking and lower-body research

[Research overview](COJ_ARM_SKINNING_AND_AIM.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. Candidate observations retain their recorded scope; consult current validation before inferring support.

## Physical-walk animation ownership

The original `Creature.OnBeingsFrame` updates movement state, its state machine
and the root animation node in that order. `GetAnimSpeedState` normally reads
the real state machine; a render-time `m_iAnimSpeedState` write alone cannot
select walking for a standing actor. Earlier writes can feed native movement
state. The root's timing also supplies body/hand/weapon child nodes, so it is
not an independent legs-only owner.

Native direction/grade selection uses the actual velocity and `GetMoveLimit`.
The movement phase derives from the registered sequence's frame count, authored
distance normalization, mesh time and native animation/slomo policy. The script's
movement `FPS` value is distance in centimetres over a cycle in this path;
it is not an assumed fixed animation frequency. Replaying `UpdateMoveState`,
`UpdateMoveStateMashine` or `UpdateMoveAnimationNodes` advances gameplay/time
state and cannot provide a render-only sample.

The native `UpdateAnimations` route (`+0x97370 -> +0x44230 -> +0x21DFE0`)
enters mutable sequence processing at `+0x21D9A0`. Functional
`SetFrame(IFI)` at `+0x96540` reaches recursive child/notification processing
at `+0x82F00`. Neither is established as an event-free sampler, and restoring
bone matrices cannot restore all sequence, morph, cache and attachment state.
Shipped walking events can update the ground/material cache, play footsteps and
reach `MakeNoise`; a physical-only visual overlay must not duplicate those events.

`AnimationNode.GetOffset()` normalizes `MeshObject.GetAnimFrame(I)` for the
selected clip. The apparent getter is stateful. For the pinned engine, JNI
`+0x96B50` reaches the `CModelObject` animation subobject slot at `+0x58`,
`+0x427C0 -> +0x21AB60 -> +0x219130`. The latter stores the evaluation time
into sequence field `+0x3C` when it is zero. Isolated x86 replay confirmed the
zero-field write and preservation of an initialized field. The naturally
scheduled `+0x21D9A0` update writes a computed sample at sequence `+0x40`
and its evaluation time at `+0x48`. These are candidate observation fields at
the native update boundary. Their live clip/mesh/block ownership and
correspondence to the pose drawn in both eyes still require correlation.

The offline mathematical sampler now decodes pinned ANM1 type-3 cubic channels,
integer tick truncation, six native rotation modes and complete local*parent
frames. Hash-bound Ray/Billy profiles recompose eight leg elements beneath a
supplied pelvis anchor; authored root/pelvis motion is explicitly unapplied.
Eleven active Unarmed tracks use seven clips; commented rotate tracks are not
silently admitted. Interpreted synthetic/original-archive checks do not execute
SetFrame, updates, events, footsteps or MakeNoise.

The offline sampler accepts an absolute authored frame or accumulated
centimetres in a selected forward, backward, left or right walk track. The
distance input wraps by the track's authored centimetres per cycle and samples
the existing native-style truncated tick. Both model profiles have original
archive coverage for distance/frame identity and endpoint agreement of the
eight recomposed leg frames. Direction changes, stance transitions and live
HMD samples remain outside this phase input.

The bounded batch sampler admits 1–64 authored frames against the same pinned
resources per model and track. Original-archive tests confirm that batch
sampling preserves the individual report and pose identity. To compare all
twelve ordered changes between the four directional walk cycles, use:

```powershell
python -B tools/coj_walk_transitions.py --data0-pak <original-archive> --samples 16 --blend-steps 4
```

The report includes clip and pose identities, native ticks, and RMS and maximum
position/rotation differences across the eight world frames with a common
bind-pelvis anchor. It compares equal normalized phases with the target sample
that minimizes positional RMS, breaking ties by rotational RMS and sample
index. The grid excludes the repeated cycle endpoint. With sixteen samples
per cycle, the original Ray and Billy profiles both show a worst equal-phase
forward-to-backward positional RMS of 44.96 cm, reduced to 7.93 cm by sampled
phase matching. Forward-to-left reaches 52.83 cm at equal phase and still
39.65 cm in the worst best-position match. These measurements establish that
phase matching alone leaves substantial cross-direction discontinuities. The
grid does not establish a continuous optimum, a blend duration or a foot-contact
constraint.

Report schema 2 compares a hard switch with a local-space blend. Starting at
each source sample and its closest target phase, both cycles advance one
normalized sample per step, wrapping independently. Smoothstep weights blend
authored translations and shortest-arc unit quaternions before recomposing all
eight leg frames under the same pelvis. Endpoint weights reproduce the original
poses; synthetic fixtures check hierarchy, quaternion sign equivalence, exact
endpoints and rejection of incompatible anchors and invalid weights/step counts.
The report records maximum position and rotation deltas between successive
samples for each source phase and both paths. At sixteen samples and four blend
steps, the worst positional RMS per step for Ray and Billy falls from 43.36 to
20.19 cm for forward-to-left and from 38.08 to 23.38 cm for left-to-right.
All ten transitions involving a lateral direction improve by that metric.
Forward-to-backward instead rises from 11.68 to 20.77 cm, and backward-to-forward
from 15.97 to 21.32 cm. Thus a universal blend is not justified by these data.
The configured step count specifies a fraction of a sampled cycle. Longitudinal
and lateral cycles have different authored distances.

Use the distance mode to compare the same blend and hard cut with a common
distance increment instead of a common phase increment.

```powershell
python -B tools/coj_walk_transitions.py --data0-pak <original-archive> --samples 32 --blend-steps 4 --distance-step-cm 10
```

Schema 3 retains the same initial phase grid and closest-target search. For both
clips the analysis adds the elapsed centimetres to the distance for its initial
phase and wraps by its own authored cycle length (234.475 cm longitudinal,
451.025 cm lateral). The hard cut uses the target pose at the first advanced
sample, and the blend reaches that same target trajectory at its final sample.
The report includes the total blend distance and each track's native ticks at
all sampled offsets. One bounded set of frame grids shares the original-resource
admission per model and track. Distance mode allows at most 16 increments and
limits the total distance to the shortest walk cycle. Omitting the distance
argument retains schema 2 and its normalized-phase progression.

With four increments of 5, 10 or 15 cm on the 16-phase grid, both Ray and Billy
improve in worst-step positional and rotational RMS for all ten transitions that
include a lateral clip. The same pattern holds at 32 phases for 5 and 10 cm and
at 64 phases for 5 cm. At 32 phases and 5 cm per increment, the two longitudinal
reversals worsen in worst-step positional RMS (8.49 to 8.89 cm forward to backward,
9.10 to 9.43 cm backward to forward). At this increment the coarser 16-phase grid
showed a small positional improvement in both directions. Direction-specific
selection needs to account for that grid sensitivity. The fixed-pelvis analysis
advances authored phase without modeling foot contact, world travel or step
duration. Measured physical displacement, eligibility and the native
render/restore transaction remain open.

Both report schemas now include `distal_position_max_cm` and
`distal_rotation_max_deg` for the two foot and two toe bone frames, plus
`worst_step.blended` and `worst_step.abrupt` aggregating every reported metric
over the successive steps and initial phases. The existing positional RMS
summary fields and closest-position phase selection retain their semantics.
The named eight-element hierarchy is required in canonical order, so a changed
node order cannot silently relabel a thigh or calf as a foot. The measurement
uses the bone origins and bases under the fixed pelvis; a bone origin is not
the sole or a measured contact point.

For both original model profiles, at four increments of 5 cm and 16, 32 and 64
initial phases, all ten lateral-involving transitions improve in both distal
maxima as well as overall positional and rotational RMS. The longitudinal
reversals improve in distal rotation but worsen in distal position on all
three grids, including the coarse grid where overall positional RMS improved.
At 64 phases, forward to backward increases the worst distal displacement
from 13.44 to 18.30 cm; backward to forward increases it from 13.96 to
18.56 cm. Forward to left reduces it from 76.94 to 30.07 cm. These are maximum
successive sampled pose changes over the tested initial phases, with distinct
extrema possible for each metric. The evidence supports investigating different
transition strategies for lateral changes and longitudinal reversals; it does
not establish acceptable foot sliding or a grounded gait. No native leg write
or event invocation is involved.

Schema 4 adds an opt-in longitudinal reversal phase search to distance mode:

```powershell
python -B tools/coj_walk_transitions.py --data0-pak <original-archive> --samples 64 --blend-steps 4 --distance-step-cm 5 --reversal-phase-search
```

For each source phase, every target phase in the bounded grid is evaluated
over the complete sampled transition. The blend and abrupt path choose their
target phases independently. Selection minimizes the worst successive distal
position change, with ties broken by positional RMS, distal rotation,
rotational RMS and target index, in that order. The original comparison is
retained in the report, and all ten lateral-involving transitions keep their
schema 3 behavior. The new `reversal_phase_search` field contains the chosen
target phases and per-source and aggregate worst-step metrics for both paths.

Both original model profiles produce the following worst distal position
changes (cm), using four increments of 5 cm:

| Phases | Reversal | Closest-phase blend | Closest-phase cut | Optimized blend | Optimized cut |
| ---: | --- | ---: | ---: | ---: | ---: |
| 16 | Forward to backward | 15.58 | 12.04 | 8.64 | 9.81 |
| 16 | Backward to forward | 16.46 | 15.38 | 9.18 | 10.19 |
| 32 | Forward to backward | 18.30 | 14.18 | 9.11 | 9.83 |
| 32 | Backward to forward | 19.80 | 15.08 | 9.31 | 10.21 |
| 64 | Forward to backward | 18.30 | 13.44 | 8.86 | 10.47 |
| 64 | Backward to forward | 18.56 | 13.96 | 9.67 | 10.19 |

The independently seeded blend also has lower worst-step positional RMS and
distal rotation than the independently seeded abrupt path on these grids.
At 64 phases those RMS values are 6.43/5.97 cm for the blend and 7.84/7.39 cm
for the cut; distal rotations are 21.65/21.40 and 30.29/42.92 degrees.
The optimized abrupt path can trade increased rotation for lower displacement
(backward to forward at 32 and 64 phases). A synthetic fixture verifies that
the independently selected phases can differ from one another and from the
closest-position seed. Original-archive tests exercise the opt-in search.
The results support the independently seeded longitudinal blend as an offline
candidate alongside the lateral strategy. A continuous optimum, sole contact,
measured displacement, transition timing, native eligibility and restoration
are still unresolved; no runtime writer or physical acceptance follows.

For qualifying evaluation order, the existing movement trace can sample the
named pelvis and eight leg element bases before the first eye, after each
returned view wrapper and after body restoration. The probe is limited to
sixteen on-foot gameplay frame attempts per process, in four-frame windows
starting at frame 90 and repeating every 360 frame sequences. Ineligible frames
are skipped; other body diagnostics retain their ordinary cadence. It binds to the actor
generation that passed gameplay eligibility and checks the active campaign
player before and after each sample. It records the frame-start renderer and
tracking identities and rejects partial reads and repeated element IDs.
Pending restoration and the restore fault latch are separately observable.
The samples describe getter results at callback boundaries. Skinning
consumption, contact, grounding and live scheduling still require evidence.

On the pinned Steam engine, `GetElementPos`, `GetElementLeftVector` and
`GetElementUpVector` delegate to the world-transform cache at `+0x41E40`.
A dirty entry can recompute its world matrix from its local matrix and its
parent, clear the dirty bit and update the cache stamp. The getter probe can
therefore evaluate matrices before the renderer uses them. In that path the
local resolver at `+0x41DB0` can consume a pending flag and dispatch a virtual
call. The effect of that call for the player leg elements remains unqualified.
The absolute
world-frame writer at `+0x9A350` calls `+0x41F10`, which can invalidate
descendant world matrices, before writing the selected entry. A parent write
can invalidate an already written child. The experimental scoped leg writer uses
parent-before-child ordering and verification after the whole hierarchy has
been applied or restored, including restoration after the pelvis setter.
Re-reading the world basis verifies the exposed
transform only. Verify consumption at the native mesh draw and qualify the
cache effects of restoration before using this path for physical walking.

The host-tested offline analyzer reads a collected evidence directory:

```powershell
python -B tools/analyze_coj_lower_body_render.py <evidence-dir> --output <new-report.json>
```

The report goes outside the evidence directory. It verifies the inventoried
run and process and compares consecutive stages within complete, coherent
frames. World deltas include movement of the pelvis. Pelvis-relative deltas
express each leg element in its own stage's pelvis frame, so a rigid shift
of the body leaves them unchanged. Missing stages, conflicting identities,
unavailable reads and pending or faulted restores are reported without deltas.
Historical logs without this probe are inconclusive.

Report schema 2 retains the stage-to-stage comparisons and adds
`entry_to_restore` for complete coherent frames. This directly compares the
pre-eye and post-restore getter values, independently of intermediate changes.
`frame_transitions` records entry-to-entry and previous-restore-to-next-entry
deltas for consecutive complete frames with unchanged actor, device,
generation and element indices and non-regressing pose sequence. Gaps,
incomplete observations, owner or layout changes and regressing pose sequences
retain an explicit inconclusive transition without deltas. A fixture with an
intermediate rigid turn and toe displacement followed by restoration verifies
that the direct comparison distinguishes transient changes from net changes.
These observations do not attribute an intervening change to any particular
animation update, establish elapsed time, or qualify rendered skinning or
foot contact.

Report schema 3 adds the physical-walk write receipt correlation described in
[evidence tools](../validation/EVIDENCE_TOOLS.md#physical-walk-observation).
The pre-eye getter follows the scoped gait write. Its difference from the
post-restore getter can therefore reflect intentional overlay removal; it
cannot verify the original pre-write transforms on its own.

Physical-walk runtime animation is implemented as an opt-in local experiment.
`tools/export_coj_physical_walk.py --data0-pak <original-Data0.pak> --output work/physical-walk-local-v1.bin`
generates 64 cyclic samples per direction/model from the admitted archive.
The derived table stays under ignored `work/` and is not shipped. The runtime
uses the native local-times-parent convention and short blend transitions.
The first headset run showed a partial step and flotation. Frequent distance
resets kept almost all lateral observations in the first tenth of the authored
cycle. The write budget also stopped the overlay when its receipt quota filled.
The second headset run used a separate clock at the sampled native Walk target
speed. The phase reached almost one full cycle in every observed direction, and
the operator rejected the exaggerated gait. The cadence correction therefore
establishes phase progression only. The development candidate leaves the writer
off. Isolate the native selector, phase and hip/foot relationship before another
gait attempt. Native playback calls remain coupled to state, child animation
and events. The clock rejects tracking gaps, recenter and discontinuities. Native
movement, crouch and non-foot contexts retain native authority. HMD movement
alone cannot reliably distinguish leaning from stepping. The mode remains
bounded and local until both-eye skinning, live restoration and foot contact
are qualified.

The physical path stages through `tools/vr_test.ps1 prepare -BodyIkAtStart
-PhysicalWalkPose` with the exact game directory and the local table in place.
Use the [scoped physical check](../VALIDATION.md#pending-headset-checks) and
the regular collection/restoration workflow. The read-only baseline showed
stationary pelvis-relative leg poses when the native actor was stationary
and the visual pelvis followed the headset. This baseline predates the
runtime writer. Cached transforms across both eye returns establish the
observation boundary. Visible mesh consumption requires paired-eye evidence.
