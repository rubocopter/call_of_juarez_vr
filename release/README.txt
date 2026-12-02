Call of Juarez VR 1.0.0 - Windows player package
Windows 10/11 x64, D3D9/OpenVR

The maintainer completed the original Steam campaign from start to finish using
PS VR2 with Sense controllers through SteamVR. This is the campaign-tested
configuration. The exact GOG build and the other shipped controller profiles
are experimental.

PLAYER GUIDES

- GAMEPLAY_GUIDE.md walks through the gestures, weapons, duels and traversal.
- CONTROLLER_PROFILES.md lists the five shipped SteamVR layouts and how to reset
  or change bindings.
- RELEASE_NOTES.md records what changed and the evidence limits.

REQUIREMENTS

- Windows 10/11 x64 and system Windows PowerShell 5.1.
- Your own original Call of Juarez (2006). Use the game's D3D9 launch option.
  The installer admits the recognized Steam build and an experimental exact GOG
  build. It checks the original executable, engine and archives by SHA-256.
- SteamVR, a PCVR headset, its PC drivers and GPU drivers. In Virtual Desktop,
  select the SteamVR route for the session.

The game and headset software are separate downloads. The ZIP bundles isolated
Python x64, the x86 OpenVR runtime library and the x86 VC++ redistributable for
offline installation. See THIRD_PARTY_NOTICES.txt for credits and licenses.
SOURCE_COMMIT.txt identifies the GPL-covered source corresponding to this ZIP.

INSTALL / UPDATE

1. Extract the complete ZIP anywhere. Keep its folders together.
2. Back up your saves. For a fresh game installation, run the original game
   once in D3D9 to create its settings, then close it.
3. Start SteamVR manually BEFORE Install/update for Auto/percentage profiles.
   Auto is the default when no resolution preference is saved.
4. Double-click CoJ-VR.cmd to open the graphical installer. It looks for the
   original Call of Juarez (Steam AppID 3020 or registered GOG installation), including additional Steam
   libraries and a different install-folder name recorded in its Steam manifest.
   If several installations are found, select the intended folder from the game
   directory dropdown. Use Find game to scan again, or Browse if no folder is
   detected. A folder containing CoJ.exe and ChromeEngine3.dll shows a green
   status hint; this is only discovery, and installation still validates the
   exact supported game build before changing any game files.
   Click Verify package, then Install / update. Ordinary stereo, independent
   hands, native torso/legs and physical Hands combat are enabled. Manual reload
   starts on for new installations; updates retain the installed on/off choice.
   The Western-style header depicts a drawn frontier landscape; the package does
   not include original game artwork. All six actions run in the same window,
   with progress and command output shown below the settings. The installer
   does not start SteamVR or Call of Juarez for you.
5. Installation prepares the first session using the saved resolution profile.
   To change it, select Preserve, Auto, 75%, 100%, 125% or Manual (per-eye
   width/height) under Resolution, then click Save resolution choice. Click
   Prepare play session with the game closed to apply the newly saved profile.
   No extra preparation is needed if you keep the profile used at installation.
   Start and close the game and SteamVR manually. Avoid switching desktop focus
   while playing: the original game can crash when it loses focus.

Before EVERY subsequent play session, close the game and click
Prepare play session. This creates a fresh diagnostic identity and applies the
saved resolution profile for that play session. It retains the installed feature
set without repatching game archives. Start SteamVR manually before preparation
for Auto/percentage profiles, then start the D3D9 game manually.

If SteamVR quits during a VR session, close Call of Juarez normally. Start
SteamVR again, prepare a fresh session with the game closed, then relaunch the
game in D3D9 mode.

Two game folders can share the same original Video.scr in Documents. Recover
or uninstall the current owner before installing the mod in the other folder.
If you are updating a legacy package, do this before using a second game folder
with the same settings. Keep all backups if a video recovery reports a hash
mismatch or an unknown destination.

MANUAL RELOAD

In the installer, Advanced > manual reload installation mode offers Keep current,
On (motion-controlled reload) and Off (conventional native reload). With the game
closed, select the desired choice and click Install / update to apply and prepare
the session. Changing the dropdown alone does not change the installation.
Tracked head/body, independent hands and physical melee remain enabled.
Ordinary updates preserve the installed choice, and Prepare session respects it
without repatching the archives. Start SteamVR first for Auto/percentage profiles.
If an update returns to the original game after a failure, Keep current uses the
saved choice on retry. Choose On or Off to change it before retrying.
In the game, Options > Game > VR manual reload offers Install default,
Off and On (Spanish: Según instalación, No, Sí). Install default follows the
installed choice. Off requests conventional reload. On requires the manual
reload files installed. Select OK to apply and save. If a particular reload
blocks progress, use Off and reload with the normal Reload input. To disable
the installed feature, set Advanced > Off and run Install / update again.
The gameplay guide has the steps for each supported reload family.

IMAGE RESOLUTION

The mod currently captures each eye at the game's own D3D9 render-target
resolution. SteamVR supplies headset optics, but increasing SteamVR's render
resolution percentage alone does not increase native game detail or make the
game render at SteamVR's recommended per-eye resolution.

Close the game, save the resolution choice in the graphical installer, then click
Prepare play session to apply it.
Auto is used only when no preference is saved. Every explicitly saved choice,
including Preserve and Manual, survives updates. Preserve retains the selected
game size. Auto/100% use the SteamVR helper's recommended per-eye extent, NOT
panel-native pixels. Other experimental choices are 75%, 125% and Manual
width/height per eye. Percentages scale pixel count: 75% uses sqrt(0.75) on each
recommended axis. If the helper is unavailable or caps are incompatible, the
selected game size is preserved with a visible explanation. Profile intent stays
saved; the next preparation retries Auto/percentages. SteamVR must already be
running for those profiles; Manual needs no recommendation.
The query helper's application scaling equivalence to the game remains unqualified.

The existing engine renders at the applied native size; no upscaler is added.
Menu/theater sources also change. Dimensions are fixed for the session;
saving a profile never resizes a running game. Higher sizes can increase GPU and
32-bit game memory use. Caps do not qualify total memory or every headset.
Manual 2804x2860 per eye is the accepted local PS VR2 reference: repeated
operator tests report sharper detail, correct stereo and no perceptible
performance issues in the exercised scenarios, with prior measured native
raster/capture/output dimensions. It is not a universal default or sustained
performance guarantee. Inspect the reported applied size; configured dimensions
alone do not prove actual eye raster.

Optional native Options > Game controls add sharpening, diagonal-edge smoothing,
contrast, saturation and gamma on fresh native stereo images, plus Off/Mild/Strong
mounted peripheral comfort. Effects default off. Menu layout, image quality,
comfort and sustained cost have host tests only. Theater and VR overlays are
outside the spatial filter pass. DLAA/DLSS selections save a request but keep
native rendering active; there is no integrated game reconstruction or measured
performance gain. Save the launcher resolution choice and prepare a session:
the native menu's saved render-scale request does not replace that profile.

Profile intent persists across update/uninstall, independently of cinematic
preferences. Each preparation restores the prior session override first.
Uninstall/recovery restores the session and installation video originals in order;
intervening game/user edits are retained in verified adjacent conflict copies.
Retain recovery journals and backups on errors. Avoid live resolution changes.

If a protected game folder causes Access denied, right-click CoJ-VR.cmd,
choose Run as administrator and retry the operation.

Redirected Documents folders, including OneDrive provider folders, are accepted
for Video.scr when their reparse metadata belongs to the Windows Cloud Files
family. This exception applies only to video settings. Symlinks, junctions,
unknown reparse types and linked deployment/package/backup paths remain rejected.
The error identifies the offending path component and tag. Keep recovery journals
and backups when a path check fails; restore the expected path before recovery.
Coverage uses simulated cloud tags and real junction/rollback sandbox tests;
live OneDrive operation has not been validated.

To update, extract a newer complete ZIP and choose Install/update again.
There is no auto updater. All explicit resolution preferences persist, as does
the installed manual reload on/off choice. Use Advanced > Off/On and Install / update to change reload safely;
advanced noninteractive Install also accepts -ManualReload:$false or
-ManualReload:$true. Prepare session retains the installed choice.
Retain installation backups and recovery
data until uninstall has succeeded. Do not remove them to bypass an error.

VERIFY / STATUS / DIAGNOSTICS / UNINSTALL

Verify package checks package files and the matching native build identity and
artifact inventory without preparing a session. Installation
status displays the package version and source commit alongside the recorded
installation version and source commit. Save diagnostics creates a local ZIP;
it does not upload it. Close the game before choosing Uninstall to restore
the installation's original files. If restoration fails, preserve the backups,
recovery data and error output, then generate diagnostics and report the issue.
Normal shutdown has scoped acceptance; arbitrary crashes, device loss and
recovery across all campaign contexts are not validated.

COMMAND LINE (from the extracted ZIP root)

Replace the example game path with your Steam or GOG game directory:

powershell -NoProfile -ExecutionPolicy Bypass -File .\cojvr.ps1 -Action Install -GameDirectory "C:\path\to\Call of Juarez"
powershell -NoProfile -ExecutionPolicy Bypass -File .\cojvr.ps1 -Action Uninstall -GameDirectory "C:\path\to\Call of Juarez"
powershell -NoProfile -ExecutionPolicy Bypass -File .\cojvr.ps1 -Action Diagnose -GameDirectory "C:\path\to\Call of Juarez"
powershell -NoProfile -ExecutionPolicy Bypass -File .\cojvr.ps1 -Action Status -GameDirectory "C:\path\to\Call of Juarez"
powershell -NoProfile -ExecutionPolicy Bypass -File .\cojvr.ps1 -Action Verify
powershell -NoProfile -ExecutionPolicy Bypass -File .\cojvr.ps1 -Action PrepareSession -GameDirectory "C:\path\to\Call of Juarez"

Run PrepareSession with the game closed before every play after the first.
Verify checks package files; it does not establish game/headset compatibility.
Fresh Install enables manual reload; default updates preserve its installed
choice. Advanced noninteractive Install accepts -ManualReload:$false or
-ManualReload:$true to change it explicitly; menu option 8 provides the same choice.
In the graphical installer, Advanced > On/Off and Install / update is the
equivalent action; the old numbered menu remains available with
powershell -File .\cojvr.ps1 -Action Menu.
PrepareSession keeps the installed feature set and does not repatch archives.
These are package-root commands; release\cojvr.ps1 is a source-repository path.

KNOWN LIMITATIONS

- The Steam campaign was completed on PS VR2 Sense. Other headsets, controller
  layouts, runtime bridges and the exact GOG edition have limited coverage.
- Use Theater if an immersive cutscene or its subtitles are hard to read.
  Native blocking tutorials may still show PC keys. Use CONTROLLER_PROFILES.md
  to find the corresponding VR input.
- Manual reload is optional. Some exact variants, dual Schofield timing and
  the alignment between the scoped reticle and impact can vary. If a gesture
  blocks play, switch to conventional reload as described above.
- If the game stalls or crashes at high resolution, try Preserve or a lower
  startup profile. Keep the desktop game window focused. Device loss and
  SteamVR interruption recovery have limited coverage.
- Physical crouch and stick locomotion are available. The experimental
  step-driven leg animation, OpenXR/VDXR, D3D10, and game DLAA/DLSS reconstruction
  are outside this player release. Bound in Blood and Gunslinger are different
  games.

REPORTING

Inspect the local diagnostic report for private paths or other personal data
before manually attaching it to a GitHub bug issue. Include the package version,
chapter/checkpoint, headset, controllers, GPU and reproduction steps.
report.json records the launcher source commit and the identity from the
installation journal when available. These identify recorded revisions, not
proof of which binary ran. It also lists unavailable or truncated attachments. Do not
attach saves, memory dumps or unrelated personal files without reviewing them.
https://github.com/rubocopter/call_of_juarez_vr/issues/new?template=bug_report.yml

PACKAGE CONTENTS

CoJ-VR.cmd, cojvr-gui.ps1, cojvr.ps1, README.txt, RELEASE_NOTES.md, THIRD_PARTY_NOTICES.txt,
LICENSE, COPYRIGHT_AND_REUSE.md, SOURCE_COMMIT.txt, GAMEPLAY_GUIDE.md,
CONTROLLER_PROFILES.md, payload\, tools\,
dependencies\ and release-manifest.json.

Unofficial project; not endorsed by Techland, Ubisoft, Valve or Sony.
Original project code is GPL-3.0-or-later; see LICENSE and COPYRIGHT_AND_REUSE.md.
Bundled dependencies retain their own terms in THIRD_PARTY_NOTICES.txt.

Steam / GOG selection
---------------------
The folder list detects Steam libraries and GOG registered/default locations.
If both copies are present, select the intended folder; Browse also accepts a
custom/offline GOG location. The installer verifies the original executable,
engine and archives by SHA-256 before changing files, then selects the matching
installation path automatically. Folder names and store labels are not trusted.
GOG compatibility is experimental, limited to the exact tested build; it does
not establish full campaign or hardware support. Both editions use the same VR
payload and reversible workflow. No game or SteamVR process is started for you.
