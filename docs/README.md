# Documentation map

The root [README](../README.md) is the player entry point for the published
release. For development, start with the
[technical snapshot](VALIDATION.md#current-state) and the
[pending headset checks](VALIDATION.md#pending-headset-checks).

| Document | Ownership |
| --- | --- |
| [Architecture](ARCHITECTURE.md) | System layers, exact-build boundaries, integration invariants and detailed subsystem contracts. |
| [Validation](VALIDATION.md) | Evidence levels, current verdicts, physical checklist and collection workflow. |
| [Roadmap](ROADMAP.md) | Campaign release scope and maintenance policy. |
| [Agent instructions](../AGENTS.md) | Editing, provenance and physical workflow rules. |
| [Player package instructions](../release/README.txt) | Installation, update and recovery for the package built from this source. Use the guide inside older ZIPs for their package-specific behavior. |
| [Gameplay guide](../release/GAMEPLAY_GUIDE.md) and [controller profiles](../release/CONTROLLER_PROFILES.md) | Campaign mechanics, gestures and the five shipped SteamVR layouts. |
| [Release notes](../release/RELEASE_NOTES.md) | Published version history. |
| [Copyright and reuse](../COPYRIGHT_AND_REUSE.md), [third-party notices](../release/THIRD_PARTY_NOTICES.txt) | Attribution and distribution terms. |

## Technical detail

| Area | Architecture | Verification |
| --- | --- | --- |
| Rendering and compositor | [Camera, exact build, presentation, transport and experiments](architecture/RENDERING.md) | [Rendering acceptance and laboratories](validation/RENDERING.md) |
| Locomotion, body and equipment | [Tracking, scoped state, hands and weapons](architecture/BODY_AND_EQUIPMENT.md) | [Gameplay and manual reload](validation/GAMEPLAY.md) |
| UI, preferences and input | [Theater, menus, settings, controls and gameplay text](architecture/UI_AND_INPUT.md) | [Settings and cinematic choice](validation/GAMEPLAY.md#vr-settings-and-cinematic-choice) |
| Lifecycle and distribution | [Shutdown, installer and packaging](architecture/LIFECYCLE_AND_DISTRIBUTION.md) | [Maintenance audit](VALIDATION.md#maintenance-audit-acceptance) and [collected evidence tools](validation/EVIDENCE_TOOLS.md) |

## Exact-game research

The reference build's native boundaries are grouped by subsystem. Architecture
owns integration contracts, Validation owns current evidence and Roadmap owns
priorities. Research records exact-game findings, including the limits of older
experiments. Detailed pages retain their historical evidence scope.

| Area | Research owners |
| --- | --- |
| Camera and presentation | [Camera path](research/COJ_CAMERA_PATH.md), [native render resolution](research/COJ_VR_RENDER_RESOLUTION.md), [startup profiles](research/COJ_VR_RELEASE_RESOLUTION_PROFILES.md). |
| Rendering resources | [D3D9 allocation census](research/COJ_D3D9_RESOURCE_CENSUS.md), [PPFX target/depth ownership](research/COJ_PPFX_TARGET_OWNERSHIP.md), [rejected independent resolution design](research/COJ_VR_INDEPENDENT_RESOLUTION_DESIGN.md), [deferred human-focused Neural](research/COJ_NEURAL_HUMAN_TARGETING.md). |
| Body and equipment | [Arm anatomy and skinning](research/COJ_ARM_SKINNING_AND_AIM.md), [physical-walk animation](research/COJ_PHYSICAL_WALK.md), [equipment aim and contact](research/COJ_EQUIPMENT_AIM_AND_CONTACT.md). |
| Reload | [Scope and gesture ownership](research/COJ_RELOAD_OWNERSHIP.md), [exact profiles and authored animations](research/COJ_RELOAD_PROFILES.md), [native phases and observation](research/COJ_RELOAD_NATIVE_PHASES.md), [geometry and presentation](research/COJ_RELOAD_GEOMETRY.md), [persistent loading and feedback](research/COJ_RELOAD_PERSISTENT.md). |
| Controls, gameplay and UI | [PC/Sense control catalogue](research/COJ_PC_CONTROLS_AND_HUD.md), [native campaign actions](research/COJ_CAMPAIGN_ACTIONS.md), [gameplay HUD and feedback](research/COJ_GAMEPLAY_HUD.md), [UI/mouse ownership](research/COJ_UI_MOUSE_PATH.md). |
| Native lifecycle and compatibility | [Save/thumbnail path](research/COJ_SAVE_THUMBNAIL_PATH.md), [shutdown boundary](research/COJ_SHUTDOWN_BOUNDARY.md), [world-fire definitions and LAA pointers](research/COJ_WORLD_FIRE_DEFINITIONS.md). |

The original research entry points retain section anchors for existing links in
release guides, source comments and local evidence.

## External references

[VR reference projects](references/VR_PROJECTS.md) contains the pinned sources
and the transferable design and measurement ideas from the current review.
The broader historical research notebook and metadata remain local.

## Local evidence and history

In a developer workspace, `work/README.md` indexes the current local handoff
and collected evidence. `work/research/VR_REFERENCE_RESEARCH.md` holds older
comparisons and working hypotheses. Both are ignored and absent from clean
clones. Git retains earlier tracked documentation and the release notes
retain package-specific behavior.
