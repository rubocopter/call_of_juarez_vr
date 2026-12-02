# Architecture

## Product boundary

Call of Juarez (2006) on Windows x86 is the reference implementation for native
stereo PCVR. D3D9/OpenVR through SteamVR is the active path. The game renders
both eyes, retains its native torso and legs, and presents independent tracked
hands. PS VR2 with Sense is the development reference. [Validation](VALIDATION.md)
records the physical evidence. [Roadmap](ROADMAP.md) owns priorities.

Only game-neutral tracking, recenter, input, haptics and validation policy
transfers from Penumbra VR Framework. Chrome Engine contracts stay in the
Call of Juarez adapter until a second game independently demonstrates them.
[Cross-project references](references/VR_PROJECTS.md) records the applicable
design and measurement precedents.

## Layering

| Layer | Responsibility |
| --- | --- |
| Shared runtime | Tracking references, recenter, metre-space eye data, logical actions, haptics and gestures. |
| Renderer backends | Device and frame ownership, capture, transport, render targets, D3D11 presentation and OpenVR submission. |
| Game backend | Exact Chrome addresses, native camera, player and skeletal state, UI, input, equipment, physics and centimetre conversion. |
| Diagnostics and evidence | Hook integrity, device and generation identity, structured telemetry and source/build/deployment/run correlation. |

## Active frame path

1. OpenVR supplies tracking and physical eye optics. The shared runtime applies the tracking reference and recenter policy.
2. The game adapter composes camera poses from the exact native right/up/forward/position basis. It calls the full ChromeEngine3 render-view wrapper at `0x00030FB0` per eye and restores temporary camera, body and equipment state. The core-only `0x00030E00` omits work required by the second eye.
3. The D3D9 backend qualifies both captures under one frame, pose, device and generation. D3D9Ex shared textures feed D3D11/OpenVR on the primary path. Classic D3D9 retains compatibility coverage.
4. The presenter owns fresh and repeated submissions, game/theater/cinematic transitions and resource retirement. Optional processing has separate admission rules.

## Safety and provenance invariants

Game-specific mutation requires recognized executable/engine/archive SHA-256
identity, not filenames. Unknown builds, ambiguous ownership, invalid bases/poses
and failed restoration fail closed. Hooks retain object/generation identity,
preserve foreign replacements and undo only their own changes.
Cleanup also recognizes a slot already pointing to its exact retained original,
without rewriting it. A foreign destination or incomplete memory-protection
restoration still reports failure. Original targets remain available to in-flight
callbacks after retirement. This cleanup case has deterministic host coverage.
Factory shutdown records the bounded per-slot restoration outcomes for
CreateDevice and the optional COM trace hooks (QueryInterface, AddRef, Release).
Each receipt includes the retained original, replacement, observed target,
actual patch result and protection/ownership verdict. Receipt storage does not
limit restoration or change its aggregate verdict.

Camera-owned pelvis and diagnostic arm transactions also retain the bridge's
original actor reference. Player replacement, clear and reset wait until every
body restore verifies and releases its lease. A failed or partial write keeps its
preimage and element indices for retry; entry restoration precedes Refresh and
tracking-disabled exits. Generation mismatch never redirects a restore to the
current replacement actor. Pelvis and arm restores rebase their captured world
positions by the retained actor's translation. Failed pelvis rollback also stops
inner hand/weapon writes, fire and eye rendering in the same invocation; the next
entry retries restoration before forwarding native work.

Exact-game object identities retain all 32 bits across JNI's signed `jint`,
including LAA high-bit values; zero/all-ones remain invalid. Reload ticket and
physical Hands ownership use equality and native context rather than signed
positivity. General JVM/native LAA compatibility remains separate from the scoped
functional recovery accepted in [Validation](VALIDATION.md); host regressions do
not establish physical coverage of every identity range.

Each physical candidate binds source state, build manifest, deployed hashes and
one fresh run ID to one game process. `tools/vr_test.ps1 prepare` builds, checks
and stages; `finish` collects evidence and restores original assets transactionally.
Prepare/finish hold an exclusive local workflow lease for their full duration,
preventing overlapping verification, collection and restoration.
Canonical native telemetry checks use only the interval from one exact run/build
start to its matching later end; duplicate, foreign or reversed markers reject.
Collection preserves that rejection and cannot mark an invalid interval complete.
The operator starts and closes the game and SteamVR. Retained inventory and
backup identities are checked before any recovery mutation; missing or damaged
backups preserve the journal instead of permitting partial restoration.

Directory recovery inventories hidden/system files and rejects unrecorded
contents before deletion. File-only manifests authorize ancestor directories,
not additional empty subdirectories. Fresh staging rejects an original directory
that cannot be represented by this recovery inventory before moving any assets;
existing ambiguous journals retain their originals and recovery evidence.

The optional Large Address Aware derivative changes only the PE flag of the
recognized x86 executable. Original and derivative hashes are pinned separately;
code/RVAs remain identical and the executable is journaled/restored. This improves
user address capacity, not VRAM. Exact identities and allocation boundaries live
in [the resource census](research/COJ_D3D9_RESOURCE_CENSUS.md).

## Technical contracts by subsystem

| Subsystem | Contracts |
| --- | --- |
| Rendering and compositor | [Exact build and resources](architecture/RENDERING.md#exact-build-integration), [camera](architecture/RENDERING.md#camera-and-stereo), [presentation modes](architecture/RENDERING.md#presentation-modes), [transport](architecture/RENDERING.md#d3d9-native-stereo-transport), [image processing](architecture/RENDERING.md#physical-candidate-image-quality) and [Neural](architecture/RENDERING.md#optional-neural-rendering). |
| Body and equipment | [Locomotion and scoped body writes](architecture/BODY_AND_EQUIPMENT.md#tracking-locomotion-and-body-ownership), [Body IK](architecture/BODY_AND_EQUIPMENT.md#body-ik), [hand contact](architecture/BODY_AND_EQUIPMENT.md#physical-hand-contact), [weapons](architecture/BODY_AND_EQUIPMENT.md#weapon-ownership) and [boxing](architecture/BODY_AND_EQUIPMENT.md#physical-boxing). |
| UI and input | [Flat UI](architecture/UI_AND_INPUT.md#flat-ui-ownership), [native settings](architecture/UI_AND_INPUT.md#shared-preferences-and-native-settings), [campaign input](architecture/UI_AND_INPUT.md#expanded-campaign-input), [equipment wheel and compass](architecture/UI_AND_INPUT.md#equipment-wheel-and-wrist-compass) and [gameplay text](architecture/UI_AND_INPUT.md#essential-gameplay-text). |
| Lifecycle and distribution | [Shutdown and evidence](architecture/LIFECYCLE_AND_DISTRIBUTION.md#evidence-and-lifecycle), [public packaging and reversible installation](architecture/LIFECYCLE_AND_DISTRIBUTION.md#public-distribution). |

See the [exact-game research index](README.md#exact-game-research) for native
boundaries and the [evidence policy](VALIDATION.md#evidence-policy) for verification.
