# RE:P.T. iOS changelog

Maintained by **MftFM**. This fork is based on IlieBanda's native iOS adaptation of LoreanXavier's Hallway Engine / pt-pc. Versions below identify the iOS fork, not upstream PC releases.

## 0.1.12.1 — Compatibility & stabilization (pre-release)

- Restore original raster AO, standard reflections, motion blur, lens effects, bloom, depth of field and film grain controls; retain conservative fresh defaults. Separate saved settings from effective graphics state; optional effects temporarily reduce on memory/thermal pressure and recover after sustained healthy observations.
- Remove unconditional ray-query disable. Negotiate the original Vulkan acceleration-structure/ray-query path when the driver advertises required features; retry raster-only device creation on optional RT failure and gate individual RT modes by initialized pipelines. Stable MoltenVK 1.4.2 lacks the needed extensions; hardware ray/path tracing is not available in the shipped backend. No experimental driver is bundled.
- Restore device-reported anisotropy up to 16x and original raster shadow quality with high live headroom; report actual atlas tile, avoid repeated failed atlas growth. Do not permanently classify high-memory hardware as low-tier due to transient startup pressure.
- Permit Fine native BC mips up to 4096 px only at >=6144 MiB process headroom and <=65% of a known GPU budget. Preserve decoded BC limits. Check texture pressure on every guard sample and apply render ceilings consistently even when broad low-memory status is false.
- Allow 60 FPS recovery after 60 seconds of continuous fair/nominal thermal observations; high-refresh recovery requires 60 seconds of continuous nominal state. Preserve display, low-power and critical heat limits. Retain the static nonanimated FPS label from 0.1.12.
- Extend portable policy tests for recovery, memory tiers and future hardware eligibility. Public version 0.1.12.1; Apple bundle version 0.1.12, build 15. Build #99 passed CI and package checks. The exact unsigned IPA was checksum-verified and published as [v0.1.12.1](https://github.com/mftfm/PT-iOSwos/releases/tag/v0.1.12.1) on December 8, 2026. Device regression testing remains open; no universal compatibility claim.

## 0.1.12 — Stabilization candidate (build #98)

- Replace the animated FPS button title with a fixed, nonanimated readout updated every second; reset measurement after lifecycle changes.
- Show real internal scene dimensions and a measured resolution ceiling with the limiting reason. Add intermediate resolution tiers; above-ceiling choices remain preferences rather than promises of immediate allocation.
- Fix preset recognition when the requested width is clipped to the native display, and consistently reset restricted desktop graphics flags when selecting a mobile preset.
- Permit larger native BC texture mips in Fine mode only with adequate memory and no pressure. Keep decoded BC caps and release the temporary CPU decode buffer before GPU upload submission.
- Preserve 20/30/60/90/120 FPS selection, display capability detection, thermal protection, A15 BC fallback and Vulkan descriptor corrections. Explain unsupported graphics options rather than implying universal effect support.
- Extend regression tests for resolution-limit reasons and compressed texture memory tiers. Public and bundle version 0.1.12, build 14. Build #98 passed CI; device validation of that exact artifact not independently confirmed.

## 0.1.11.1 — Build hotfix and high-refresh support (build #97)

- Fix `src/main.cpp:2677` duplicate local variable `mode`, the compiler error that stopped build #96 after portable tests passed.
- Restore explicit 20/30/60/90/120 FPS settings. Read the attached UIKit screen maximum refresh, clamp to physical capability and use conservative fallback when unknown. Keep 60 FPS defaults and menu cap, fair thermal cap of 60 for high-refresh requests, serious/Low Power cap of 30 and critical cap of 20.
- Preserve requested high FPS and VSync across restarts; remove hidden settings-loader resets. Reset pacing deadlines when effective caps change; omit duplicate software pacing only for verified 60 Hz FIFO hardware, not ProMotion.
- Public version 0.1.11.1 in engine, launcher and versioned IPA artifact; Apple three-component bundle version 0.1.11, build 13. Validate both during packaging.
- Extend portable regression tests for display capabilities, 120 FPS, thermal limits and pacing. Retain the 0.1.11 texture, resolution and navigation fixes. Build #97 passed CI. MftFM reported working gameplay and settings menus on iPhone 13 mini, with 60/60 FPS in the opening and 30/30 in the hallway as the device warmed. The precise limiting reason was not captured. ProMotion performance remains unverified.

## 0.1.11 — Hallway FPS and graphics controls (failed build #96)

- Fix iOS-only early return that incorrectly routed Sound and Controls to Upscaling. Always expose gamepad sensitivity on the virtual touch controller path.
- Restore Reduced/Standard/Fine texture detail controls and apply them to actual source mip loading. Increase normal low-memory mip ceilings cautiously, retain emergency caps and allow new texture loads to recover after 60 seconds of verified memory/GPU headroom.
- Reuse the same measured runtime safety limits for manual resolution changes and automatic memory reduction; permit safe manual increases instead of permanently clamping to an earlier reduced width.
- Avoid duplicate software 60 FPS pacing on a verified 59–60 Hz FIFO display, preserve user VSync selection across restarts, prefer advertised mailbox then immediate mode when disabled, and fall back to FIFO when necessary. Lower FPS and thermal/power limits remain intact.
- FPS overlay reports rendered/allowed FPS; Display settings show actual cap reason, GPU time and negotiated presentation mode. New policy regression cases cover memory tiers, pressure recovery and pacing.
- Build #95 (0.1.10) passed CI. User reports 60 FPS in the initial section but ~28–30 FPS in the hallway, blurry textures and settings routing problems. The root cause of the FPS drop remains to be verified on-device. No 60 FPS guarantee or full regression validation yet.

## 0.1.10 — RE:P.T.

- New project name, custom repository banner, Home Screen and launcher identity, maintainer credit in settings/logs, consistent engine/bundle version 0.1.10 (bundle build 11).
- Thermal limiter requires a continuous 60 seconds of nominal temperature before recovering from throttling; serious heat/Low Power Mode limit 30 FPS, critical heat limits 20 FPS. App suspension does not count toward cooldown.
- Atomic iOS settings writes preserve the previous file if an incomplete write or rename fails.
- Extended thermal regression tests and consistent release metadata; versioned CI artifact and build checksum. Preserve bundle identifier and internal data paths.
- Updated installation, compatibility, credits, troubleshooting and release documentation. No new renderer rewrite or dependency upgrade; retain the A15-tested fixes.

## 0.1.9 — Responsive settings

- Coalesce resolution and texture filtering adjustments after 180 ms; avoid redundant fullscreen reconfiguration.
- Show requested vs actual render target and MetalFX input; immediate FPS toggle acknowledgement and 0.5 s sampling.
- Capability-based eligibility, opt-in 2304/2560 px widths with measured memory/GPU budget, safe fallback tiers. No chipset-name whitelist.
- Full GPU readback diagnostics now opt-in. Build #94, commit 14324596, passed CI and packaged successfully; device test of that exact artifact not independently verified.

## 0.1.8 — Mobile polish

- Performance/Balanced/Quality graphics presets; restrict unsupported desktop options.
- Reduce scene resolution after failed render-target allocation; cautiously restore in menu after healthy memory and temperature observations; stop automatic growth after allocation failure.
- Persistent FPS display, actual render dimensions, clearer texture memory diagnostics, automated C++17 regression gate.
- Build #93, commit 94d6770b, passed policy tests, iOS build and archive checks. MftFM reported successful gameplay and functioning settings, resolution and FPS controls on the iPhone 13 mini.

## 0.1.7 — Dependency and settings fixes

- SDL 3.4.22 and Whisper 1.9.6; keep MoltenVK 1.4.2.
- Preserve explicit MetalFX selection, enforce graphics limits before GPU changes, persist adaptive settings, correct dependency cache handling.
- Build #92 was cancelled during compilation; changes were included in later successful build #93.

## Earlier A14/A15/A16 compatibility work (0.1.6 source series)

- Optional BC feature negotiation; BC1/2/3/5/7 CPU decode fallback preserving BC5 channels, native compressed path when supported.
- Separate Vulkan sampled-image/sampler descriptors, shared sampler, descriptor limit negotiation and initialization safeguards, avoid redundant descriptor rewrites.
- Adaptive memory caps, mip reductions, bounded staging uploads, reduced prefetching, unused asset cleanup, native fullscreen and independent scene/UI resolution, diagnostic target readbacks.
- Build #88 (c1425988) passed CI and was reported working on A15 after earlier black-screen builds. Subsequent build #91 source added touch Settings/FPS access and adaptive quality tiers; user reported the adaptive version working but its exact artifact identity was not independently recovered.
- Reliable Intel/Apple Silicon CI configuration, verified package checksums and commit identity; artifact retention increased to 30 days.

## Validation scope

The observed A15 compatibility failure was resolved in prior tested builds. The exact contribution of each individual graphics fix is not isolated. A14, other A15/A16/A17 and M-series models need independent verification; higher resolution options are experimental. A passing build is not proof of sustained FPS or full game completion. The current 0.1.10 release candidate requires its own CI and physical-device regression test.
