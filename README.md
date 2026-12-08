<p align="center">
  <img src="docs/branding/rept-banner.svg" alt="RE:P.T. iOS — native compatibility fork maintained by MftFM" width="960">
</p>
<h1 align="center">RE:P.T. iOS</h1>
<p align="center"><strong>Native P.T. for iPhone and iPad — compatibility, performance and mobile usability.</strong><br>Maintained by <a href="https://github.com/mftfm">MftFM</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-0.1.12.1-777566?style=flat-square" alt="Version 0.1.12.1">
  <img src="https://img.shields.io/badge/iOS%20%2F%20iPadOS-18%2B-555555?style=flat-square" alt="iOS/iPadOS 18+">
  <img src="https://img.shields.io/badge/target-A14%2B%20%7C%20M--series-555555?style=flat-square" alt="A14+ and M-series target">
  <img src="https://img.shields.io/badge/ARM64-no%20CPU%20JIT-60826c?style=flat-square" alt="ARM64, no CPU JIT required">
</p>

<p align="center">
  <a href="https://github.com/mftfm/PT-iOSwos/releases">Downloads</a> ·
  <a href="#compatibility">Compatibility</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#graphics-and-performance">Graphics</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="docs/ios.md">Technical notes</a>
</p>

> **Latest release: [v0.1.12.1](https://github.com/mftfm/PT-iOSwos/releases/tag/v0.1.12.1)** — [CI build #99](https://github.com/mftfm/PT-iOSwos/actions/runs/48009935891) passed automated policy tests, iOS compilation and package checks. The exact unsigned IPA and SHA-256 checksum are published as a pre-release. Earlier fork builds were tested on **iPhone 13 mini (A15)** by MftFM. This exact binary still needs device regression testing; other models are intended targets, not confirmed results.

## 🎮 About the project

RE:P.T. is an unofficial native iOS compatibility fork of [IlieBanda/PT-iOS](https://github.com/IlieBanda/PT-iOS), itself based on [LoreanXavier/pt-pc](https://github.com/LoreanXavier/pt-pc) and Hallway Engine. It is not an emulator, a new game, or an official remaster. Its main goal is to make the existing port playable on more Apple devices, with a single IPA that adapts to the hardware instead of requiring a different build for each model.

The project started because the original port could not render correctly on MftFM's iPhone 13 mini. Early attempts produced a black screen even though sound, movement and interactions were working. The fork subsequently produced visible, playable gameplay on the same device.

The original renderer required Vulkan BC texture compression and used large combined image/sampler bindings. RE:P.T. negotiates BC support, decodes unsupported BC textures to RGBA and corrects descriptor bindings. These combined changes resolved the observed A15 failure; the exact contribution of each change is not isolated.

## ✨ What's included

| Area | Features |
| --- | --- |
| Compatibility | Native ARM64, BC1/2/3/5/7 fallback, corrected Vulkan texture/sampler bindings, no CPU JIT required |
| Performance | Device-aware graphics, adaptive resolution, GPU/process memory checks, bounded uploads, unused asset cleanup, pipeline cache reuse |
| Graphics | Performance/Balanced/Quality/Custom settings, Reduced/Standard/Fine textures, restored raster effects, up to 16x filtering when supported, optional MetalFX |
| Frame pacing | 20/30/60/90/120 FPS targets, display-aware ceiling, thermal and Low Power Mode protection, recovery after cooling |
| Controls | Native touch sticks, interact/back/zoom/pause, physical controllers, sensitivity and dead-zone settings |
| Interface | Direct Settings/FPS buttons, steady nonanimated FPS/resolution readout, actual versus requested resolution, separate Sound and Controls tabs |
| Reliability | Atomic settings writes, render allocation fallback, recoverable texture pressure, persistent preferences, optional diagnostics, automated build verification |

## Compatibility

**Requires iOS/iPadOS 18.0 or later. A14+ or M-series is the recommended hardware target, not a hardcoded model whitelist.** Runtime Vulkan features, available memory and thermal state determine whether the engine can start and which settings it can use.

| Device family | Status |
| --- | --- |
| iPhone 13 mini (A15) | ✅ Earlier fork builds device-tested by MftFM |
| iPhone 12 / 12 mini / 12 Pro / 12 Pro Max (A14) | Intended compatibility; untested, conservative settings |
| iPhone 13 / 13 Pro / 13 Pro Max, iPhone SE (3rd gen), iPhone 14 / 14 Plus (A15) | Expected target; untested |
| iPhone 14 Pro / Pro Max, iPhone 15 / 15 Plus (A16) | Expected target; untested |
| iPhone 15 Pro / Pro Max (A17 Pro) | Expected target; untested |
| iPhone 16 series, 16e and newer models (A18+), including iPhone 17 family and iPhone Air | Expected target; untested |
| iPad Air (4th gen), iPad (10th gen) (A14); iPad mini (6th gen) (A15); iPad (A16); iPad mini (A17 Pro) and newer | Expected target; untested |
| iPad Air / iPad Pro with M1, M2, M3, M4, M5 or later | Expected target; untested; higher settings when memory permits |
| A12/A12X/A12Z/A13 devices (e.g. iPhone XR/XS/11, iPhone SE 2, older iPads) | Outside recommended target; may install with iOS 18 but graphics support/performance not established |
| iOS/iPadOS below 18, non-iOS platforms | Not supported by this IPA |

Original upstream reported testing on iPhone 16 Pro; that is not validation of this fork. Earlier A15 testing confirmed visible gameplay, movement/interactions, touch controls and settings; the opening reached 60 FPS and the hallway was limited to around 30 FPS as the device warmed. No full-game completion or universal frame-rate guarantee is claimed.

Apple's [iOS 18](https://support.apple.com/en-us/104985) and [iPadOS 18](https://support.apple.com/en-us/104986) compatibility lists describe OS eligibility, not RE:P.T. gameplay compatibility.

## Installation

1. 📥 Download [REPT-iOS-0.1.12.1-unsigned.ipa](https://github.com/mftfm/PT-iOSwos/releases/download/v0.1.12.1/REPT-iOS-0.1.12.1-unsigned.ipa) and its [SHA-256 checksum](https://github.com/mftfm/PT-iOSwos/releases/download/v0.1.12.1/REPT-iOS-0.1.12.1-unsigned.ipa.sha256). The [release page](https://github.com/mftfm/PT-iOSwos/releases/tag/v0.1.12.1) includes the changelog and source identity. Verify the checksum before signing.
2. Sign and install with an authorized sideloading method. CPU JIT is not required by design.
3. Launch **RE:P.T.** and import your own extracted US P.T. game dump (CUSA01127) containing:
   - `chunk1.psarc`
   - `texture.qar`
   - `pathid_list_ps4.bin`
4. Alternatively, copy those three files into the app's `Game` folder in Files and relaunch.

Game archives, keys, saves and original game executables are not included. Back up your game data and saves before reinstalling; retaining the same bundle identifier does not guarantee data preservation if the signing identity changes.

## Graphics and performance

| Preset | Requested 3D scene width | FPS target |
| --- | ---: | ---: |
| Performance | 960 px | 30 |
| Balanced | 1280 px | 60 |
| Quality | 1600 px / 1920 px on eligible hardware | 60 |
| Custom | User selection, subject to safe limits | 20–120 |

**Start with Balanced**, or Performance on memory-constrained devices. Try Fine textures with a restart if the image is blurry. High-memory devices can request larger internal widths (2304/2560 px) and retain native compressed textures up to 4096 px when live memory and GPU budgets allow. These are maximum requests, not guaranteed effective settings. The UI remains at native resolution while the 3D scene scales independently.

- **Graphics effects:** ambient occlusion, standard reflections, bloom, depth of field, motion blur, lens distortion, lens ghosts, film grain and shadow settings are selectable. Optional effects may temporarily reduce under pressure; preferences are retained.
- **FPS:** select 20/30/60/90/120. A 60 Hz device cannot display 120 FPS. ProMotion-capable displays can request higher targets, subject to iOS and actual rendering throughput. Serious thermal state or Low Power Mode caps at 30; critical heat at 20. Recovery to 60 requires sustained fair/nominal thermals, and higher refresh requires sustained nominal thermals.
- **Textures:** Reduced/Standard/Fine affect newly loaded mip levels; restart after changing quality. Decoded BC textures retain conservative memory ceilings.
- **MetalFX:** optional on supported hardware. Compare off/on in the same scene.
- **Ray tracing / path tracing:** the original engine code and feature negotiation are preserved. The bundled stable MoltenVK 1.4.2 does not expose the Vulkan acceleration-structure/ray-query features required by this engine. Hardware ray tracing in Apple silicon alone is insufficient. Unsupported desktop-only technologies are not bundled.

### Controls

| Control | Action |
| --- | --- |
| Left / right stick | Move / look |
| A / B | Confirm or interact / back |
| ZOOM | Hold R3 |
| Pause | Game menu |
| Settings | Graphics, sound, sensitivity and controller settings |
| FPS | Toggle steady measured/allowed FPS and internal resolution |

## 🔧 Build from source

On Intel or Apple Silicon macOS with Xcode and the iOS SDK:

```sh
brew install cmake ninja vulkan-headers shaderc vulkan-loader
./script/build_ios.sh
```

Local output: `dist/PT-iOS-unsigned.ipa`. GitHub Actions runs portable C++ policy tests, compiles the iOS engine, verifies package identity/integrity and audits CPU-JIT-related symbols. The CI package includes an unsigned IPA, SHA-256, commit identity, validation report and credits. Pinned dependencies include SDL 3.4.22, Whisper 1.9.6 and MoltenVK 1.4.2.

- [Build #99](https://github.com/mftfm/PT-iOSwos/actions/runs/48009935891) — version 0.1.12.1, commit [bd2f811f](https://github.com/mftfm/PT-iOSwos/commit/bd2f811f6c577d4ce882e37ef281273b389471e5)
- [Complete changelog](CHANGELOG.md) · [Technical documentation](docs/ios.md) · [Release checklist](docs/release.md)

## 🐛 Troubleshooting and feedback

Report the device, iOS version, exact build, graphics preset, actual FPS/resolution, thermal-limit reason and logs from internal `Documents/P.T.`. If the screen is black, mention whether menus, sound and touch still work. For a full GPU render-health dump, create `render-diagnostics.txt` in that folder and restart; remove it afterward for normal performance. Do not upload private information or copyrighted game data.

## Credits and license

- **[MftFM](https://github.com/mftfm)** — RE:P.T. maintainer, compatibility development, mobile optimization, iPhone 13 mini testing and releases.
- **[IlieBanda](https://github.com/IlieBanda/PT-iOS)** — original iOS adaptation.
- **[LoreanXavier](https://github.com/LoreanXavier/pt-pc)** — original PC port and engine. **Built on Hallway Engine by LoreanXavier.**
- OpenAI-assisted development and debugging; SDL, MoltenVK, Lua, Whisper, fonts and other contributors retain their respective credits and licenses.

The older upstream [pt-pc snapshot](https://github.com/LoreanXavier/pt-pc/commit/d0a9b8f) retains its [MIT license](LICENSE); newer PC releases with different licensing are not imported. Third-party notices and [branding attribution](docs/branding/README.md) are preserved.

P.T. and its original content belong to their respective rights holders, including Konami. RE:P.T. is an unofficial fan-maintained compatibility fork and is not affiliated with or endorsed by Konami or Kojima Productions.
