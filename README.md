<p align="center">
  <img src="docs/branding/pt-cover.jpg" alt="Original P.T. forest title artwork" width="960">
</p>

<h1 align="center">P.T. for iOS</h1>

<p align="center">
  An experimental native iOS port. <strong>No CPU JIT.</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-work%20in%20progress-b79457?style=flat-square" alt="Work in progress">
  <img src="https://img.shields.io/badge/iOS-18%2B-555555?style=flat-square" alt="iOS 18 or newer">
  <img src="https://img.shields.io/badge/architecture-ARM64-555555?style=flat-square" alt="Native ARM64">
  <img src="https://img.shields.io/badge/CPU%20JIT-none-60826c?style=flat-square" alt="No CPU JIT">
</p>

<p align="center">
  <a href="#status">Status</a> · <a href="#build">Build</a> · <a href="#controls">Controls</a> · <a href="docs/ios.md">Development notes</a> · <a href="#credits-and-license">Credits</a>
</p>

<p align="center">
  Based on <strong><a href="https://github.com/LoreanXavier/pt-pc">LoreanXavier/pt-pc</a></strong> and Hallway Engine.
</p>

---

> [!IMPORTANT]
> **Work in progress.** Touch controls, rendering, MetalFX, and performance are still being refined. Bugs and visual glitches are expected.

## The port

| | |
| :--- | :--- |
| **Native execution** | Ahead-of-time ARM64 C++; interpreted Lua 5.1. No CPU JIT or JIT fallback. |
| **Rendering** | Vulkan through MoltenVK, with optional MetalFX temporal upscaling. |
| **Input** | Touch controls through an SDL virtual Xbox-style gamepad, plus physical controllers. |
| **Display** | Reduced scene resolution with the phone's aspect ratio; fullscreen output and a separate UI canvas. |
| **Frame rate** | Up to a 60 FPS ceiling (20/30/60 selectable), with thermal and power management. Sustained performance depends on the device and scene. |

## Status

Earlier builds have been launched and played on an **iPhone 16 Pro**, including with a **DualShock 4**. The user confirmed that build #88 runs on an A15 iPhone and subsequently reported that the latest adaptive-graphics build works. The corresponding source baselines are preserved in [`stable/ios-build-88-a15`](https://github.com/mftfm/PT-iOSwos/tree/stable/ios-build-88-a15) and [`stable/ios-build-91`](https://github.com/mftfm/PT-iOSwos/tree/stable/ios-build-91). Build #91's artifact identity has not been independently confirmed. Build #93 (0.1.8) passed the CI policy tests, compilation and packaging; the user reports that the update runs, including settings and FPS controls. The 0.1.9 candidate improves settings responsiveness and future-hardware capability handling, and still requires its own CI and physical-device validation. MetalFX is optional and can reduce performance. Full game completion, sustained FPS and additional device families remain unverified.

This is an iOS adaptation of the original project, not an independent recreation of its engine. The source snapshot is based on upstream commit [`d0a9b8f`](https://github.com/LoreanXavier/pt-pc/commit/d0a9b8f).

**Bring your own game dump.** No game archives, PS4 executable, keys, saves, or resource-bearing IPA are included. The project does not download the game or decrypt packages. The header uses original promotional artwork; [artwork sources and rights](docs/branding/README.md) are recorded separately from the code license.

## Build

Requirements: Intel or Apple silicon Mac, Xcode with the iOS SDK, CMake, Ninja, and the Vulkan headers/tools. The current target is ARM64, iOS 18 or newer.

```sh
brew install cmake ninja vulkan-headers shaderc vulkan-loader
./script/build_ios.sh
```

The build script fetches MoltenVK 1.4.2 (SHA-256 verified), SDL 3.4.22 and Whisper 1.9.6 along with the other pinned dependencies. GitHub Actions produces a downloadable unsigned IPA, build commit, checksum and static validation report retained for 30 days. See [CI builds](https://github.com/mftfm/PT-iOSwos/actions/workflows/build-ios.yml). It produces `dist/PT-iOS-unsigned.ipa`, **without the game**. Sign it for your own device before installing. No signing credentials are included.

At first launch, import your own extracted US P.T. dump (CUSA01127), containing:

- `chunk1.psarc`
- `texture.qar`
- `pathid_list_ps4.bin`

Imported resources and saves stay on the device. See [iOS build notes and validation history](docs/ios.md) for implementation details and limitations. Resource-bearing build options are for local use only; never commit or distribute their output.

## Controls

Left stick moves; right stick looks. **A** confirms/interacts, **B** goes back, **ZOOM** holds R3, and the pause button opens the menu. **Settings** opens the in-game graphics settings; **FPS** toggles the rendered-frame-rate and internal rendering resolution display (the preference is remembered). Touch controls reset on cancellation and application/window transitions. Touch sensitivity and multi-touch behavior are still being tested.

## Mobile graphics

| Preset | Requested scene width | FPS ceiling |
| --- | ---: | ---: |
| Performance | 960 px | 30 |
| Balanced | 1280 px | 60 |
| Quality | 1600 px / 1920 px on eligible devices | 60 |

These are settings, not measured FPS. The engine may reduce the scene extent based on available process memory and GPU allocation pressure. A failed output-target allocation backs off to a smaller extent, and automatic resolution recovery requires at least 60 seconds of healthy memory observations, nominal thermal state, Low Power Mode off, and an open in-game menu. Recovery stops after an allocation failure for the rest of that session. MetalFX remains optional. Unsupported desktop graphics paths are unavailable on iOS. The settings menu shows requested versus actual scene dimensions. Resolution and texture-filter changes are coalesced after 180 ms of inactivity. On high-tier devices, optional 2304/2560 px widths require substantial live process and GPU memory headroom; the automatic Quality preset remains unchanged. Full render-target diagnostics are opt-in: create `render-diagnostics.txt` under Documents/P.T. and restart the game to collect a diagnostic capture.

The portable graphics-policy tests run before the macOS IPA build in GitHub Actions. A passing policy test does not validate the Vulkan/Metal renderer on a phone.

## Credits and license

- **LoreanXavier**: original [pt-pc](https://github.com/LoreanXavier/pt-pc) project, Hallway Engine, game implementation, and upstream work. The original MIT copyright and license are retained in [LICENSE](LICENSE).
- **IlieBanda**: iOS adaptation and device testing.
- iOS implementation and debugging were developed with assistance from OpenAI Codex. Test limitations are documented above and in the iOS notes.
- SDL, MoltenVK, Lua, fonts, and other dependencies retain their own licenses and notices. See `third_party/`, `assets/fonts/`, and the upstream documentation.

P.T. and its names, artwork, and original game content belong to their respective rights holders, including Konami. This is an unofficial project and is not affiliated with or endorsed by Konami or Kojima Productions. The source-code license does not grant rights to the game or its assets.
