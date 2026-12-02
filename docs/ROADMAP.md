# Roadmap

## Campaign release

v1.0.0 closes feature development for the original Call of Juarez (2006). The
maintainer finished the Steam campaign on PS VR2 with Sense through SteamVR
in D3D9. The public package uses independent hands, native torso and legs,
physical crouch and stick locomotion. The manual-reload installation enables
the Schofield and Winchester receiver mechanics and retains a conventional
reload fallback. The modern in-game dynamite throw and Sense revolver flourish
are included. [Release notes](../release/RELEASE_NOTES.md) ·
[Validation](VALIDATION.md#current-state).

## Maintenance

Only reproducible issues that prevent campaign progression on other headsets
are eligible for a patch. Record the headset, controller/profile, SteamVR
connection, package version, chapter or checkpoint, required native action and
any working fallback. A fix needs scoped host coverage where possible and
confirmation at the reported gameplay boundary. Keep exact-build admission,
save compatibility and reversible installation intact. Use semantic patch
versions from the maintained release line.

The other SteamVR profiles and the exact GOG build remain experimental.
D3D9/OpenVR is the maintained runtime. Optional research and experiments
including the physical leg gait, connected-arm IK, graphical HUD capture,
scoped reticle/impact alignment, reconstruction, OpenXR and D3D10 are deferred.
Their contracts and evidence remain in the technical documentation.
[Architecture](ARCHITECTURE.md) · [Deferred checks](VALIDATION.md#pending-headset-checks).
