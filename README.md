<p align="center">
  <img src="docs/branding/rept-banner.svg" alt="RE:P.T. iOS — native compatibility fork maintained by MftFM" width="960">
</p>

<h1 align="center">RE:P.T. iOS</h1>
<p align="center"><strong>Native iOS compatibility and performance fork of P.T.</strong><br>Maintained by <a href="https://github.com/mftfm">MftFM</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-0.1.12.1-777566?style=flat-square" alt="Version 0.1.12.1">
  <img src="https://img.shields.io/badge/iOS-18%2B-555555?style=flat-square" alt="iOS 18 or newer">
  <img src="https://img.shields.io/badge/architecture-ARM64-555555?style=flat-square" alt="Native ARM64">
  <img src="https://img.shields.io/badge/CPU%20JIT-not%20required-60826c?style=flat-square" alt="No CPU JIT required">
  <img src="https://img.shields.io/badge/iPhone%2013%20mini-A15%20tested-60826c?style=flat-square" alt="Prior builds tested on iPhone 13 mini">
</p>

<p align="center">
  <a href="https://github.com/mftfm/PT-iOSwos/releases">Releases</a> ·
  <a href="#why-this-fork">Why this fork</a> · <a href="#compatibility">Compatibility</a> ·
  <a href="#installation">Installation</a> · <a href="#graphics-and-controls">Graphics and controls</a> ·
  <a href="CHANGELOG.md">Changelog</a> · <a href="#build-from-source">Build</a> · <a href="#credits-and-license">Credits</a>
</p>

> **Release status:** 0.1.12.1 is the final intended release candidate, not yet a published stable release. Build #97 (0.1.11.1) passed CI and MftFM reported working gameplay, corrected menus and 60/60 FPS in the initial section on iPhone 13 mini (A15), falling to 30/30 as the phone warmed. Build #98 (0.1.12) passed CI. The new candidate restores raster options and negotiates optional ray features, improves thermal recovery and live memory policy, and retains the nonanimated FPS overlay. It requires its own CI and device tests. The releases page is the place for maintainer-published IPAs; CI artifacts are temporary unsigned builds.

## Why this fork

RE:P.T. continues the original native [IlieBanda/PT-iOS](https://github.com/IlieBanda/PT-iOS) adaptation of [LoreanXavier/pt-pc](https://github.com/LoreanXavier/pt-pc) and Hallway Engine. It is not a new game or an official remaster. Its goal is to make the port usable on more Apple hardware, especially devices where the original renderer failed to launch or displayed only a black screen.

On MftFM's iPhone 13 mini, the original port encountered a graphics-capability problem. Earlier compatibility attempts launched the game with working audio, input and interactions, but an entirely black screen. The fork subsequently produced visible playable gameplay on the same A15 device.

A source comparison shows why the old implementation was restrictive:

- The original [Vulkan initialization](https://github.com/IlieBanda/PT-iOS/blob/e68f5bec3c968eca7d99a9ba94e8679bf87e76fa/src/engine/render/vk_context.cpp#L320-L365) required and unconditionally enabled BC texture compression. The fork negotiates that feature and decodes BC1/2/3/5/7 textures to compatible RGBA when necessary.
- The original [texture manager](https://github.com/IlieBanda/PT-iOS/blob/e68f5bec3c968eca7d99a9ba94e8679bf87e76fa/src/engine/render/texture_manager.cpp#L120-L145) used large combined image/sampler arrays. The fork uses separate Vulkan sampled-image arrays and a shared sampler to match shader bindings and avoid the unnecessary sampler-array pressure.
- Graphics settings and memory management have been adapted for mobile rather than assuming a desktop workload. The exact individual cause of every black-screen symptom was not isolated; the combined changes resolved the observed problem.

## What is different

| Area | RE:P.T. improvements |
| --- | --- |
| Rendering | Optional BC compression, CPU texture fallback, corrected Vulkan texture/sampler bindings and descriptor initialization |
| Memory | Headroom-aware texture mip selection, bounded uploads, reduced prefetching, unused asset cleanup, render-target allocation backoff and cautious recovery |
| Performance | Device-capability-based graphics policy, selectable render widths, sustained frame limits, thermal/Low Power Mode protection, reduced redundant GPU waits and optional diagnostic readbacks |
| Settings | Performance/Balanced/Quality presets, responsive coalesced resolution and filtering changes, actual vs requested render size, atomic settings writes |
| Input | Touch joysticks, action/back/zoom/pause, direct Settings and persistent FPS display, physical controller support |
| Display | Fullscreen native UI with independently scaled scene rendering; optional MetalFX |
| Build | Native ARM64 iOS 18+, no CPU JIT by design, pinned dependencies, portable policy tests, package checks and build identity |
| Identity | RE:P.T. Home Screen name, version and MftFM credit in launcher, settings and logs |

The underlying desktop snapshot is based on [pt-pc commit d0a9b8f](https://github.com/LoreanXavier/pt-pc/commit/d0a9b8f). This is not a complete port of later PC releases. See the [complete change history](CHANGELOG.md) and [technical notes](docs/ios.md).

## Compatibility

| Device / platform | Evidence |
| --- | --- |
| iPhone 13 mini (A15) | MftFM reported successful gameplay, visible graphics, touch controls, settings, resolution and FPS counter on prior fork builds |
| iPhone 16 Pro | Original upstream iOS project reported gameplay/controller testing; not a new fork validation |
| A14 / other A15 devices | Compatibility improvements intended to help; independent tests still needed |
| A16 and newer iPhones / M-series iPads | Capability-based policy, not a model whitelist; independent tests still needed |
| Future Apple GPUs | No hardcoded model requirement; actual Vulkan/Metal capabilities and memory determine eligibility. Not a guarantee of unreleased hardware support |

iOS/iPadOS 18.0 or later, ARM64. Sustained FPS, full game completion, all graphics options, and all device families have not been independently verified. Do not equate a successful IPA build with gameplay validation.

## Installation

1. Download a maintainer-published IPA from [Releases](https://github.com/mftfm/PT-iOSwos/releases), or an unsigned CI artifact from [Actions](https://github.com/mftfm/PT-iOSwos/actions/workflows/build-ios.yml).
2. Sign and install the IPA using your authorized sideloading method. No CPU JIT is required by design.
3. Launch **RE:P.T.** and import your own extracted US P.T. game dump (CUSA01127) containing:
   - `chunk1.psarc`
   - `texture.qar`
   - `pathid_list_ps4.bin`
4. Alternatively, copy the three files into the app's `Game` folder in the Files app and relaunch.

Game archives, keys, saves, the original executable and resource-bearing IPAs are not included. Do not distribute copyrighted game assets. The bundle identifier and internal Documents/Game and Documents/P.T. paths are preserved for existing installs; whether an upgrade preserves data also depends on signing identity. Back up your game data and saves before reinstalling.

## Graphics and controls

| Preset | Requested scene width | FPS ceiling |
| --- | ---: | ---: |
| Performance | 960 px | 30 |
| Balanced | 1280 px | 60 |
| Quality | 1600 px / 1920 px on eligible hardware | 60 |

The values are targets, not performance benchmarks. The engine considers reported installed RAM, actual process allocation headroom, GPU budget, display size and thermal state. Optional 2304/2560 px widths require high memory/GPU headroom. The native output remains fullscreen even if the internal resolution is reduced. Manual FPS targets are 20/30/60/90/120. The actual ceiling depends on the native display capability (unknown display falls back to 60), thermal state and power mode. Fair thermals cap high-refresh requests at 60, serious heat or Low Power Mode at 30, critical heat at 20. Menus are capped at 60; 60 FPS can recover after 60 seconds of continuous fair/nominal thermals, and higher refresh requires a separate continuous nominal interval. Low Power Mode and serious/critical heat still take priority. Higher rates are opt-in targets, not verified performance or display-refresh guarantees.

- Left stick: movement. Right stick: camera.
- A: confirm/interact. B: back. ZOOM: hold R3. Pause: menu.
- Settings: in-game graphics settings, separate Sound and Controls tabs, touch/gamepad look sensitivity and dead zone. FPS: persistent toggle showing measured/allowed FPS and internal resolution. Display settings report the active cap reason, maximum display refresh, GPU frame time and actual presentation mode. The FPS readout is a static label updated once per second without fades; changes to native UI sharpness are not expected when changing the internal scene resolution. Choices above the current safe ceiling are marked limited, and the settings note identifies memory, GPU budget or allocation recovery constraints. VSync and high-FPS requests persist after restart.
- Texture quality: Reduced, Standard and Fine alter the maximum source mip allowed on new texture loads. Restart after changing texture detail to reload cached textures. Available memory and allocation failures still limit quality. Fine permits larger native BC source mips (up to 4096 px only with substantial live process/GPU budget); CPU-decoded BC retains its safe ceilings. Raster AO, standard reflections, bloom, depth of field, motion blur, lens distortion and ghosts are selectable, with temporary memory/thermal reductions that do not erase preferences. Shadow atlas and anisotropy are limited by actual capability/memory. The original Vulkan ray/path-tracing code remains present, and optional features are requested only when supported by the driver; current stable MoltenVK 1.4.2 does not provide the necessary ray-query/acceleration-structure extensions. Apple hardware ray tracing alone does not make these Vulkan modes available. VSync defaults to on; turning it off requests a supported non-FIFO mode and may fall back to FIFO.
- Optional MetalFX can improve or reduce performance depending on device and scene. Start with it off and compare in the same scene.
- See [diagnostics and troubleshooting](docs/ios.md). For full GPU render-health dumps, create `render-diagnostics.txt` under the internal `Documents/P.T.` directory and relaunch. Remove it for normal gameplay.

## Build from source

On Intel or Apple Silicon macOS with Xcode and the iOS SDK:

```sh
brew install cmake ninja vulkan-headers shaderc vulkan-loader
./script/build_ios.sh
```

Local build output: `dist/PT-iOS-unsigned.ipa` (internal legacy filename). GitHub Actions performs C++ policy tests, compiles the iOS target, audits CPU-JIT-related symbols, checks metadata and IPA integrity, and uploads an unsigned package with version, commit and SHA-256. Dependencies: SDL 3.4.22, Whisper 1.9.6, MoltenVK 1.4.2 (archive checksum verified), plus the existing pinned dependencies. No signing credentials are shipped.

See [Actions](https://github.com/mftfm/PT-iOSwos/actions/workflows/build-ios.yml), [release notes](CHANGELOG.md), and [release checklist](docs/release.md).

## Report an issue

Please include your device model, iOS version, exact RE:P.T. version or Git commit, graphics preset, actual FPS/resolution and the relevant logs from the internal `Documents/P.T.` folder. Describe whether audio and controls work, whether the menu appears, and whether the issue occurs after a cold launch or settings change. Do not upload game archives or private information.

## Credits and license

- **[MftFM](https://github.com/mftfm)** — RE:P.T. fork maintainer, compatibility development direction, iPhone 13 mini testing, graphics and usability improvements, build/release maintenance.
- **[IlieBanda](https://github.com/IlieBanda/PT-iOS)** — original iOS adaptation and device testing.
- **[LoreanXavier](https://github.com/LoreanXavier/pt-pc)** — original PC port, engine and game implementation. **Built on Hallway Engine by LoreanXavier.**
- OpenAI-assisted development and debugging; SDL, MoltenVK, Lua, Whisper, fonts and other contributors retain their respective credits and licenses.

The [MIT license](LICENSE) and original copyright notices of this older source snapshot are retained. The later upstream PC releases have their own licensing terms; this fork does not import their new GPL-licensed code. Third-party dependencies retain their respective licenses. The RE:P.T. banner is an original text/geometry design; the previously supplied promotional artwork remains separately attributed in [branding notes](docs/branding/README.md).

P.T. and its original content belong to their respective rights holders, including Konami. RE:P.T. is an unofficial fan-maintained compatibility fork and is not affiliated with or endorsed by Konami or Kojima Productions.
