# Experimental native iOS port

Intended compatibility target: iPhone 12 (A14) and later, ARM64, iOS 18 or newer. This is a target to validate, not a claim that every listed device has passed physical-device QA. This is a source port of
LoreanXavier/pt-pc, not a PS4 emulator or binary recompiler. The original project's
C++ game implementation is compiled ahead of time. Lua 5.1 is interpreted;
Whisper/ggml CPU code is statically linked. There is no CPU JIT or JIT fallback.
MoltenVK translates Vulkan shaders to Metal using the normal GPU driver APIs.

Build on an Apple silicon Mac with Xcode, CMake, Ninja and the Vulkan headers/glslc
(`brew install cmake ninja vulkan-headers shaderc vulkan-loader`):

```sh
./script/build_ios.sh
python3 script/audit_nojit.py build/ios-device/PT.app
```

The script downloads MoltenVK 1.4.2 for **iOS** and checks its published SHA-256.
Only its device framework is bundled. It never links the host's macOS Vulkan
loader into the application. Models and third-party dependencies follow the
upstream build's pinned downloads. Output: `dist/PT-iOS-unsigned.ipa`.
The IPA must be signed for the destination device before installation; it is not
an App Store package. No automatic device installation is performed.

On first launch select the folder from your own extracted US P.T. dump
(CUSA01127) containing these three non-empty files:

- `chunk1.psarc`
- `texture.qar`
- `pathid_list_ps4.bin`

Import copies the files into the app's Documents/Game folder via a staging
folder, leaving the selected source untouched. A failed import can be retried.
Documents/P.T. contains settings, saves and logs and is exposed in Files.
The app includes neither the original game archives nor a downloader for them.
The importer checks names and sizes; the engine performs the archive parsing.

Touch controls use an SDL virtual gamepad: left stick moves, right stick looks,
● is action/confirm, BACK cancels, ZOOM holds the right-stick button (R3), Ⅱ pauses.
Sticks/buttons release when the app loses focus. Existing physical gamepad input
is retained. Touch layout and controller interaction still require device QA.

Desktop update checks are disabled at launch. External-process features cannot
spawn helpers on iOS. VR, DLSS/FSR and enhanced-texture helper downloads are not
part of this build. The original renderer still checks Vulkan feature support and
can reject unsupported configurations; successful linking is not gameplay proof.


## iOS memory and texture policy

The iOS build uses one adaptive texture policy for every supported device generation.
It samples the app's current physical-memory headroom when a texture is created; it
does not maintain separate A14/A15 and low-RAM code paths or assume that advertised
device RAM is available to the process. Lower headroom selects a smaller base mip
before GPU image and staging allocations. When the GPU cannot allocate an image,
the existing fallback releases enhanced textures and retries with lower mip levels.
BC subresources are decoded one at a time directly into the upload staging buffer,
using a reused CPU scratch allocation; the build does not retain a full second
RGBA copy of every compressed texture. Oversized single staging uploads are
submitted synchronously instead of exceeding the 24 MiB deferred-upload budget.

On iOS, predictive whole-stage prefetch and texture decode-ahead are disabled so
the active stage is not competing with a second stage's decoded CPU assets. BC
FTEX formats are routed through the renderer's capability-aware upload path; when
the selected GPU cannot sample BC formats, the subresources are decoded to RGBA8.
Deferred Vulkan upload staging is capped at 24 MiB on iOS.

On every iOS launch, desktop settings are normalised before renderer creation:
Vulkan is selected, HDR and VR are disabled, and desktop DLSS/FSR/frame-generation
or neural-rendering choices are cleared. Graphics settings loaded from an older
desktop configuration are also clamped to a mobile-safe profile: ray tracing and
enhanced texture replacements are off, shadows are limited to the low tier,
anisotropy is capped at 8x, and expensive post effects are disabled. The FPS
setting defaults to 60 Hz, is limited to 60 Hz with VSync enabled, and thermal
pressure or Low Power Mode reduces it to 30 Hz.

An iOS memory-warning notification also invokes the same cleanup path as sampled
process pressure. After optional texture copies and unreferenced stage models are
released, the 3D render extent is reduced by 20% if pressure remains. The UI and
presentation surface stay at native resolution, and the renderer rebuilds its
scene targets at the smaller size on the next frame. Mesh cache reclamation waits
for the GPU once, then destroys the batch without repeating a device-idle wait for
each mesh.

These measures reduce avoidable CPU/GPU memory overlap and allocation spikes. They
do not guarantee a fixed frame rate or prevent every jetsam termination: Apple
GPU resources use the device's unified memory, and sustained GPU load, thermal
throttling, shader compilation, scene complexity and the OS process budget still
affect performance. Physical-device gameplay testing remains required.

## Validation

See `build/ios-validation.json` and `build/build-ios.log` for local evidence when
present. The NoJIT audit is a static import/segment check, not a complete runtime
proof. Without original game archives we can validate the build and import UI,
but not corridor rendering, puzzle progression, memory pressure, audio/voice,
performance or stability on a physical iPhone.

The independent `tests/ios-import` Xcode project compiles the **same production
import controller** into a UI smoke harness. It contains no game renderer and is
not the IPA. Generate with `xcodegen generate --spec tests/ios-import/project.yml`
and run scheme `PTImportSmoke` on a simulator for first-run UI checks. This does
not validate the SDL bootstrap handoff or actual game execution.

Local result (2026-10-18): device application built and packaged successfully;
both PT and MoltenVK are iOS arm64, and the static NoJIT audit passed. The
production importer controller was launched in its separate smoke harness on
iOS 18.6 Simulator; first-screen appearance was captured in
`build/import-first-run.jpg`. Folder-picker interaction, successful archive
import, SDL-to-UIKit handoff and gameplay remain unverified.

## Private build with the supplied game archives

Set `PT_IOS_GAME_DIR` to the extracted folder when running `script/build_ios.sh`.
The CMake cache option with the same name packages only the three required data
files under `PT.app/Game`; no PS4 executable is shipped. The application prefers
a complete Documents/Game import, then the bundled Game folder, and otherwise
opens the importer. Saves/settings remain in writable Documents/P.T.

Output with resources: `dist/PT-iOS-with-game-unsigned.ipa`. Clearing the option
removes bundled archives at the next relink for the engine-only package.
`script/validate_game.py <folder>` checks all 12 core FPK packages, QAR bounds and
path names. `dist/game-validation.json` records the supplied US archives and the
comparison of their SHA-256 hashes with the IPA entries. The supplied Russian
patch is retained separately and has not been applied.

With the supplied archives, the macOS ARM64 engine also completed a 600-frame
headless game run (floor f010, step 13) and rendered a 960×540 frame through
MoltenVK on Apple M1 Pro, exiting normally with code 0. No Lua errors occurred in
that game run. This is a data/engine check on Mac, not an iPhone test.
The separate upstream `--script-test` diagnostic ran 91 chunks and failed 6:
its RegisterStubApi environment lacks APIs such as UiDaemon and
GrPluginDepthOfField. That diagnostic is **not** recorded as passing.
Logs and the captured frame are under `build/runtime-macos/`.

## Device report and touch fix (2026-10-18)

The user reports that the private resource-bearing IPA runs P.T. on their iPhone
and that a DualShock 4 works. The original touch overlay was absent. SDL's UIKit
backend replaces the root controller view when its Metal/Vulkan surface is
created, after the original overlay attachment point. Version 0.1.1/build 2
reattaches the controls to the current root view after renderer creation and at
event-pump boundaries, keeping one virtual gamepad across view replacements.
The original working IPA is retained; the updated package is named
`PT-iOS-touch-v0.1.1-unsigned.ipa`. Physical-device confirmation of this touch fix
is still needed.

Version 0.1.2/build 3 additionally opts into ProMotion via
CADisableMinimumFrameDurationOnPhone and caps normal gameplay at 120 FPS (a lower
user-selected limit is respected). NSProcessInfo thermal/power state is sampled
once per second. Serious/critical thermal state or Low Power Mode lowers the cap
to 30. Recovery requires nominal thermal state and at least 60 seconds since the
last hot/low-power observation; this prevents rapid cap oscillation. This is a
load-control policy, not evidence of sustained 120 FPS or measured heat reduction.
The physical device's FPS/temperature still need to be measured.

`tests/ios-touch` exercises the production overlay with SDL's actual UIKit/Metal
view replacement in an iOS 18.6 simulator. It passed reattachment, recognition of
one virtual gamepad, button press/release readback, focus-loss release and Metal
surface removal. See `build/touch-regression.log` and screenshot. The standalone
thermal policy test covers cap bounds, lower user limits, serious/critical heat,
Low Power Mode and recovery hysteresis. This does not replace phone touch testing.
Latest package: `dist/PT-iOS-touch-promotion-v0.1.2-unsigned.ipa`.

## Version 0.1.3: native display and MetalFX Temporal

The iOS target now builds the existing temporal MetalFX backend and links the
system MetalFX framework. Reactive-mask availability checks include iOS 17.4.
Upscaling remains opt-in: Scaling/Upscaling > Apple MetalFX > Quality (or another
quality preset). Existing saved upscaler selection is preserved. This adds
**temporal upscaling**, not frame generation, and needs no CPU JIT.

The application creates its iOS window fullscreen and normalizes saved desktop
window modes to fullscreen on load. Desktop mode and output-resolution rows are
read-only on iOS; they report native fullscreen output. Their setters reject
programmatic changes too. Rendering scale is controlled through upscaling quality.
The production fullscreen policy restored native drawable dimensions after a
windowed resize in the SDL UIKit/Metal simulator regression harness. This prevents
the unsupported desktop-settings path that caused a partially sized image.

Validation: iOS ARM64 build and NoJIT audit passed; MetalFX Temporal processed
591 successive rendered frames on Mac M1 Pro (640×360 -> 960×540, Quality), with
normal exit code 0. See `build/runtime-macos/metalfx-warm.log`. This establishes
the interoperability path on Mac, not performance or compatibility on iPhone.
Full-screen recovery and touch regression log: `build/display-regression.log`.
Physical iPhone confirmation remains needed for both this fix and MetalFX.
Reference: https://developer.apple.com/documentation/metalfx/mtlfxtemporalscalerdescriptor

Latest private IPA: `dist/PT-iOS-MetalFX-v0.1.3-unsigned.ipa`.

## Version 0.1.4: selectable render resolution restored

The native-output-only change in 0.1.3 increased the scene/postprocessing target
size and the user reported substantially worse performance. That policy is
superseded: iOS keeps its fullscreen presentation surface but the resolution row
is active again. Presets include 854×480, 1280×720, 1600×900, 1920×1080, the native
display size and the current saved selection. The setter updates the selected
render extent without resizing the UIKit window or changing desktop modes.
The selected extent is used for initial renderer targets and every game frame.
The renderer's existing fit/composite path presents it to the native surface;
aspect ratios that differ from the display are fitted without stretching.
MetalFX scales its input to the selected size, then the final image is presented.

Suggested comparison for the reported regression: select 1600×900, first with
upscaling off, then compare MetalFX if desired. MetalFX is not guaranteed faster
at every resolution. The Mac runtime check completed 600 game frames / 591
rendered frames with MetalFX Performance at 800×450 -> 1600×900, exit 0.
See `build/runtime-macos/resolution-1600.log`. iOS ARM64 build, NoJIT audit and IPA
CRC checks passed. Actual iPhone frame rate and resolution switching require
user verification.
Latest private IPA: `dist/PT-iOS-resolution-v0.1.4-unsigned.ipa`.


## Version 0.1.5: display aspect and touch gamepad

The resolution menu now derives its presets from the actual fullscreen drawable
aspect instead of offering fixed16:9 extents. A saved width is retained (bounded
by the native width), and the height is recalculated on startup. For a 2622x1206
drawable,1600 pixels wide gives1600x736; no native-resolution scene rendering is
required. Presentation fills the drawable, absorbing the subpixel aspect error
from even-height rounding. MetalFX and the existing 120 FPS/thermal policy remain.

The overlay already used an SDL virtual gamepad in earlier versions. This build
identifies that pad as a virtual Xbox controller and disables SDL's touch-to-mouse
and mouse-to-touch synthesis before startup. The right stick uses a radial 6% dead
zone and an exponential fine-control curve, with a 65%maximum turn-rate input.
Only the virtual touch pad bypasses the engine's additional hardware-stick dead
zone; physical controllers retain their own response and settings.

Each stick owns its active UITouch. Release/cancellation clears that ownership
and the axes, preventing late move events from restoring stale input. Focus loss,
background/foreground, orientation/window transitions, and SDL root-view replacement
reset sticks and buttons. The buttons use A/B labels; action, back, zoom and pause
retain their original gamepad bindings.

Validation: device ARM64 application built; static NoJIT audit passed. The actual
shared policy header passed host tests covering drawable aspect across four
screen sizes, native/clamped extents, radial dead zone, monotonic look response,
diagonal magnitude and invalid input. The UIKit regression harness was extended
for Xbox identity, disabled mouse synthesis, reset, cancellation and drag-out.
Its new runtime cases have not been run: the simulator is currently shut down.
Physical iPhone multi-touch behavior and camera comfort remain to be checked.
Private package:dist/PT-iOS-fullscreen-touch-v0.1.5-unsigned.ipa (sign for the phone).


## Version 0.1.6: MetalFX submission and fullscreen/UI repair

User reports severe FPS loss with MetalFX and provides screenshots showing
squashed menu geometry and a partial UIKit/render viewport. Confirmed code issues:
EndFrame blocked the CPU on MetalFX completion every frame; the resolution setter
could still resize the native window if another settings path reset fullscreen.
The limiter also added a whole sleep period after an already overdue frame.

EndFrame now submits its resume command buffer with an explicit timeline wait at
ALL_COMMANDS for MetalFX completion. The Metal completion callback still signals
the Vulkan timeline after finishing; the renderer no longer waits on the CPU.
The resolution setter never resizes the iOS window, regardless of saved mode.
Presentation/UI/capture images use native swapchain dimensions independently of
the selected scene resolution. Overlay attachment repairs UIKit window/root and
control frames if they drift. The FPS cap no longer adds a full period to late
frames. The120FPS ceiling, thermal policy, touch response and NoCPUJIT remain.

Runtime evidence: Mac ARM64/MoltenVK run completed600 game frames,591 rendered
MetalFX Performance frames at800x368 ->1600x736, normal exit0. Last-run log:
build/runtime-macos/metalfx-sync-1600.log. This verifies the asynchronous dependency
path on Mac; it is not a controlled performance comparison or iPhone proof.
Actual phone FPS and the supplied menu/viewport cases remain to be verified.
Private package:dist/PT-iOS-MetalFX-fullscreen-v0.1.6-unsigned.ipa.


## iOS GPU compatibility and memory fallback (2026-11-08)

The Vulkan renderer runs through MoltenVK on top of Metal. BC texture compression
is optional: when the Metal GPU does not expose all BC formats used by P.T., FTEX
BC1/2/3/5/7 data is decoded to RGBA8 during upload. BC7 decoding uses the full
mode decoder from the already-pinned `bc7enc_rdo` dependency; BC5 preserves its
R/G normal channels. The decode is parallelized by block rows and writes one mip
at a time into the upload staging buffer to avoid retaining a second full set of
expanded CPU textures. Devices that support all required BC formats keep the native
compressed upload path.

The bindless texture layout uses sampled-image arrays plus one shared sampler,
not thousands of combined-image-sampler descriptors. MoltenVK's Tier 2 argument-buffer
limits allow hundreds of thousands of sampled images but only about 2,048 sampler
descriptors per stage. A combined-image-sampler array consumes both limits; splitting
the image array from its single shared sampler avoids that sampler cap. The image-array
size is clamped to the physical device's update-after-bind limits. Vulkan features
that the shaders do not use are no longer enabled as hard requirements; BC support
and anisotropic filtering are optional. Runtime arrays, non-uniform sampled-image
indexing, update-after-bind, timeline semaphores, dynamic rendering, synchronization2
and shader clip distance remain required by the current renderer.

On iOS, `os_proc_available_memory()` supplies the app's remaining process-memory
allocation budget (not total device free RAM) for the existing memory-pressure guard. Under pressure the game stops stage
prefetching, releases optional enhanced textures, and reduces the largest mip level
of subsequent large texture uploads. Full archive read-ahead is disabled by default
on iOS so launch does not populate more than a gigabyte of file cache before gameplay;
`PT_PREFETCH=1` opts back in for diagnostics.

These are compatibility and memory safeguards, not proof of flawless gameplay.
The iPhone 12/A14 and iPhone 13/A15 still require a real-device build and tests for
startup, texture correctness (especially BC5/BC7), scene transitions, memory headroom,
thermal behavior and sustained frame rate. The current development environment
cannot sign or run this IPA on those physical devices.


## December 2026: A15 rendering recovery and 0.1.7 candidate

- Build #88 (commit `c1425988`): CI compiled and packaged successfully; the user confirmed gameplay on an A15 iPhone after the separate sampled-image/sampler descriptor fixes. The exact individual root-cause commit is not isolated. Backup: `stable/ios-build-88-a15`.
- Build #91 source (`b41a8377`): native Settings/FPS buttons, corrected live scene resolution and a higher-quality tier for devices with at least 7500 MiB installed RAM and 3072 MiB process headroom at initialization. The user reports the latest adaptive build works; GitHub's #91 artifact identity was not independently recovered. Backup: `stable/ios-build-91`.
- The 0.1.7 candidate preserves the descriptor correction and conservative A14/A15 limits. It prevents a manual resolution increase under memory pressure, clamps graphics presets before GPU changes, blocks unsupported desktop texture-helper startup and preserves explicit MetalFX selection across launches. Fresh high-tier settings and aspect-correct preferences are persisted. Rendering width options include 640/768 for low-memory operation.
- Dependencies: SDL 3.4.22 and Whisper 1.9.6, both stable releases as of December 8, 2026; MoltenVK remains 1.4.2. The build clears prior FetchContent source overrides and uses exact dependency cache keys, preventing old checkout reuse across pin changes. Whisper remains CPU-only on iOS. The new dependency revisions are **not yet device-validated**.
- The package is versioned 0.1.7 (bundle build 8); CI checks shell syntax, archive integrity, commit identity and SHA-256. The unsigned IPA contains no game data.
- Upstream PC 1.1.2 was reviewed; its primary changes concern desktop path tracing and extra gameplay. Do not label this iOS candidate as a complete upstream 1.1.2 port.

Validation gates: new CI compile/package/NoJIT checks, clean launch and actual rendering on A15, settings/FPS and resolution changes, pause/resume, controller interaction, MetalFX off/on comparison, voice puzzle completion, memory and thermal behavior, and higher-quality profile on an eligible newer iPhone or iPad. No new benchmark or full gameplay result is claimed.


## Version 0.1.8: mobile polish and recovery

This candidate builds on 0.1.7 and the preserved #88/#91 source baselines. It does not claim that 0.1.7 or 0.1.8 have passed physical-device validation.

- Graphics presets now use mobile-specific Performance (960 px, 30 FPS), Balanced (1280 px, 60 FPS), and Quality (1600 px / 1920 px high-tier, 60 FPS) requested widths and limits. User-selected custom settings remain possible. These are not measured frame rates.
- If BeginFrame cannot allocate its output targets, the game loop backs off to the next lower scene-width tier at most every two seconds and avoids a tight retry loop. Ordinary swapchain timeouts are not classified as allocation failures. The 640 px lower tier cannot solve every allocation failure because native-resolution UI/presentation allocations remain.
- Automatic resolution recovery requires 60 seconds of continuous healthy observations, at least 2304 MiB process headroom, a known GPU budget with no more than 75% used, nominal thermal state and Low Power Mode off. It increases by at most 128 px per step, only in an in-game menu and never beyond the requested/native/quality limits. Recovery above 1600 px additionally requires 3584 MiB headroom. Sample gaps reset the healthy interval; allocation failure blocks further automatic growth for the session.
- The FPS overlay persists its visibility preference in iOS user defaults and reports the actual scene extent or MetalFX input extent, rather than only the requested width. The counter measures rendered-frame cadence, not independently verified display presentation FPS.
- Unsupported ray tracing, desktop texture helpers, frame generation, desktop upscalers and restricted effects are disabled, hidden or limited in the mobile settings UI. MetalFX is shown when its backend reports availability.
- Proactive texture mip reductions are no longer misleadingly reported as out-of-video-memory failures.
- The portable C++17 regression test (`tests/ios_render_policy.cpp`) passed locally with `-Wall -Wextra -Werror -pedantic`; both tested source files matched the repository blob hashes. GitHub Actions runs the same test before starting the macOS IPA build. It checks presets, frame-limit normalization, backoff tiers, recovery timing, missing budgets, heat, pressure, sample gaps and allocation-failure lockout.

Version: 0.1.8 / bundle build 9. SDL 3.4.22, Whisper 1.9.6 and MoltenVK 1.4.2 are unchanged from the 0.1.7 candidate. Full iOS compilation, touch/UI behavior, actual recovery allocations, higher-end graphics and sustained performance require CI and device validation. The ASTC cache, ProMotion above 60 FPS and a wholesale upstream PC update are not included.


## Version 0.1.9: responsive settings and forward-compatible capability policy

Build #93 (commit `94d6770b`, version 0.1.8) passed the GitHub Actions policy tests, IPA compilation and archive verification, and produced the unsigned artifact. The user reports that the latest update runs and that resolution and FPS controls work, although settings can feel slow. Preserve this source as `stable/ios-build-93`.

- Coalesce resolution and anisotropy edits after 180 ms of inactivity. Only the final request in a burst reaches the renderer. The native fullscreen window is no longer reconfigured when selecting an internal scene size. Real allocation or synchronization work can still cause a short stall.
- Display requested dimensions, actual scene-target dimensions and, where active, MetalFX input resolution. Show pending and limited states rather than implying all requests are immediately granted. The FPS overlay acknowledges a toggle immediately and samples every 0.5 seconds of rendered-frame cadence; this is not display-present timing.
- The higher-quality session tier remains based on reported memory and initialization headroom, not on model names or SoC generations. Known 4 GB devices retain the conservative path; if installed RAM is unknown, at least 4096 MiB of actual process headroom is required to qualify. Nonfinite telemetry is conservative.
- Automatic default ceilings remain 1600/1920 px. Optional 2304 px requests require a high-tier device, at least 4608 MiB available process headroom and known GPU usage at or below 70% of budget; 2560 px requires 6144 MiB and at most 65%. The native display bounds still apply. The existing allocation backoff and automatic recovery safeguards remain; these optional higher resolutions have not been benchmarked or validated on a physical device.
- Full GPU render-health readbacks and screenshots are opt-in. To enable them, create `render-diagnostics.txt` under Documents/P.T. and restart, or set `PT_RENDER_DIAGNOSTICS` in a developer environment. Remove the marker and restart for normal performance. Ordinary logs remain enabled.
- The exact portable policy header and test sources passed a local C++17 build with strict warnings; their Git blob hashes matched the repository. CI runs the same tests. This is not a full iOS compile, performance benchmark or future-device compatibility guarantee.

Version 0.1.9 / bundle build 10. Dependency pins and working Vulkan texture binding/BC fallback are unchanged. Latest full IPA compilation and device validation remain necessary. FPS remains capped at 60 (thermal/power reductions preserved); ASTC caching, >60 FPS and a wholesale upstream update are not included.

## RE:P.T. iOS 0.1.10 — December 8, 2026

The project is rebranded as RE:P.T. iOS, maintained by MftFM. The bundle and engine report version 0.1.10 (bundle build 11), with the original bundle identifier and data folders retained. Launcher, settings footer, startup logs and packaged credits identify the fork; Hallway Engine and original iOS port credits remain intact. Build #94 (0.1.9, `14324596`) passed CI, and #93 (0.1.8) passed CI and was reported working on iPhone 13 mini. The new candidate is not yet device-validated.

### Upstream compatibility evidence

The original iOS source at commit `e68f5bec3c968eca7d99a9ba94e8679bf87e76fa` explicitly required [textureCompressionBC](https://github.com/IlieBanda/PT-iOS/blob/e68f5bec3c968eca7d99a9ba94e8679bf87e76fa/src/engine/render/vk_context.cpp#L320-L365), and used [large combined image/sampler bindings](https://github.com/IlieBanda/PT-iOS/blob/e68f5bec3c968eca7d99a9ba94e8679bf87e76fa/src/engine/render/texture_manager.cpp#L120-L145). The fork negotiates BC support, decodes unsupported BC textures and corrects descriptor types to match Vulkan shaders. The A15 user's black screen with working audio/input disappeared after the combined corrections; this is not proof every older device or every possible black-screen cause is fixed.

### Community and performance review

- [NativePortsOniOS community report](https://www.reddit.com/r/NativePortsOniOS/comments/1y3arhv/pt_pc_to_ios_work_in_progress_wip/) describes scene-specific FPS drops in an iOS port; [PC issue #87](https://github.com/LoreanXavier/pt-pc/issues/87) reports a desktop performance regression. Neither establishes the same bottleneck on this iPhone fork.
- [Apple's game performance guidance](https://developer.apple.com/documentation/metal/improving-your-games-graphics-performance-and-settings) and [thermal/scale session](https://developer.apple.com/videos/play/meet-with-apple/242/) prioritize sustained frame rate, measured GPU timing and thermal adaptation. The existing pipeline cache, optional MetalFX, adaptive scene sizing and memory safeguards are retained. The thermal controller now requires continuous nominal cooling for 60 seconds; critical heat uses a 20 FPS ceiling instead of 30. A long observation gap resets the cooldown. The new thermal scenarios passed a local C++17 harness using the exact committed header (blob `851a3f7b`); the complete policy test suite is gated in CI. No benchmark or measured improvement on iPhone is claimed.
- iOS settings writes now use a sibling temporary file and atomic rename, preserving the previous configuration on a failed write or rename. This avoids truncated configuration after interrupted writes; it does not guarantee persistence through a system crash at every instant.
- [MoltenVK runtime guide](https://github.com/KhronosGroup/MoltenVK/blob/main/Docs/MoltenVK_Runtime_UserGuide.md) describes pipeline cache reuse. The fork already loads and persists compatible pipeline caches; no blind driver tuning or dependency upgrade was made. Newer PC releases changed licensing; no newer GPL code was copied into the retained MIT snapshot.

CI builds from the default main branch and produces a versioned engine-only artifact with commit, checksum, validation report and attribution files. The original bundle identifier remains unchanged for existing installations; signing identity and data backup still matter. See [release checklist](release.md). Physical-device regression testing and a successful new IPA build remain release gates.

## RE:P.T. iOS 0.1.11 — Hallway FPS and graphics controls

Device feedback: iPhone 13 mini reports 60 FPS in the initial section, approximately 28–30 FPS in the hallway even at the 60 FPS setting, lower-than-desired texture quality, and Sound/Controls pages duplicating Upscaling. Build #95 (0.1.10) passed CI. The exact FPS bottleneck has not been isolated by device telemetry.

- Fixed unconditional mobile Upscaling return and excluded desktop frame-generation menu construction on iOS. Touch is a virtual gamepad; the Controls tab always exposes gamepad look sensitivity and dead zone, independent of prompt type.
- Texture detail now drives mip selection at upload time. At 768–1535 MiB headroom the Standard cap is 512 px; Fine permits 1024 px from 1280 MiB if the pressure latch is not active. More severe headroom constraints reduce the cap further. Reduced caps at 512 px. Existing cached textures are not replaced in place; restart to reload with new preferences. A memory-pressure latch can clear after 60 seconds of continuous valid observations (>=1792 MiB headroom, GPU usage <=80% of known budget, no warnings). Actual allocation failures still drop mips as necessary. This deliberately does not force unsafe full-quality textures on A15.
- Manual resolution and runtime memory reduction share a common measured ceiling. Explicit growth requires valid GPU telemetry below 85% of budget, >=768 MiB headroom, and no pending target allocation; the existing automatic allocation backoff and recovery policy is retained.
- Track negotiated swapchain mode. For FIFO on a reported 59–60 Hz display, omit the redundant software delay at a 60 FPS target only. Lower FPS requests, thermal limits, unknown refresh, non-FIFO and high refresh retain software pacing. VSync preference persists; supported mailbox is preferred over immediate if disabled, otherwise FIFO fallback. No guarantee that the iOS driver exposes non-FIFO presentation.
- FPS overlay reports rendered/allowed FPS; Display settings include actual cap reason (normal, Low Power Mode, serious/critical thermal state or cooldown), GPU frame time and presentation mode. A 30/30 reading indicates an active cap; 30/60 indicates that rendering/presentation is not reaching the allowed target. Timing is scene GPU timing, not a complete CPU/GPU/display trace. Preserve thermal protections per [Apple guidance](https://developer.apple.com/documentation/foundation/processinfo/thermalstate-swift.enum/serious).
- Added portable policy tests for texture tiers and recovery, manual resolution limits, and 60 Hz frame pacing. Full CI and physical-device regression remain necessary. Test sound volume, gamepad sensitivity, texture detail with restart, resolution changes, VSync on/off, and hallway FPS/thermal status in the same scene. Do not claim a measured 60 FPS result until verified.

## RE:P.T. iOS 0.1.11.1 — compiler hotfix and high-refresh support

Build #96 failed at src/main.cpp:2677 with Clang's "redefinition of 'mode'" after the portable policy tests succeeded. Rename the presentation-mode variable to present_mode; the 0.1.11 texture, resolution and navigation improvements remain intact.

- The FPS menu and settings loader now preserve 20/30/60/90/120 FPS requests, rather than silently clamping at 60. VSync preferences also survive restarts. Defaults remain 60 FPS and VSync on. Native UIKit window-screen maximumFramesPerSecond determines the display ceiling; unknown capability falls back to 60. Existing CADisableMinimumFrameDurationOnPhone remains enabled. See [Apple ProMotion guidance](https://developer.apple.com/documentation/quartzcore/optimizing-iphone-and-ipad-apps-to-support-promotion-displays). A high frame-rate request is not a guarantee of actual presentation refresh or game throughput.
- Thermal policy permits up to 120 FPS when nominal, caps high-refresh requests at 60 when fair, caps at 30 under serious thermal state/Low Power Mode or cooldown, and at 20 when critical. Menus remain limited to 60 FPS. A 60 Hz device such as iPhone 13 mini is still capped at 60. The FPS overlay reports rendered-frame cadence versus the active cap; the settings note also shows maximum display refresh. No CPU-JIT or frame generation is introduced.
- Reset the software pacing deadline when caps change, and bypass redundant software 60 FPS pacing only on confirmed fixed-60-Hz FIFO output. ProMotion retains the software ceiling because the display refresh can vary.
- Public hotfix version is 0.1.11.1 (engine, launcher, REPTReleaseVersion, IPA filename). Apple requires a three-component CFBundleShortVersionString, so the system bundle version stays 0.1.11 with incremented CFBundleVersion 13. Packaging validates both fields and the existing app identifier; the original save paths are unchanged.
- Added portable regression cases for high-refresh selection, display fallback and thermal limits. CI and physical-device validation pending. Test A15 hallway FPS, texture detail with restart, Sound/Controls, saved FPS/VSync, and 90/120 FPS on ProMotion hardware. The underlying renderer, dependency pins and previous A15 compatibility corrections remain unchanged.

## RE:P.T. iOS 0.1.12 — stabilization candidate

Build #97 (0.1.11.1, b0481750) passed CI and produced a downloadable unsigned IPA. MftFM reports successful gameplay on iPhone 13 mini, with corrected Sound/Controls menus, 60/60 FPS initially and 30/30 FPS in the hallway as the device warmed. The active 30 FPS reading distinguishes a limit from a 30/60 throughput shortfall; the exact limiter reason was not recorded. Preserve thermal/power protections and 60 Hz device fallback. The prior source is backed up as stable/ios-build-97.

- Replace the system FPS button's animated title with a fixed UILabel inside a custom UIButton. Update only when text changes, without animations; measure over one second and restart the measurement after lifecycle changes. The value is rendered-frame cadence, not display presentation timing.
- The resolution selector includes intermediate safe tiers (896, 1088, 1216, 1344, 1472 px), marks requests above the current measured manual ceiling as limited, and shows actual scene extent, MetalFX input when enabled, and limiting reason (memory/quality tier, GPU budget, unavailable budget, allocation recovery). The renderer's applied extent and native UI remain distinct. No change to memory safety ceilings; a lower request should still take effect, while requests above the same ceiling can render identically.
- Fix preset recognition when native display size clips a requested width. Selecting a mobile preset clears disabled desktop-only effects. Explain why restricted effects are unavailable; retain the higher-quality memory-tier bloom and depth of field options. Ray tracing and unsupported raster paths remain disabled; no claims of ray tracing support on newer devices.
- Fine texture mode can retain a 2048-pixel native BC source mip at >=1536 MiB process headroom and no pressure, since compressed allocation is smaller than decoded RGBA8. Decoded BC retains the prior limits. Release temporary decode storage before GPU upload submission. No ASTC conversion or new texture format is introduced.
- Extended policy tests cover limit reasons and native compressed texture tiers. Preserve the existing device capability checks, adaptive memory policy, 90/120 FPS selection and thermal safety. Public and bundle version 0.1.12 / build 14. Full CI and physical-device regression testing remain required. No stable release or tag is published automatically.

## RE:P.T. iOS 0.1.12.1 — final intended stabilization candidate

Build #98 passed CI; the previous A15 device-tested build #97 and CI-successful #98 source are backed up. The original iOS source requests optional Vulkan ray queries; earlier fork changes forced them off. Restore negotiation of VK_KHR_acceleration_structure, VK_KHR_ray_query, deferred host operations and their required features. If optional device initialization fails, retry without those extensions; individual ray modes require initialized pipelines. The pinned stable MoltenVK 1.4.2 does not expose the necessary extensions. Metal GPU ray tracing is not equivalent to Vulkan ray query support; upstream MoltenVK PR #2771 is experimental. Do not claim hardware RT/path tracing for the shipped driver.

Raster AO, standard reflections, bloom, depth of field, motion blur, lens distortion, ghosts and film grain settings are restored. Safe defaults are unchanged. Effective graphics temporarily reduce under memory warnings, low headroom (<768 MiB), >=95% known GPU budget usage, or serious thermal/power throttling/cooldown. Saved preferences are unchanged. Recovery requires 30 seconds of continuous healthy memory samples (>=1024 MiB and <=80% known GPU budget, or >=1536 MiB if budget unknown) after thermal restrictions lift. No forced new effects for existing conservative settings. Full-size original raster shadow atlas requires high-tier hardware and >=4096 MiB process headroom at settings application; medium requires >=2048 MiB. Failed shadow growth retains the current atlas; UI reports actual tile size. Anisotropy options follow the reported sampler limit, up to 16x.

High-memory hardware remains eligible despite transient low startup headroom; actual width and texture ceilings remain live memory-dependent. Fine native BC textures can retain 4096 px source mips only with >=6144 MiB headroom, <=65% known GPU budget and no pressure latch. CPU-decoded BC retains the previous conservative caps. Texture pressure is checked independently of the broad low-memory transition, and runtime resolution guard checks the same measured ceiling as manual sizing. Existing texture/pipeline cache behavior is retained; Vulkan pipeline cache is keyed by device identity, bounded and saved atomically, and invalid cached data is rejected. No speculative cache format or unverified driver upgrade is included.

Frame-rate recovery: after serious thermal state/Low Power Mode, 60 FPS may return after 60 seconds of continuous fair or nominal thermals. High refresh requires a separate continuous nominal interval. Critical 20 FPS protection, display ceiling, menu cap, and user limits remain. Static FPS label from 0.1.12 is unchanged: no animated system-button title refresh. New portable regression tests cover recovery, pressure, high-memory device eligibility and texture budget. Public version 0.1.12.1; Apple bundle version 0.1.12/build 15. CI and physical-device tests are mandatory before release; all Apple devices and sustained 60/120 FPS cannot be guaranteed from source review alone. Unsupported desktop helpers and APIs remain unavailable. No public release/tag published.

### Publication record — December 8, 2026

Build #99 (commit `bd2f811f6c577d4ce882e37ef281273b389471e5`) completed successfully, including portable policy tests, iOS compilation and package checks. The exact CI package was downloaded and checksum/metadata verified by [publishing workflow](https://github.com/mftfm/PT-iOSwos/actions/runs/48012072052), then published as [v0.1.12.1](https://github.com/mftfm/PT-iOSwos/releases/tag/v0.1.12.1) with the unsigned IPA, SHA-256 and source commit. The release is a pre-release; the earlier A15 device reports do not establish device validation of this exact binary. The recommended hardware target is A14+ and M-series iPads running iOS/iPadOS 18+; see the [README device matrix](../README.md#compatibility) for the distinction between intended and verified compatibility.
