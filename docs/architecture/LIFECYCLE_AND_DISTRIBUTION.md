# Lifecycle and distribution contracts

[Architecture](../ARCHITECTURE.md) · [Validation](../VALIDATION.md)

## Evidence and lifecycle

The startup-only `frameLumaProbeEnabled` diagnostic is renderer-owned and off by
default. It reads native per-eye RT0 and desktop source points into private tiny
surfaces without rebinding native render state. Correlated raw RGB statistics
are evidence of sampled content, not a flash cause, photometric measurement or
performance acceptance. Queries poll without flush/spin; unsupported readback
disables only the diagnostic stream. Its resources release before Reset/ResetEx
attempts, device replacement and shutdown. It does not change rendering effects
or the ordinary stereo/interaction paths. Binding-census collection is a separate
diagnostic and is not required for this pixel investigation.

When enabled, the matching D3D9 Present route can carry the exact producer
rejection from the submission callback. Missing capture authority, changed
presentation ownership, source authorization, producer EndFrame failure and
queue registration are distinct receipts. The route retains its original
frame, pose, device, generation and thread checks. OpenVR delivery and the
pixels the operator saw require their own evidence.
The offline luma analyzer can associate a route with one later presenter upload
and successful native OpenVR Submit calls when frame/pose, device generation,
reset epoch and log order are unambiguous. Ambiguous or malformed presenter
observations disable that association while retaining native pixel analysis.
Matched Submit sequences must increase in log order. Each upload permits at
most one `new` receipt, preceding any `repeated` receipts. Sparse legacy logs
may retain repeated-only observations. Tagged Submit receipts must describe
the first successful new submission for the published pair.
Submission success is an API receipt, not proof of compositor display.

The exact pre-DestroyGame import boundary stops producers/restores hooks, joins the
presenter, drains pending GPU copies, releases capture resources and forwards
native destruction once. Atexit is too late for worker cleanup and only reports
incomplete shutdown without COM/GPU/thread work. [Shutdown contracts](../research/COJ_SHUTDOWN_BOUNDARY.md)
retain exact hashes/RVAs, ownership and final-counter requirements.

Steady-state GPU queries do not wait. Shutdown alone permits a bounded completion
barrier; failed drains retain quarantine without signaling completion, including
after bridge/session destruction. Final GPU/
proxy summaries must be unique and agree on copied/completed totals, zero pending
copies/abandoned leases and full published-lease reclamation.

A thin exact-game render-hook SEH filter optionally records the first escaping
access/in-page fault: run/build/process/frame identity, actual exception and
access addresses, module/RVA, registers and a bounded stack. Fixed storage and
direct file writes avoid telemetry locks and renderer/JNI mutations. It always
continues native exception search; no process-wide handler, suppression or
recovery is installed. This diagnostic boundary is host-tested, not a crash fix.
Collection admits only a bounded report matching the owned native start/run/build
and process. Recollection preserves previous reports outside the current package
before rebuilding its hash inventory; rejected/absent reports cannot leave an
uninventoried ZIP member. An unstarted run needs no runtime folder. Ordinary
collection, native failure and operator/visor acceptance remain separate facts.

The exact adapter preserves the scheduler's ambient current-level binding around
injected UI navigation and pre-shoulder gameplay dispatch. Before returning from
that dispatch, a cleared binding can resume only the captured level under the same
game singleton and fresh active-list membership. Foreign contexts, removed levels
and failed checked writes reject before this frame's body/eye transactions; neither
menu ownership nor inventory is changed. Native render continuations stay unchanged.
The [camera research](../research/COJ_CAMERA_PATH.md#ambient-current-level-context)
records the native null-dereference boundary and host-only verification limits.

Raw videos/logs/dumps and run metadata belong under ignored local evidence and may
be removed once their durable conclusions are captured in source, tests and focused
research. Active staging/recovery journals and their original backups must remain
intact. Cleanup cannot substitute for finish or promote a physical gate.

The diagnostics-owned `analysis/validation-result.json` persists the canonical
native-stereo verifier outcome (`pass`, `fail`, `inconclusive`), rejection reason,
source/build/run identity, validation profile and requirements. Input hashes bind
the exact log, run/staging/build manifests, deployed files and verifier tools.
The verifier writes its result on success, early startup return and rejection;
collection rejects an executed result if its inputs changed. Collection without
verification records `inconclusive`, never a telemetry pass.

The evidence manifest inventories the result and build manifest and exposes the
telemetry outcome separately from runtime completion. Optional run-local
`operator-observations.json` is independently inventoried and cannot alter that
outcome. Successful collection/restoration preserves canonical rejection;
`headsetAcceptance=not_evaluated` prevents automatic promotion of a physical gate.
A retained unstage journal routes `finish` directly to restoration recovery,
even if stage state remains; retries preserve the original verdict and package
instead of revalidating partially restored inputs.

## Public distribution

`tools/package_release.ps1` builds/tests the Win32 OpenVR path and packages an
explicit file allowlist with a complete SHA-256 inventory. Dependency identities
live in `release/dependencies.lock.json`: portable isolated Python, the x86
OpenVR DLL and the official Microsoft-signed x86 VC++ redistributable. The player
uses Windows PowerShell 5.1 on x64 Windows; no compiler, Git, system Python or
dependency download is required. Game files are patched locally and never shipped.
Public build provenance records the actual Release/Win32 CMake recipe, including
OpenVR enabled, OpenXR disabled and the release linker flags, after checking the
build cache. Package preflight cross-checks the portable native manifest's source,
target, artifact roles, sizes and hashes against the verified package inventory
before installation recovery. Older prealpha.7 manifests retain compatibility.

`release/cojvr.ps1` owns the public install/session journal and calls the existing
exact-build transactional stage/unstage boundaries. Updates restore originals
before deploying a replacement; failure retains recovery data or restores the
original game. Game ownership and the closed-game check are revalidated under
the public mutation lock. Stable and pre-alpha packages share the version
contract of the inventory and installation journal, including recovery from
prealpha.7. Default Install/update enables manual reload on fresh installs
and preserves the installed choice on upgrades. `release/cojvr-gui.ps1` provides
a Windows PowerShell 5.1/WinForms graphical front end: Steam AppID 3020
discovery through registered Steam roots, `libraryfolders.vdf` and
`appmanifest_3020.acf` (`installdir`), including moved libraries and renamed
install directories. GOG discovery uses the original product's registered and
default locations; custom/offline locations remain selectable with Browse.
The shared exact-executable catalog owns edition and matching Data0 hashes;
engine and code originals must also match before mutation. The installer derives
the explicit experimental GOG staging option from that admitted identity. Both
editions use the same payload and transactional restoration; unknown or mixed
originals fail closed. This is experimental compatibility of the tested GOG build,
not a second fully supported campaign/hardware target.
Discovery checks for `CoJ.exe` and `ChromeEngine3.dll`,
deduplicates detected paths and allows choosing between multiple installs,
explicit rescanning, editing the game path or browsing. Detection is read-only;
the install transaction still requires exact SHA-256 game identity. The GUI
also provides package verification, install/update, session preparation, status, local
diagnostic ZIP and uninstall/recovery. It runs a bounded, encoded invocation of
the existing `cojvr.ps1` actions in a child PowerShell process and displays the
output without blocking the window. `CoJ-VR.cmd` opens the GUI with no arguments;
explicit arguments continue to use the scripted launcher. The GUI preserves
the SHA-256 game admission, journal, backup/restore and manual game/SteamVR
lifecycle because these remain owned by the CLI transaction implementation.
When opened from a recognized source checkout, GUI actions use the repository's
`tools/cojvr_source_action.ps1` bridge. It prepares a local player package from
the existing provenance-checked native Release build, verifies its inventory
and invokes the same packaged backend. A SHA-256 cache key covers current
installer/patcher inputs, build manifest and native artifact bytes; every reuse
revalidates the player inventory. Package creation has an exclusive lease and
rejects linked or incomplete destinations. The original build provenance is
retained; local dirty packages are not public releases. A missing native build
requires the development build workflow. Incomplete player ZIPs never gain a
source fallback. Preference-only saves need no package generation.
Child streams are formatted to UTF-8 text before redirection, with explicit
exit-code forwarding and a retained process handle. Built-in utility/security
modules are selected from the Windows PowerShell host, independent of an
inherited PowerShell 7 module path.
The window groups the six actions separately from startup resolution and the
advanced reload installation choice. Resolution offers Preserve, Auto, 75%,
100%, 125% and explicit manual per-eye dimensions, persisted through the
existing `ConfigureResolution` backend; changing the selector alone has no
effect on a running game. Its Western presentation uses parchment/leather/copper
colors and an original, runtime-drawn GDI+ frontier scene (sun, mesas, windmill,
cactus), with distinct Install and Uninstall treatments. No copyrighted game
image is packaged. Host integration covers all backend actions against an
isolated exact-game copy, including updates, resolution persistence, recovery
and byte-exact uninstall. WinForms inspection and operator use remain distinct
from physical gameplay validation.
The GUI's advanced On/Off choice changes manual reload only through the same
transactional Install/update path while the game is closed;
explicit noninteractive `-ManualReload:$false` remains available. All explicitly saved resolution
preferences survive updates. Input manifests bind
every referenced controller JSON, preserving legacy Sense-only restoration.
Additional bindings are experimental, independent of physical acceptance.

Install enables ordinary stereo, independent hands, native torso/legs and physical
Hands combat alongside manual reload, and prepares the first session. PrepareSession
retains that installed feature set without repatching archives, rotates prior outputs
into local evidence and assigns a fresh correlated run/stage identity. For queried
profiles the user starts SteamVR manually before either preparation, then starts
the game manually afterward. Launcher option 9 exposes startup and per-profile
pause/save-menu controls. Only video settings paths may admit recognized Cloud
Files provider reparse tags; junctions, symlinks and unknown tags still reject,
including ancestors of missing destinations and journaled recovery targets.
Game/package/backup paths retain the strict rule. This is host-tested path
compatibility, not physical OneDrive synchronization acceptance.

The v1.0.0 installer activates Schofield motion and Winchester receiver loading
when manual reload is installed. Dynamite motion and revolver flourish are
independent of that selection. The step-driven leg overlay and diagnostic
probes remain source-only staging choices. A local distribution may
use a separately supplied texture overlay on a clean exact-build game; it does
not change the player ZIP's provenance or installer ownership. Keep the texture
overlay, saves and preferences independent of the mod package and preserve them
through mod updates and uninstall.

The public launcher leases each affected `Video.scr` using an exclusive adjacent
`.cojvr.lock` file. It acquires video leases in path order before the game
directory lease, and rechecks the recovery target under both. The persistent
`.cojvr-owner.json` contains the absolute game directory and the original video
SHA-256. Install claims it before deployment and keeps it through session
preparation and update recovery. A different game can use a different video
file concurrently. Owner cleanup requires the original video hash. An abandoned
record can be replaced only if the original bytes match and the owner directory
is accessible with no install, stage or video recovery state. The empty lock file
stays in place for subsequent runs. Hard-linked targets and short leaf aliases
are refused because they can bypass path-keyed ownership. Legacy launchers do not
participate in video ownership. Recover or update any existing legacy install
before adding another installation that uses the same settings.

Video recovery publishes the pending phase of its schema-1 journal before
copying the backup. It flushes the copy and publishes it atomically before
admitting video writes. Pending recovery only cleans up when the current file
still matches the recorded original. A partial, mismatched or ambiguous copy
stays available for recovery. A legacy backup with no journal requires an
explicit known target with byte-identical contents. Session video restores to
the install baseline first, then deployment and baseline recovery proceed.
Manual reload retains its On/Off installation capability and a separate persisted
Options > Game intent. The runtime selector and safe active-ownership cancellation
have host coverage; live switching, recovery and native widget readability remain
separate physical gates. An independent game-local retry record retains the
launcher choice across a failed update and clean rollback. It carries no
installation ownership and clears after a successful install or uninstall.
Theater stays the cinematic default; the rejected
independent eye RT prototype and investigation probes remain off. Community
reports use a bounded text
allowlist, record omissions and truncation, and include the matching startup
identity when it is available in the bounded scan. They redact common local
paths and the persisted recovery target. The player inspects and shares reports
manually.
Status and reports distinguish the launcher source from the installation journal's
recorded version, commit and build identity. These recorded identities do not
establish which binary actually executed; canonical run correlation remains separate.
They do not replace canonical `vr_test.ps1 prepare`/`finish` acceptance evidence.
The GitHub release workflow produces an unpublished draft in the requested
stable or pre-alpha channel. The stable release requires the campaign and
distribution acceptance gates in Validation.
