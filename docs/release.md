# RE:P.T. iOS release checklist

## Release 0.1.12.1

Suggested title: **RE:P.T. iOS v0.1.12.1 — Final stabilization**

Release tag: `v0.1.12.1`. Publish only after the new CI build and a physical-device regression check. The maintainer attaches the unsigned engine-only IPA manually. Do not upload the game data, signing credentials, or resource-bearing archives.

1. Open [GitHub Actions](https://github.com/mftfm/PT-iOSwos/actions/workflows/build-ios.yml) and locate a successful run for the release commit.
2. Download its versioned REPT-iOS unsigned artifact, extract the IPA, checksum and commit metadata.
3. Confirm public version 0.1.12.1, Apple bundle version 0.1.12, bundle build 15, ARM64 iOS 18+, no game data. Verify the SHA-256 from the artifact before signing.
4. Sign and test on iPhone 13 mini: cold launch, visible hallway and menus, move/interact, change presets/resolution, FPS toggle, pause/resume, verify settings persist, play through a scene transition. Compare MetalFX off/on and observe heat/memory. Test 60 Hz fallback on the mini and 90/120 FPS targets on a ProMotion device; verify actual frame rate, settings persistence, no FPS overlay fading, resolution limits and texture quality after restart. Test at least one newer iPhone and one M-series iPad when available. Verify each restored raster effect, actual shadow/filtering quality, heat recovery to 60 FPS, high-refresh cooldown, memory warning recovery, and absence of false ray/path-tracing availability. Do not publish a stable release before regression testing. Record exact device/OS/build and any issues.
5. On [New release](https://github.com/mftfm/PT-iOSwos/releases/new), select the exact tested commit/tag, attach the unsigned IPA and SHA-256, and copy the notes below. Preserve attribution and avoid claiming unsupported devices are tested.

### Suggested release description

RE:P.T. iOS is an unofficial native compatibility and performance fork maintained by **MftFM**, based on IlieBanda's iOS adaptation of LoreanXavier's pt-pc / Hallway Engine.

This fork addresses the original port's mandatory BC texture compression requirement and corrects Vulkan texture/sampler bindings, together with adaptive memory management, mobile graphics presets, native touch settings and FPS controls, optional MetalFX, safe resolution recovery, and smoother settings updates. Prior fork builds were tested on iPhone 13 mini (A15) by MftFM and resolved the observed black-screen problem.

Version 0.1.12.1 restores raster effect preferences, negotiates actual ray-query support, improves thermal recovery and memory coordination, and preserves the nonanimated FPS overlay. Stable MoltenVK 1.4.2 does not support the game's Vulkan ray-query path; no hardware ray tracing claim is made. It retains the previous menu routing, texture and frame pacing improvements. See [CHANGELOG](../CHANGELOG.md) for all changes. The final tested build, OS version and device evidence should be added here after testing.

Requires iOS/iPadOS 18+, ARM64 and your own extracted P.T. game files. No CPU JIT required by design. Unsigned IPA; personal signing required. Other device families are not independently validated. Full game completion and performance benchmarks are not claimed.

**Credits:** MftFM — fork maintenance and A15 testing; IlieBanda — original iOS adaptation; Built on Hallway Engine by LoreanXavier. Original MIT snapshot and third-party notices retained. No copyrighted game archives included.

## Repository metadata (maintainer)

Suggested repository name: `REPT-iOS` (current slug remains `PT-iOSwos` until the maintainer changes it in Settings).

Suggested About description: `RE:P.T. iOS — native ARM64, no-CPU-JIT P.T. compatibility fork by MftFM, with A15 rendering fixes, adaptive graphics and mobile controls. Bring your own game dump.`

Suggested topics: `ios`, `ipados`, `arm64`, `moltenvk`, `vulkan`, `metalfx`, `game-port`, `no-jit`, `pt`.

After a slug rename, update explicit repository URLs in README, docs and CMake release metadata; GitHub normally redirects old URLs but the source should use the current slug.
