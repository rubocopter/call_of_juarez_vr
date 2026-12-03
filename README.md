<p align="center">
  <img alt="Call of Juarez VR" src="assets/CoJ-VR.png" width="100%">
</p>

<p align="center">
  <a href="https://github.com/rubocopter/call_of_juarez_vr/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/rubocopter/call_of_juarez_vr?style=flat-square&amp;label=release"></a>
  <img alt="Windows" src="https://img.shields.io/badge/platform-Windows-0078D6?style=flat-square">
  <img alt="SteamVR" src="https://img.shields.io/badge/VR-SteamVR-1a9fff?style=flat-square">
  <a href="LICENSE"><img alt="GPL v3+" src="https://img.shields.io/badge/license-GPL%20v3%2B-blue?style=flat-square"></a>
</p>

<p align="center">
  <a href="https://ko-fi.com/onitaku"><img alt="Support development on Ko-fi" src="https://ko-fi.com/img/githubbutton_sm.svg"></a>
</p>

<p align="center">
  Created and maintained by <a href="https://github.com/rubocopter"><strong>rubocopter (Onitaku)</strong></a>.
  <br><a href="https://github.com/rubocopter/call_of_juarez_vr">Original project repository</a>
</p>

<p align="center">
  <strong>Step into the Wild West.</strong><br>
  The original <em>Call of Juarez (2006)</em>, rebuilt for stereoscopic VR,<br>
  tracked hands, physical combat and motion-controller interaction.
</p>

<p align="center">
  <a href="https://github.com/rubocopter/call_of_juarez_vr/releases"><strong>Download the VR mod →</strong></a>
  &nbsp;·&nbsp;
  <a href="#install">Install</a>
  &nbsp;·&nbsp;
  <a href="#how-to-play">How to play</a>
  &nbsp;·&nbsp;
  <a href="#limitations">Limitations</a>
  &nbsp;·&nbsp;
  <a href="docs/README.md">Technical docs</a>
</p>

> [!IMPORTANT]
> **Campaign release.** The maintainer completed the original **Call of Juarez (2006)** Steam campaign on **PS VR2 with Sense via SteamVR in D3D9**. The exact GOG build and the four other SteamVR profiles are experimental.

## What’s included

- Game-rendered stereo, tracked head and hands, physical crouch, stick movement and smooth or snap turning.
- Independent aiming, virtual holsters, two-hand long guns, physical bow drawing, melee and campaign-specific interactions.
- Sixteen exact manual firearm profiles, including the Schofield wrist gestures, Winchester side-port loading and Sawed-Off breech loading. Conventional reload is available in **Options > Game > VR manual reload**.
- Controller-driven menus, equipment wheel, HUD, subtitles and theater or immersive cinematics.

## Install

**[Download v1.0.0 for Windows](https://github.com/rubocopter/call_of_juarez_vr/releases/download/v1.0.0/CoJ-VR-1.0.0-windows-x64.zip)** · [Release notes and checksums](https://github.com/rubocopter/call_of_juarez_vr/releases/tag/v1.0.0)

Requires Windows 10/11 x64, the original supported game build, a PCVR headset, SteamVR, and D3D9 game mode. The player ZIP includes the installer and its dependencies; **the game is not included**.

1. Back up your saves and run the original game once in **D3D9**, then close it.
2. Extract the **release ZIP** (not GitHub's source ZIP) and open **CoJ-VR.cmd**.
3. Select the game directory and **Install / update**. Start SteamVR manually first if using Auto/percentage startup resolution.
4. Launch the game manually in **D3D9**. For subsequent sessions use **Prepare play session** in the launcher.

The installer provides startup resolution profiles, a manual-reload switch under **Advanced**, diagnostics and recovery. Virtual Desktop users must select its **SteamVR** route. The player ZIP includes instructions for updating and uninstalling. [Installation guide](release/README.txt).

The VR installer requires the original supported executable and game archives. Kuzja80 distributes the optional **Call of Juarez HD** texture pack separately. Its download page also describes an alternate executable, which is outside the VR installer's supported build list. [Original texture pack and permissions](https://www.nexusmods.com/callofjuarez/mods/1)

## How to play

The gameplay guide covers reloads by weapon, holstering, the bow, duels, climbing, horseback, Gatling and other campaign mechanics. The controller guide maps every default input for **PS VR2 Sense**, **Meta/Oculus Touch**, **Valve Index**, **Vive wands** and **Windows Mixed Reality**. Both guides are included in the player ZIP. [Gameplay and gestures](release/GAMEPLAY_GUIDE.md) · [Controller profiles](release/CONTROLLER_PROFILES.md).

### PS VR2 Sense quick reference

| Input | Default action |
| --- | --- |
| Left stick / L3 | Move / crouch |
| Right stick / R3 | Turn or context aim / Focus zoom |
| L2 / R2 | Left / right action or fire |
| L1 / R1 | Left-hand interaction / kick or mounted gallop |
| Square / Cross / Circle | Reload / jump / alternate fire |
| Hold Triangle | Equipment wheel |
| Create tap / hold | Objectives / recenter |
| Options | Pause / native movie skip when allowed |

## Limitations

- Scoped reticle alignment, some reload variants and some mounted or cinematic transitions have limited physical coverage.
- Other headset/runtime combinations have limited coverage. A Quest 3 player reported working gameplay and pause input in exercised scenes.
- The player renderer uses native stereo. Step-driven leg animation, OpenXR/VDXR, D3D10 and game DLAA/DLSS reconstruction stay outside the release. [Validation details](docs/VALIDATION.md).

## Maintenance

v1.0.0 concludes feature development. Future patches are reserved for reproducible issues that block campaign progress on other headsets. Include your headset, controls, chapter/checkpoint and the steps that reproduce the blocker. [Report a progression blocker](https://github.com/rubocopter/call_of_juarez_vr/issues/new?template=bug_report.yml) · [Compatibility report](https://github.com/rubocopter/call_of_juarez_vr/issues/new?template=compatibility_report.yml).

Diagnostics are local and shared only if you choose to attach a report. Review logs and remove personal information before sharing.

[Documentation index](docs/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Validation](docs/VALIDATION.md) · [Roadmap](docs/ROADMAP.md) · [Release history](release/RELEASE_NOTES.md) · [Contributing / agent workflow](AGENTS.md)

## Credits and licensing

**Original VR mod:** rubocopter (Onitaku), project direction, development and campaign testing, with AI-assisted development using OpenAI Codex. Thanks to community testers for compatibility feedback.

Third-party contributions include Valve OpenVR and CC0 cartridge artwork by loafbrr_1 and Pichuliru. Full provenance, dependency credits and license terms are recorded in [third-party notices](release/THIRD_PARTY_NOTICES.txt) and [copyright and reuse](COPYRIGHT_AND_REUSE.md).

Forks and redistribution are welcome under the applicable licenses. Preserve required copyright and license notices, identify modifications, and comply with corresponding-source obligations. Please distinguish unofficial modified builds from the original project and link back to this repository.

## Disclaimer

Unofficial community project; not affiliated with or endorsed by Techland, Ubisoft, Valve or Sony Interactive Entertainment. Game assets are not redistributed. Original project code is [GPL-3.0-or-later](LICENSE); see [reuse and attribution](COPYRIGHT_AND_REUSE.md) and [third-party notices](release/THIRD_PARTY_NOTICES.txt).
