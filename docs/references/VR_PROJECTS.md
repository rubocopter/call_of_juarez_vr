# VR reference projects

Source review dated **30 November 2026**. The links pin the source examined.
Release tags identify published artifacts separately. These comparisons propose
measurements and reusable policy for Call of Juarez VR. The [architecture](../ARCHITECTURE.md)
defines CoJ ownership, [Validation](../VALIDATION.md) owns its evidence, and
the [roadmap](../ROADMAP.md) determines when to act.

## Physical walking and tracking

- **ozz-animation 0.17.0 (MIT).** The blending sample synchronizes clip times to
  keep footsteps in phase and blends local transforms before converting to
  model space. Its foot IK sample uses ground position and normal, heel/sole
  height and two-bone IK. The author explicitly leaves contact scheduling and
  unreachable-target handling to the caller. In CoJ, evaluate the existing
  directional cycles for same-foot support across starts, stops and reversals.
  Measure visible foot drift against ground during demonstrated contact.
  Current pelvis-relative foot/toe deltas remain useful for selecting offline
  phase candidates. Foot constraints should wait for verified CoJ ground,
  native pose ownership and restoration. Use the existing sampler and native
  locomotion authority.
  [Blend sample](https://github.com/guillaumeblanc/ozz-animation/blob/744eb9d99f606eda849acb0b1204f7a3dc20bca1/samples/blend/README.md) ·
  [Foot IK sample](https://github.com/guillaumeblanc/ozz-animation/blob/744eb9d99f606eda849acb0b1204f7a3dc20bca1/samples/foot_ik/README.md) ·
  [License](https://github.com/guillaumeblanc/ozz-animation/blob/744eb9d99f606eda849acb0b1204f7a3dc20bca1/LICENSE.md).

- **Penumbra VR Framework v1.0.15.** The shared tracking implementation and
  reconciliation fixtures are the closest reference for moving between tracking
  and body references without moving the world when ownership changes.
  Compare neutral test cases for reacquiring a body owner, recentering and
  releasing held input on loss of tracking or focus. Keep CoJ's centimetre
  conversion, animated pelvis and native hierarchy transaction in its adapter.
  [Tracking implementation](https://github.com/rubocopter/penumbra_vr_framework/blob/861d5c5e4f003bbfc36ec55ee893f59bf352acb2/src/runtime/vr_tracking_space.cpp) ·
  [Body reconciliation tests](https://github.com/rubocopter/penumbra_vr_framework/blob/861d5c5e4f003bbfc36ec55ee893f59bf352acb2/tests/vr_tracking_space/body_reconciliation_test.cpp) ·
  [Release](https://github.com/rubocopter/penumbra_vr_framework/releases/tag/v1.0.15).

## Native stereo, pacing and recovery

- **Valve OpenVR v2.15.6 (BSD-3-Clause)** is the SDK pinned by CoJ. Its compositor
  timing records frame index, presents, mis-presents, drops and reprojection.
  The second-eye Submit defines new-frame readiness. Measure native desktop
  Present, each Submit pair and PostPresentHandoff independently. Pair them
  only when frame/pose/generation and ordering permit a join. Report source
  age, fresh-pair gaps, app repeats and compositor reprojection/drops
  separately. D3D9/D3D11 copy-fence retirement remains a distinct ownership
  proof.
  [Compositor API](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/headers/openvr.h#L3658-L3724) ·
  [Timing fields](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/headers/openvr.h#L2151-L2193).

- **FNVVR Reborn v1.2.0 (29 November).** Its reviewed source uses bounded D3D9
  timestamp slots, asynchronous polling without flushing in collection, and
  expiry when results arrive too late. It samples a bounded OpenVR timing
  history one row at a time. These are precedents for optional CoJ
  diagnostics. Establish a representative trace before changing queue or wait
  placement. FNVVR's async Submit defaults Off; its separate async handoff
  defaults On. The v1.2.0 session-loss change concerns OpenXR.
  [Release](https://github.com/df4l/FNVVR/releases/tag/v1.2.0) ·
  [GPU timer](https://github.com/df4l/FNVVR/blob/4bdc71e5319a905b601b58ce8e487c2a7a028d97/src/d3d9/vr/vr_gpu_timer.cpp#L136-L174) ·
  [Compositor history](https://github.com/df4l/FNVVR/blob/4bdc71e5319a905b601b58ce8e487c2a7a028d97/src/d3d9/vr/vr_openvr_backend.cpp#L479-L510) ·
  [Defaults](https://github.com/df4l/FNVVR/blob/4bdc71e5319a905b601b58ce8e487c2a7a028d97/src/d3d9/vr/vr_system.cpp#L303-L310) ·
  [License](https://github.com/df4l/FNVVR/blob/4bdc71e5319a905b601b58ce8e487c2a7a028d97/LICENSE).

- **OBVR v0.2.2, with newer source at `bee5442d`.** The project separates
  game/eye CPU scopes, GPU queries and compositor history. Its late-pose-wait
  experiment improved individual crossings in a 75 Hz stand-in, while
  whole-ride missed periods were 28 at baseline and 28/22 with the change.
  Windows 90 Hz samples show close predicted/waited pose agreement with the
  experiment enabled throughout. The Windows comparison establishes sampled
  pose agreement; cadence and comfort still need a control. Consider wait
  placement in CoJ only after a trace identifies a comparable stall. CoJ
  currently waits on its VR presenter.
  [Profiling design](https://github.com/Naragorn/OBVR/blob/bee5442d3fd89fcfc793f8cccf56f44da5a8fae2/docs/performance-profiling.md) ·
  [Stand-in recount](https://github.com/Naragorn/OBVR/blob/bee5442d3fd89fcfc793f8cccf56f44da5a8fae2/docs/late-pose-wait.md#L61-L85) ·
  [Windows observations](https://github.com/Naragorn/OBVR/blob/bee5442d3fd89fcfc793f8cccf56f44da5a8fae2/docs/performance-spec.md#L2387-L2433).

- **HaloCEVR 1.4.0, with source at `18603218`.** Direct comparator for opening
  shared D3D9 eye textures through D3D11, submitting two eyes and handling the
  desktop mirror separately. Its submission uses a flushing query loop and
  default pose submission. Compare the routing and ownership diagram while
  preserving CoJ's bounded queries, captured source pose and quarantine on
  uncertain retirement. The reviewed repository did not identify a project
  code license. Use as a design reference.
  [Shared textures](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/VR/OpenVR.cpp#L250-L294) ·
  [Submission and query](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/VR/OpenVR.cpp#L451-L502) ·
  [Mirror routing](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/Game.cpp#L442-L512).

For CoJ's first pacing comparison, start with a continuous representative
gameplay interval on the player recipe. Keep the existing per-eye wrapper
and Present/Submit associations. Compare optional bounded compositor timing
against that baseline at the same headset refresh and game resolution. Record
missing timing observations as gaps. Compare app repeats, compositor drops or
reprojection, and capture age before deciding which stage to investigate.
[Pacing evidence](../VALIDATION.md#distribution-and-pacing).

## Chrome Engine 5 — Call of Juarez: Gunslinger VR

**Senatauro, source `c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d`
(19 October 2026), MIT.** Reviewed on 30 November. The repository changelog
reaches 0.1.5; its README still describes the early 0.1 test scope and Steam
1.0.5.0. The author reports Quest 3 / Steam Link testing and lists Windows as
untested. Gunslinger uses Chrome Engine 5, while our 2006 game uses Chrome
Engine 3. This is a particularly useful independent architectural comparison;
native addresses, vtables, layouts and ownership must be established separately.
[Source tree](https://github.com/Senatauro/coj-gunslinger-vr/tree/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d) ·
[README](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/README.md) ·
[Changelog](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/CHANGELOG.md) ·
[MIT license](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/LICENSE).

| Area | Source observation | Application to CoJ (2006) |
| --- | --- | --- |
| G3 — graphical HUD | The native sprite flush occurs after both eyes. The mod redirects the matching queue to a transparent texture, invokes the original flush once, restores RT0 and viewport, and uses an OpenVR overlay. Full-screen fade is treated separately. | High-value precedent for the existing native sprite/flush research. Correlate actual draw RT0, queue/owner and eye exit first; verify alpha, coverage, target lifetime and every restoration result before enabling redirection. Preserve essential text and authored fade behavior. |
| Stereo history and effects | Each eye restores its own previous renderer state, restores the common sun-glow value and resets the view-rendered flag before invoking the full level renderer. RT0 is copied at wrapper exit, including when it is an intermediate target. | Compare per-eye temporal state, render-once flags and current render-target identity if flicker or asymmetric effects recur. The existing wrapper and pose/device evidence remain authoritative. Do not copy offsets, disable effects globally or reopen closed flicker monitoring without a recurrence. |
| G4 — transport and cadence | DXVK 3.1.1 exposes D3D9 textures as Vulkan images. The mod transitions layouts, flushes rendering commands, serializes access to the submission queue and submits both images to OpenVR. Explicit and implicit timing paths gate rendering on successful WaitGetPoses. | A possible separate D3D9/Vulkan renderer experiment. First finish representative pacing on the existing D3D9Ex/D3D11 route. A future comparison needs identical optics, fresh-pair age, repeat/drop tails, reset and image lifetime evidence. The upstream default-pose submissions and queue flush are insufficient proof of CoJ retirement or a performance gain. |
| Tracking and turning | Recenter keeps a tracking origin and yaw reference; turning adjusts the horizontal origin about the HMD pivot to preserve camera position. SteamVR tracking-origin reset events invalidate calibration. | Compare neutral pivot and origin-change test cases with Penumbra and CoJ's shared tracking policy. A camera pivot does not establish a native lower-body turn animation or foot contact. |
| Cinematic and lifecycle | The scene/theater transition hides or shows the overlay, clears the last submitted frame when leaving scene mode and optionally requests recenter. Explicit timing retries pose failures with backoff; Quit disables its VR path. Video playback has a separate frame-limit exception because the author observed audio starvation. | Measure scene/overlay ownership, stale eye rejection, native cinematic reference and audio cadence independently. Upstream restart instructions require restarting the game after SteamVR; they do not prove the pending CoJ Quit/relaunch gate. |
| Audio | A native listener hook compares its forward direction with the tracked head and logs position/direction error while forwarding the original arguments. | A concrete precedent for the existing observation track: seek the CoJ audio-only boundary and measure head/listener error before considering an override. |
| Diagnostics | Synthetic HMD pose, scripted controller input, numbered eye/desktop/HUD screenshots and a separate eye comparison script allow testing without a visor. | Compare deterministic capture scenarios with the existing evidence tools. Preserve explicit run/build/pose/device correlation and alpha when capturing HUD images. Synthetic images cannot accept a headset gate. |
| Distribution | The installer creates a separate game directory using hard links when possible, preserves VR options and adds a Steam shortcut. The public README describes an untested Windows installer. | A useful optional packaging reference for a future isolated player copy. Hard-linked originals share content; any edited file requires independent storage and verified identities. Retain the current reversible staging and installer contracts. |

Source locations at the reviewed commit:

- [HUD capture and fade probe](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/vr.cpp#L513-L611).
  The 16x16 alpha coverage probe uses `GetRenderTargetData` on the current
  frame and reads an older slot; this is not proof of asynchronous GPU readback.
  The implementation also does not qualify every target/viewport operation
  before forwarding the flush. Treat the approach as a design precedent, not
  a drop-in transaction.
- [Stereo eye loop](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/stereo.cpp#L372-L465) ·
  [Timing and submission](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/vr.cpp#L389-L511) ·
  [DXVK interop](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/dxvk_interop.h).
- [Tracking pivot](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/pose.cpp#L56-L83) ·
  [Audio listener](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/player.cpp#L643-L658).
- [Capture and scripted tests](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/src/mod.cpp) ·
  [Eye comparison](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/tools/eyediff.sh) ·
  [Windows installer](https://github.com/Senatauro/coj-gunslinger-vr/blob/c6e9cd73ff79e30cb17dbf3f3882fc2e9dbe814d/dist/install-windows.cpp).

The author's [public test announcement](https://www.reddit.com/r/virtualreality/comments/1x9e2wk/call_of_juarez_gunslinger_vr_v01_need_help_with/)
reports intermittent glove glitches, position-dependent cutscene triggers and
problems displaying multiple equipment models. The source README also lists
occasional eye desynchronization and incomplete campaign scripting. These are
useful regression scenarios for CoJ's existing equipment-owner and cinematic
gates. A later public [holster preview](https://www.reddit.com/r/flat2vr/comments/1y7gv1t/call_of_juarez_gunslinger_vr_mod_body_holsters/)
was indexed, but the full thread could not be retrieved and its implementation
was not verified in the reviewed source. Do not infer a shared author or a
released feature from the preview alone.

**Independent engine research (AuthBits, `85fc4df6e6fff7ff011115d99888356c2e7a025d`,
25 August 2026).** The static dossier identifies Chrome Engine 5, a Windows
x86 D3D9 renderer, console/cvar infrastructure and native NVIDIA 3D Vision
symbols. Camera delivery and runtime thread ownership were still unverified;
the stereo symbols alone do not prove a reusable VR path. Useful for future
Gunslinger recon and for comparing engine lineage, with no transfer of native
contracts from this static evidence.
[Engine dossier](https://github.com/AuthBits/coj-gunslinger-vr-engine-research/blob/85fc4df6e6fff7ff011115d99888356c2e7a025d/ENGINE-DOSSIER.md).

Prioritize the HUD comparison when the current G3 evidence prerequisites are
met, then consider the audio and pacing observations in their existing tracks.
This source review did not execute either external mod, copy upstream code or
establish a new CoJ validation verdict. Retain upstream MIT notices if code is
adopted later, and keep native game material under its existing ownership.

## Selective follow-up

- **Godot XR Tools 4.5.2 (MIT).** Explicit primary/secondary grab points and
  hand roles are design references for acquisition, retention and release.
  Any CoJ support or loading contact still requires measured weapon-local
  geometry and current native phase.
  [Grab points](https://github.com/GodotVR/godot-xr-tools/tree/6c6189bdfcdf855052ef1aeb9f3e0ec4c7a7eb60/addons/godot-xr-tools/objects/grab_points).
- **Half-Life 2: VR Mod.** The Steam Frame update provides shipped UX
  comparisons for loading screens in VR and cadence. The project FAQ still
  describes future source availability, so the documentation is evidence for
  observable behavior. [Team announcement](https://store.steampowered.com/news/app/658920/view/1839676055898513) ·
  [Source FAQ](https://halflife2vr.com/faq/#will-you-make-the-source-code-for-hl2vr-available).
- **RDRVR v0.8.16.2.** The 29 November hotfix reports a third-party overlay
  re-entering the mod's input wrapper. It is a reason to keep secondary
  owners visible in CoJ's lifecycle evidence and preserve foreign
  replacements during restoration. Attribution of the CoJ factory failure
  still requires its own receipt.
  [Release](https://github.com/Disonomouss/RDRVR/releases/tag/v0.8.16.2) ·
  [Change set](https://github.com/Disonomouss/RDRVR/commit/fc3dfde4f0fcb7adf66c2ba03630de09ddf2816e).
- **Cyberpunk VR Port 0.2.6.** The 29 November release reports independent
  player/NPC pose handling and a fix that preserves the held-item grip pose
  during finger tracking. Compare owner precedence when analyzing CoJ's
  support-hand fit. Its separate Neural Rendering path and engine stereo are
  platform-specific release reports. CoJ's DirectNR remains deferred.
  [Release](https://github.com/dariulone/cyberpunk-vr-port/releases/tag/0.2.6).
- **BannerlordVR v0.3.5.** The November 26 changes since the previous pin were
  README and changelog. Retain its bounded hand-relative rein reference as a
  comparison for observing continuous mounted intent. CoJ must measure its
  own native cached steering, actor displacement and camera yaw.
  [Change set](https://github.com/NotLooky/BannerlordVR/compare/a5d48db79e5b06f19ab41673eeadb80438184844...69be709201e62edd8ed890771887566f4d2f7984) ·
  [Rein source](https://github.com/NotLooky/BannerlordVR/blob/69be709201e62edd8ed890771887566f4d2f7984/managed/BannerlordVR/VR/VrRein.cs).
- **FarCry2VR v1.0.4.** The change since the 25 November pin concerns release
  documentation and credits. The x86/x64 DLSS transport remains a reference
  for the deferred path. CoJ still needs its own game-source motion and
  material masks, presentation authority and net performance evidence.
  [Change set](https://github.com/Braxusx/FarCry2VR/compare/49d54706f2bad7a5ee3ccd3a35790d58559a11cf...6415ba7c746af174d47c783b8356d4bed8aeaa91) ·
  [DLSS implementation](https://github.com/Braxusx/FarCry2VR/blob/c6bc74c370a0e32edf3c7227f2519fd8f199ab74/mod/src/dlss_fc2.cpp).
- **JKXR and OpenMW-VR.** Their frame timing and swapchain lifecycle are
  references for the separate OpenXR track. The current D3D9/OpenVR path
  already has its own device and frame-lease boundaries.
  [JKXR frame timing](https://github.com/Team-Beef-Studios/JKXR/blob/9c0967a070a8251079023bde08ef9309cd6cde3f/Projects/Android/jni/OpenJK/JKXR/windows/TBXR_Common.cpp#L1022-L1040) ·
  [OpenMW-VR swapchain](https://gitlab.com/madsbuvi/openmw/-/raw/c87d820cdcfdee4aa6406710587cdd536b087eb8/components/xr/swapchain.cpp).

See [reuse and attribution](../../COPYRIGHT_AND_REUSE.md) before adopting
upstream implementation. This review adds references and verification ideas
to the existing technical plan.
