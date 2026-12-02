# Validation

## Current state

Technical snapshot through **2 December 2026**. Evidence progresses through
`planned → implemented → host-tested → live-tested → headset-validated → supported`.
A prepared candidate establishes deployment. Host tests, live telemetry,
operator observations and support decisions each retain their own scope.
Individual test receipts, source/run IDs and backups are under ignored `work/`.

| Area | Latest applicable evidence | Remaining boundary |
| --- | --- | --- |
| Native stereo and Focus | Headset-validated in exercised PS VR2 scenes. Native 2804×2860 improved clarity; ordinary and magnified samples passed Focus-aware optics checks. | Wider transitions, sustained pacing and other headsets. |
| Physical walking and turning | The first 1 December headset run showed a partial step and flotation. The second advanced through the authored cycles and produced an exaggerated gait unlike native stick walking. The operator approved walking crouched with the stick in that run. | The scoped leg overlay stays disabled in the active headset candidate. Isolate native animation selection, phase and foot placement from gameplay changes before qualifying another physical gait. Physical-turn animation is planned. |
| Release host suite | The 2 December Release/Win32 OpenVR preparation succeeded. CTest reported 263 tests: 262 passed, one skipped (`d3d9_classic_d3d11_shared_texture`), zero failed. Earlier focused preparation passed 24/24 checks. | The cause of the earlier D3D9 initialization failures in direct-system and proxy fixtures remains unconfirmed. |
| Shutdown and recovery | The 29 November whip-only run restored all four observed factory slots and retired the shared-copy fences on normal exit. The full verifier rejected the absent firearm witnesses. Game and video originals were verified after collection. | The earlier intermittent CreateDevice retirement failure needs an affected receipt. SteamVR Quit/relaunch and native reset/device loss remain open. |
| Rendering diagnostics | A bounded PS VR2 session correlated both eyes, desktop Present and OpenVR submission without reported flicker or a sampled bright jump. The operator has not noticed a recurrence and ended active flicker monitoring on 30 November. The operator saw less foliage aliasing, with some distant tree popping still present. | Reopen flicker investigation only if the operator reports a recurrence. Local texture/filter contributions and reported rock appearance remain unisolated. |
| Player release gates | Exercised chapter changes, checkpoints, death recovery and secret-scroll pickups retain scoped acceptance. Isolated launcher, update, restore and diagnostic procedures have host coverage. The public Steam recipe was also exercised on the development PC. | End-to-end campaign, interactive clean install/update/recovery on Fractal and representative pacing. An earlier reload run with another task active showed repeated frames and timing outliers. |
| Published scope | Public `v0.1.0-prealpha.7` remains the published package. Steam/D3D9/OpenVR is the reference. Exact GOG admission is experimental. Community Quest 3 feedback covers reported gameplay and a pause binding; the runtime bridge, free-left pose and newer reading panel remain unconfirmed. | Separate hardware/runtime evidence is required before expanding support. The prepared development build has its own scope. |

## Current feature state

| Boundary | Scoped evidence and limits |
| --- | --- |
| Locomotion and hands | Native analog movement, jump, physical crouch, ordinary turning, continuous body follow and independent native hands have exercised acceptance. The combined L3/physical descent correction and idle-rifle finger cleanup have host coverage. Active-load hand shape, grip intersections and the reported Quest free-left tilt remain open. Connected-arm IK is diagnostic. |
| Menus, notices and input | Ordinary menus, automatic same-hand pointer, pause after Focus, equipment wheel, inspected native options, HUD text and continuation screens have scoped acceptance. Full graphical HUD capture, held-input recovery across wider transitions and other controller layouts remain open. |
| Movies and subtitles | Stereo recovery, recenter and hot theater/immersive switching passed in exercised scenes. Hunt01's opening produced an exterior actor view. The movie-local tracking reference now has host coverage. Poor opening subtitle fusion toward Calm Water is deferred. Subsequent subtitles fused in the exercised scene. Refused skip and unexpected theater transitions remain open. |
| Manual loading | Sixteen exact profiles have host coverage. Exercised revolver unit loading, base Schofield and ordinary Winchester have scoped functional acceptance. Guide readiness and withdrawal, precise loading-mouth contact, occlusion, model-specific animation and interruption recovery remain open. Henry remains a right-owned profile. |
| Schofield | Single-wield loading, the empty click and an observed dual wrist close have scoped PS VR2 acceptance. The 1 December run retained some successful dual operations and the operator reported repeated attempts for chest transfer, ejection and wrist closure. Host regressions cover retention of the chest crossing, neutral rearm and the separate closure gate. The close receipt now reads the retained pair. Verify that receipt and the revised gestures in the headset. Reserve-full presentation and A/B variants remain open. |
| Winchester | Ordinary receiver loads have live readback for successive reserve debits, re-entry to the wait and full closure. The public shot-tail fallback motivated host-tested deferred Square handling. Verify it, early close and support regrip. The scoped rifle has exercised grip/discharge and scope presentation. Reticle/native-impact agreement remains rejected. |
| Bow, duel and mounted play | Bow nock guidance and firing on foot, mounted firing, correct duel posture, basic Gatling and improved mounted Walk/R1 comfort retain scoped acceptance. The final-chapter Gatling showed uncomfortable camera shaking. The scoped first-person angular correction needs headset evidence. Guide visibility after cancellation, contextual duel coaching, wider terrain/reverse and interruption coverage remain open. |
| Other physical interactions | Exercised Hands combat, Ray's controller-mounted Bible, holster gestures and approximate whip alignment retain scoped acceptance. The operator accepted the directional touch-and-flick revolver flourish on PS VR2 Sense. Live receipts record starts in both directions and completions in both hands, alongside rejected stereo pairs. The gesture acceptance remains scoped to the operator observation; exhaustive paired-eye continuity and rollback are unqualified. Dynamite was unobserved. |
| Optional render paths | Spatial filtering is host-tested. Sampled native depth/optics and bounded worker copies have live evidence and reduced offline NGX replay. The game presents native stereo. The independent render bank is rejected/default-off. Neural inference ran live; quality and cadence were rejected and the track is deferred. |

[Gameplay details](validation/GAMEPLAY.md) · [Rendering and laboratory details](validation/RENDERING.md)

<a id="current-physical-gate"></a>

## Pending headset checks

Use the [reversible workflow](#evidence-policy) and preserve an already prepared
candidate's identity through collection or transactional restoration. Record
unavailable scenes as unobserved. Exercise previously accepted behavior
incidentally during relevant play. Consult the
[development backlog](ROADMAP.md#development-backlog) for implementation prerequisites.

### Physical-walk candidate

| Opportunity | What remains to validate |
| --- | --- |
| Physical gait | Qualify a new gait against native stick walking after isolating its selection, phase and foot placement. Compare both eyes, forward/back/lateral steps, starts, stops and reversals. Verify native arbitration and restored hierarchy in crouch and scene transitions. See [physical-walk ownership](research/COJ_PHYSICAL_WALK.md#physical-walk-animation-ownership). |

### Release qualification

| Opportunity | What remains to validate |
| --- | --- |
| v1.0.0 campaign gate | Play from New Game through the ending on the intended Windows/OpenVR release configuration. Record chapter progress, Billy/Ray equipment transitions, firearms encountered, bow/duels, mounted and on-foot traversal, cinematics, saves/checkpoints and retry. Record any required workarounds or progression blockers. Use Manual Reload Off to distinguish a gameplay blocker from a manual-only issue if one occurs. |
| v1.0.0 player ZIP gate | On the player PC, extract and verify the candidate ZIP under Windows PowerShell 5.1, with the bundled Python and game-native dependencies. Install on exact clean Steam, prepare and launch manually, verify saved resolution and reload preferences, and confirm uninstall restores original hashes. Exercise update from prealpha.7 and interrupted-install recovery. The isolated host checks cover these transactions and the launcher lock race. Fractal's interactive installation and play remain required. |
| v1.0.0 pacing gate | With other heavy work stopped, record a continuous representative gameplay segment and report the headset refresh, native resolution, active probes and transport. Compare new game frames, repeated submissions, frame age and gaps separately from menu, theater and startup. Pair timing with the operator's comfort and recovery observations. |
| Maintenance audit VR-02/03 | Normal-exit receipts have captured all four factory slots successfully restored. If the earlier incomplete result recurs, retain the `native_stereo_factory_restore_slot` patch and protection outcomes (indices 16, 2, 1, 0). In an eligible separate run, exercise SteamVR Quit during gameplay, then manually start SteamVR and prepare a fresh run for relaunch. Confirm tracking, stereo and resource retirement. Retain stage and stack evidence if a hang occurs. |

### Campaign opportunities

| Opportunity | What remains to validate |
| --- | --- |
| Later focused session — previously failing animation | One fresh skip request should either reach the permitted native consumer or leave unchanged immersive stereo stable after refusal. Record scene/button, skip versus native rejection, and any flash or theater transition. No requirement to force-skip an unskippable scene. |
| Another immersive movie or sequence | Check the movie-local positional reference at entry, owner change and recenter. Record any exterior actor view, unexpected theater transition or loss of subtitle fusion, with chapter and scene. The isolated Hunt01 opening near Calm Water is recorded and deferred. The exercised later subtitles need no dedicated replay. |
| Desktop screenshots | If a screenshot is needed during normal VR play, check that it captures the native scene. Flicker has no active monitoring requirement. |
| Schofield/Winchester guide | When an unexercised state is available, check readiness, no debit on a miss, and disappearance on close, cancellation, owner loss or Off. The operator accepts the markers already seen. |
| Schofield base/A/B with `-SchofieldMotion` | Check remaining visual details of the spent/live positions, fall and pulse when naturally available, including reserve-full behavior and the A/B variants. Check alternate-fire behavior with the Manual Reload preference On and Off if encountered. The exercised base single-wield workflow needs no dedicated repeat. |
| Revolver flourish with `-RevolverFlourish` | The touch-and-flick control has scoped Sense acceptance. Check paired-eye continuity, rejected-pair causes, uncommon interruptions, pivot, completion pulse and other controllers when relevant. The [Sense controls](research/COJ_PC_CONTROLS_AND_HUD.md#default-sense-controls) describe the accepted gesture. |
| Stationary Gatling comfort | Compare a short R2 burst with the right stick centered, then aim on both axes between bursts. Check whether the angular change makes the view comfortable, whether positional shake remains, and whether look, reticle and return to ordinary gameplay stay coherent. |
| Remington Sawed-Off and manual reload | With the other weapon holstered, use fresh Square and check one shell transfer with the free-hand trigger. In the reported dual-equipped scene the support slot stayed occupied and Square routed to native reload. Validate single-owner reload before expanding to dual equipment. |
| Two Schofields | After an ejection fix, confirm either selected revolver can eject on its first valid back tilt without reopening. Capture failed attempts with the hand, opening state and current rounds. Preserve the accepted chest transfer, spent-case prerequisite and companion ammunition. Confirm native phase and unchanged ammunition through any remaining unobserved dual close, then try independent fresh shots. The audible empty click has scoped acceptance. |
| Winchester after firing | With the ordinary right-owned rifle, press Square during the shot tail while eligible. Observe deferred manual opening and transfer, then a fresh shot after closure. |
| Winchester with `-WinchesterReceiver` | Ordinary rifle side-port insertion, intermediate replay and final-round native closure have scoped acceptance. With the scoped rifle, start two rounds short, press Square after a shot, release a cartridge at the side port and wait for the renewed native wait. Check an early Square close, support regrip and a fresh shot. |
| Later focused session — LEFT fingers after completion | Close reload, release triggers and inspect the idle rifle support hand, then detach/regrip once. Distinguish waiting, carrying, closing and returned-to-idle failures. The terminal cleanup correction does not promise a fixed active-loading pose or grip fit. |
| Additional exact firearm encountered | Check a fresh Square after firing and the next normal shot after closure. Unit/body-cycle routes must wait for native replay. Indexed routes use Square preparation, one selected count/reserve and no held-cartridge redirection. Schofield uses the native remaining-clip bundle. Henry's manual route is right-owned. Legacy families retain action 31 where the exact owner is verified. Check per-model presentation and interruption recovery during normal play. |
| A natural interruption or reserve exhaustion | Release controls after wheel/pause/focus/tracking/dashboard/owner loss. Require no delayed shot/click/transfer/haptic, stale guide or cartridge. Zero native reserve must withdraw offers/carries; judge the brief close hint if shown. Native close/supervision must recover without replay. |
| Scope after a relevant source change | Reticle versus native impact and head-yaw/Focus isolation remain rejected/unqualified. Test only a revision addressing that boundary; preserve accepted ordinary Winchester R2 and exercised Remington/scoped grasp. |
| Another duel | Assess optional EN/ES contextual coaching, current action labels and native-text priority during lower/center/wait/draw/physical raise/stick raise/aim/fire. The paused overview is adapted only for the qualified EN resource. Test early timing/retry/recenter only where naturally available; correct posture itself needs no dedicated replay. |
| Bow with Weapon Guides | Check the implemented small native-nock marker's position/depth/readability and disappearance on release/cancel/Off. Functional one-arrow firing is already accepted. String/hand animation, reticle agreement, haptics and concentration-expiry recovery remain separate. |
| Horse with mounted comfort policy | On clear ground, check left/right from a centered stick, small diagonals during forward motion, deliberate turns and normal pace versus R1. If comfortable, check reverse separately. Bounded motion bursts correlate native reins, horse look direction and natural camera yaw. With the horse stopped and R1 released, check whether the bow can enter draw and release a single arrow. Then check the native refusal/cancellation behavior when movement resumes. |
| Bible | Ordinary use has scoped acceptance. Check only unexercised draw/stow, interruption or scene transitions when naturally available. |
| Dynamite motion with `-DynamiteMotion` | With the modern stick equipped on the right, compare a deliberate back-to-forward throw with the normal trigger. Match native attack-begin and world release to the same stick, and check visible fuse, held-object retirement and initial trajectory. Moving slowly or interrupting the backswing by switching equipment, pausing or losing tracking must leave the gesture idle. Verify one native request per deliberate swing. |
| Broader recovery/HUD/compatibility opportunity | Remaining loading-select telemetry, held-input behavior during save/death/retry, device/reset/allocation pressure, full graphical HUD, other headsets/controllers, OneDrive and sustained/recorded pacing stay conditional gates. Native exception fixtures do not establish their physical behavior. |

### Opt-in source diagnostics

| Opportunity | What remains to validate |
| --- | --- |
| Prepared temporal-source diagnostic | When the opt-in consecutive mode is staged, collect two bounded four-attempt bursts, requiring an actual adjacent stereo pair with matching owner, pose, optics and native source identity. Gaps are inconclusive; do not claim live reconstruction or force a dedicated session solely for this probe. |

## Maintenance audit acceptance

| Audit finding | Current evidence and remaining gate |
| --- | --- |
| INST-01 — concurrent Video.scr ownership | Host-tested exclusive ownership, shared-target exclusion in both install orders, distinct targets, lock contention and alias rejection. |
| INST-02 — interrupted installation recovery | Host-tested isolated exact-game recovery, injected deployment failures and refusal to continue when restoration evidence is damaged or ambiguous. |
| INST-03 — preferences across rollback | Host-tested update and retry, explicit reload overrides, retained choices and resolution preferences, and restoration of original bytes. |
| DIA-01/02 — diagnostic reports | Host-tested bounded attachments, unreadable/truncated inputs, private-path redaction and explicit ZIP failure reporting. Recorded launcher and installed identities are separate. |
| DIST-01 — package identity | Host-tested portable build identity and artifact consistency checks, legacy compatibility, status/report identity and updated player instructions. |
| DIST-02 — OpenVR provenance | Host-tested actual public Release/Win32 OpenVR-only build recipe, cache mismatch rejection and portable package verification. |
| VR-01 — stereo geometry | The Focus-aware geometry checks passed on the collected ordinary and magnified stereo samples, including distinct unmodified physical-baseline frames. The operator reports normal zoom and bullet time in PS VR2. The full verifier later rejected factory-hook restoration at exit. No dedicated geometry repeat is needed for the exercised path. |
| VR-02/03 — runtime close and relaunch | The consolidated normal exit reported incomplete CreateDevice factory-hook restoration. The subsequent whip-only session recorded all four factory slots restored and all submitted shared-copy fences retired at normal exit. The canonical full profile rejected the missing firearm muzzle and shot-cache evidence in that session. The earlier intermittent failure remains unattributed. SteamVR Quit during play and a fresh process relaunch remain unexercised. |
| GP-01 — scoped reticle/impact | Prior discrepancy remains rejected. A correlated observation of the optical ray and native shot/impact is still required; no speculative correction has been accepted. |

Canonical rejections and scoped operator observations are both retained. Use the
[pending checklist](#pending-headset-checks) for open audit gates.

Qualification must use the source/build identity actually deployed. A verified
older player ZIP or developer staging journal retains its own evidence scope;
neither qualifies subsequent changes to the launcher, stereo instrumentation
or verification tools. A development session with optional motion mechanics
and resource probes enabled also has a different scope from the ordinary
player configuration required for campaign and pacing acceptance.

The isolated clean-game distribution fixture exercised the separately exported
texture overlay and the self-contained player ZIP together, using the bundled
interpreter with no development tools on PATH. Installation and fresh-session
preparation succeeded; uninstall restored original game/video bytes and retained
the texture overlay. This is host integration evidence for that exported build;
the actual Fractal install/update/recovery and gameplay remain open.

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
restoration. `prepare -BodyIkAtStart -PhysicalWalkPose` requires the locally
generated gait table and uses focused host checks. It still selects the full
canonical runtime verifier, whose firearm and other requirements retain their
own scope. See [gait generation](research/COJ_PHYSICAL_WALK.md#physical-walk-animation-ownership).
Use `-InteractionRegression` with `prepare -BodyIkAtStart` for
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

Use the [collected evidence tools](validation/EVIDENCE_TOOLS.md) after
collection. Write analyzer outputs outside the evidence directory. Keep active
journals, original backups, configured dependency roots and pinned inputs.
[Local evidence and history](README.md#local-evidence-and-history) describes how
to find prior records.

## Detailed acceptance

<a id="detailed-acceptance-boundaries"></a>
<a id="host-verification-boundary"></a>
<a id="vr-settings-and-cinematic-choice"></a>
<a id="persistent-manual-reload-candidate"></a>
<a id="manual-reload-implementation-and-remaining-qualification"></a>
<a id="consolidated-candidate-batch--host-tested-awaiting-runtime-and-visor"></a>
<a id="revised-sense-control-acceptance"></a>
<a id="automatic-menu-pointer-acceptance"></a>
<a id="combined-menu-and-gameplay-regression"></a>
<a id="closed-locomotion-diagnosis"></a>
<a id="pc-mechanics-and-gameplay-hud-completeness"></a>
<a id="related-acceptance-boundaries"></a>

[Gameplay and recovery](validation/GAMEPLAY.md) retains the detailed checks,
with the [manual-reload boundary](validation/GAMEPLAY.md#persistent-manual-reload-candidate)
and the [combined candidate scope](validation/GAMEPLAY.md#manual-reload-implementation-and-remaining-qualification).

<a id="hybrid-motion-reload-acceptance"></a>
<a id="cartridge-paced-reload-acceptance"></a>
<a id="bounded-native-waitzero-transfer-probe"></a>

[Legacy hybrid, cartridge-paced and zero-transfer probe boundaries](research/COJ_RELOAD_NATIVE_PHASES.md#initial-hybrid-gesture)
retain their bounded evidence. Current physical prerequisites are in the
[pending checklist](#pending-headset-checks).

<a id="production-d3d9ex-startupreset-gate"></a>
<a id="image-quality-profile-acceptance"></a>
<a id="independent-rendering-isolation"></a>
<a id="standalone-neural-laboratory"></a>

[Rendering and laboratory details](validation/RENDERING.md) records
[startup/reset](validation/RENDERING.md#production-d3d9ex-startupreset-gate),
[image profiles](validation/RENDERING.md#image-quality-profile-acceptance),
[independent rendering](validation/RENDERING.md#independent-rendering-isolation)
and the [Neural verdict](validation/RENDERING.md#standalone-neural-laboratory).
