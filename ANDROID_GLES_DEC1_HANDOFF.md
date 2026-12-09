# Android GLES — December 1 clean-port handoff

Updated: 2026-12-05

## Current branch and source baseline

- Repository: https://github.com/JamesHarris92/Blender-S10-Fork
- Active work branch: `android-gles-dec1`
- Created directly from the fork's clean `android` branch.
- `android` is verified against the Wide Support December 1 source tag `v5.3.0-android.20261130` from https://github.com/simfeo/blender.
- This branch is deliberately clean: no commits from the previous 68-commit `android-gles-first-test` experiment have been copied over.
- Historical `android-gles-first-test` remains archived for reference only.
- Do not develop on `android-gles-first-test` or `android-vulkan-diagnostic`.

## Goal

Investigate whether Blender can run through OpenGL ES on the Samsung Galaxy S10+ (SM-G975U / beyond2qltesq, Adreno 640, Android 12/API 31), as a separate backend-porting effort. User explicitly authorized restarting the GLES project on the December 1 source base.

This is not a driver toggle. The December 1 Wide Support Android release is Vulkan-focused; GLES requires a real port of Blender's OpenGL backend and Android context/build route.

## User constraints and workflow

- User is Android-only, has no PC, and cannot build/test locally.
- User expects us to do the technical work and only ask for a phone test when there is a valid APK.
- Keep user updates short and avoid large tool dumps (they can crash the Android app).
- Be precise about what is source-reviewed versus compiled versus device-tested.
- Maintain this handoff after meaningful changes.
- Never claim a build or test succeeded unless verified.

## Prior GLES experiment — historical reference only

The old branch `android-gles-first-test` was 68 commits ahead of `android`, 0 behind. It contained many exploratory changes and no successful APK. Its handoff is:
https://github.com/JamesHarris92/Blender-S10-Fork/blob/android-gles-first-test/ANDROID_GLES_TEST_HANDOFF.md

Some individual ideas may be useful, but do not transplant the branch wholesale. Reviewed examples:

1. `725978f918` — guarded desktop-only GL state operations in `gl_state.cc` using `epoxy_is_desktop_gl()`.
2. `e2241eb8b3` — guarded desktop stereo/default framebuffer selectors in `gl_context.cc`; mapped GLES logical front/back wrappers to `GL_BACK`. This alias needs careful validation.
3. `9b180cacf9` — replaced two `glDrawBuffer` calls with `glDrawBuffers(1, ...)`.
4. `bcadd9b` — replaced persistent-mapped SSBO readback with map-after-fence readback. This is a broad behavioral change and must be reviewed against GLES 3.2 guarantees and all call sites before reuse.
5. Old branch also changed SDL context creation to request ES 3.2/3.1/3.0 on Android. This needs to be integrated with the correct Android SDLActivity packaging route, not a custom NativeActivity package.

## Confirmed GLES blockers from prior source investigation

These were identified in the old handoff, not yet revalidated against all current Dec 1 files:

- Shader preambles are desktop GLSL 4.30-oriented. A GLES path needs `#version 320 es`, ES precision declarations, and API-appropriate extension/builtin handling.
- Vertex shader setup depends on `GL_ARB_shader_draw_parameters` and `gl_BaseInstanceARB`. GLES needs a verified `GL_EXT_shader_draw_parameters` equivalent or a correct draw/batching fallback. Do not silently replace base instance with zero.
- Desktop-only extension names and shader built-ins must be filtered per API. Keep desktop shader generation unchanged.
- `gl_batch.cc` uses desktop base-instance draw entry points for normal draws; indirect and multi-draw-indirect paths also need API/extension-aware wrappers or correct fallbacks.
- Geometry/compute shader support and extension behavior need to be checked on actual GLES 3.2.
- Default framebuffer semantics, read/draw buffer selectors, state calls, SSBO readback, and sync behavior require review.
- First target should be launch/Workbench smoke testing, not full EEVEE or broad rendering feature parity.

## Build-system findings

- The clean `android` source has `build_files/android/build_apk.sh` and its own Android APK packaging script. It configures the Android target with Vulkan and the Android dependency prefix.
- The prior GLES handoff says the SDLActivity path was a separate root CMake + `release/android` Gradle staging route, while the checked-in Android APK script was NativeActivity/Vulkan-oriented. This must be rechecked before changing build files.
- The old experimental branch had no reliable build workflow that produced an installable/tested GLES APK.
- GitHub source access does not itself compile Blender. Do not invent a runner or claim source commits are test builds.
- Preserve the SDL Java activity, Gradle manifest, native libraries, ABI, signing, and app packaging as one coherent path.

## Work completed on this clean branch

- Created `android-gles-dec1` directly from `android`.
- Re-read the clean baseline Android build script and Android platform CMake setup.
- Re-read old GLES handoff and inspected diffs for the state, framebuffer, and SSBO compatibility changes listed above.
- No GLES code has yet been ported onto this branch.
- No build has been started.
- No APK exists.
- No phone test has been performed.

## Next steps

1. Revalidate every claimed GLES blocker against the clean December 1 source files.
2. Trace how the December 1 source selects the GHOST backend, SDL context, Android Activity/Gradle packaging, and CMake options. Determine whether the existing app route can support an ES context without replacing its packaging.
3. Establish an explicit GLES capability/extension matrix for GLES 3.2 and the required Adreno/Turnip-independent features.
4. Port in small, isolated layers: context selection and backend detection; shader language generation; draw calls/base-instance handling; framebuffer/state compatibility; then storage/readback only where required.
5. Preserve desktop GL and Vulkan behavior by making GLES branches explicit and opt-in.
6. Before any APK is offered, verify the exact Android Activity classes in DEX, manifest/activity consistency, ABI, expected SDL/native libraries, and APK signature.
7. Only ask the user to install after static APK checks pass.

## Key links

- Clean baseline: https://github.com/JamesHarris92/Blender-S10-Fork/tree/android
- Active GLES branch: https://github.com/JamesHarris92/Blender-S10-Fork/tree/android-gles-dec1
- December 1 release notes: https://blenderandroid.github.io/updates/2026-12-01-main-v5-3-0-android-20261130/
- Historical GLES branch: https://github.com/JamesHarris92/Blender-S10-Fork/tree/android-gles-first-test


## Additional build-path review (2026-12-05)

- The previous GLES workflow `.github/workflows/android-gles-test.yml` was only present on the old experimental branch; the clean December 1 branch has no such workflow.
- That old workflow used Ubuntu 24.04, Java 17, Android API 31, NDK package `30.0.14904198`, LFS/submodule downloads, and called the modified `build_apk.sh lite`.
- The old `build_apk.sh` change was not just a backend toggle: it switched the output from the native APK package script to a Gradle assemble target and copied the resulting SDL/Gradle APK. The clean baseline script still follows the Vulkan/native package path. Any new workflow must be rebuilt intentionally from clean source, not copied as-is.
- The old branch changed the manifest's Vulkan feature from required to optional. That is reasonable for a GLES-only APK but should be applied only as part of a coherent GLES build flavor; do not weaken the default Vulkan manifest on the clean branch.
- The old branch changed CMake's Android OpenGL option to experimental opt-in and added `BLENDER_ANDROID_GLES` in `platform_android.cmake`, selecting SDL and disabling Vulkan/NativeActivity for that flavor. This is the broad build-system switch that needs to be audited carefully before porting.
- The old workflow used NDK package `30.0.14904198`, while the clean `BUILDING.md` specifically documents `30.0.14904198-beta1`. Resolve that version discrepancy against the actual prebuilt dependency toolchain before creating a new workflow.
- The old branch's workflow/build route is therefore not yet proven valid and has never yielded a tested APK. Keep it as a reference, not as a trusted build recipe.


## First implementation pass ported onto the Dec 1 base (2026-12-05)

User confirmed to proceed with the same GLES approach as the earlier experiment, but explicitly preserve the December 1 source baseline. The old branch is being used as a reference, not merged wholesale.

Changes now committed on `android-gles-dec1`:

1. Root `CMakeLists.txt` — Android now exposes an opt-in `WITH_OPENGL_BACKEND` option, default OFF. Other platforms retain their existing behavior.
2. `build_files/cmake/platform/platform_android.cmake` — added `BLENDER_ANDROID_GLES` option. When enabled, Vulkan header/library setup and the NativeActivity Vulkan/adrenotools setup are skipped; the GLES flavor selects SDL, OpenGL, and disables NativeActivity. The default remains the original Vulkan path.
3. `GHOST_WindowSDL.cc` and `GHOST_SystemSDL.cc` — Android SDL window and offscreen contexts now request an OpenGL ES 3.2 context, falling back through 3.1 and 3.0. Non-Android retains desktop GL 4.6 down to 4.3.

Relevant commits:
- `760c6aaa7ff36b86fe6b7c51f78591124f8d49e0` — opt-in Android OpenGL CMake option.
- `781df1a5c6e455eac738e7194f000c7035cf3c9d` — separate GLES SDL path from Vulkan setup.
- `bb473ea6341d45437d6bff13833c5001cb8fffa7` — preserve GLES SDL/OpenGL selections in Android feature toggles.
- `2989d9bb077c7f8098f72faa311cc53df81eea58` — Android SDL window requests ES context.
- `cbc422298d4b3d27e2f3d48b63e3abcef294de6c` — Android SDL offscreen context requests ES context.

Important review note:
- These are source edits only. No configure, compile, APK build, or device test has been run.
- The original `android` branch and its Dec 1 source files remain unchanged. All work is isolated to `android-gles-dec1`.
- The GLES path is not yet complete. OpenGL backend detection/capability gating, GLES shader preambles, desktop-only draw calls, and framebuffer/state compatibility still need porting and review.
- The existing Gradle SDLActivity APK route and its dependencies still need to be wired into a reproducible build workflow. Do not use the Vulkan NativeActivity package script for this flavor.


## GLES default selection (2026-12-05)

User correctly pointed out that leaving the experimental GLES flavor OFF by default would cause a normal Android configure on this work branch to select the Vulkan/NativeActivity route instead. Since this branch is specifically the S10+ GLES port, both options are now ON by default here:

- Root `WITH_OPENGL_BACKEND`: default ON for Android on this branch.
- `BLENDER_ANDROID_GLES`: default ON in `platform_android.cmake`.

The clean `android` branch is unaffected and remains the original December 1 Vulkan baseline. This default change is isolated to `android-gles-dec1`.

Commits:
- `4a96f2cdff9d1878afda36a399e64afb83a974d6`
- `e9044fc7b1c419ec5a5b7bbbd74a3e577a3ec00e`

This makes the CMake configuration select GLES by default on the port branch; it does NOT yet prove the final APK packaging/build workflow is selecting the SDLActivity/Gradle route. That still needs to be completed before a test APK is safe to hand over.


## Packaging and GPU source inspection (2026-12-05, continued)

Reviewed the actual December 1 branch files directly:

- `build_files/android/apk/package.sh` explicitly assembles the NativeActivity APK itself (comment: no Gradle). It stages `libblender.so`, C++ runtime, Python, Blender scripts/datafiles/assets, optional Turnip support, and the runtime ZIP. It does not compile or package SDLActivity.
- `build_files/android/apk/app/src/main/AndroidManifest.xml` declares `org.blender.blender.BlenderActivity` as a NativeActivity and sets `android.app.lib_name=blender`. It advertises Vulkan as optional, but the runtime remains Vulkan-oriented.
- The repository also contains a separate legacy `release/android` Gradle project with SDL 3.4.2 Java classes, including `org.libsdl.app.SDLActivity`. Its presence alone does not prove it is a compatible packaging route for the current December 1 BlenderActivity/native startup code.
- Therefore, the previous assumption that the existing Gradle SDLActivity project can simply be selected for this GLES port is not established. The new GLES packaging path must be traced end-to-end: CMake target/backend selection, native entry point, Java Activity, JNI/native library loading, runtime asset extraction, and final manifest.

GPU source findings:

- Clean December 1 `source/blender/gpu/opengl/gl_batch.cc` directly calls desktop base-instance functions in normal indexed and non-indexed draws: `glDrawElementsInstancedBaseVertexBaseInstance` and `glDrawArraysInstancedBaseInstance`. Its indirect and multi-draw paths also call the corresponding desktop APIs. These are confirmed GLES blockers unless capability-checked equivalents/fallbacks are implemented.
- Clean December 1 `source/blender/gpu/opengl/gl_context.cc` constructs default framebuffer wrappers using `GL_FRONT_LEFT` and `GL_BACK_LEFT` when the native default framebuffer ID is zero, and creates stereo wrappers using desktop buffer selectors. GLES needs a reviewed default-framebuffer mapping; blindly reusing desktop selectors is unsafe.
- Clean December 1 `source/blender/gpu/opengl/gl_state.cc` unconditionally enables desktop-only or non-portable state such as `GL_TEXTURE_CUBE_MAP_SEAMLESS`, `GL_MULTISAMPLE`, `GL_PRIMITIVE_RESTART_FIXED_INDEX`, `GL_POLYGON_SMOOTH`, `GL_LINE_SMOOTH`, and `GL_PROGRAM_POINT_SIZE`. Each use needs a GLES support check or a correct GLES equivalent/no-op.
- `gl_shader.cc` is the shader compilation/generation path and requires further targeted inspection around the actual version preamble and extension generation before changing it. No speculative shader rewrite has been made.

No source changes were made during this inspection. No build has been started and no APK exists. The next task is to settle the launch/packaging architecture against the exact Dec 1 source before writing a workflow, then implement the confirmed GLES API compatibility gaps in small isolated changes.


## GLES backend gate and shader preamble inspection (2026-12-05)

Further targeted inspection of clean December 1 source confirms that merely creating an ES 3.2 context will not make Blender's GL backend accept it:

- `source/blender/gpu/opengl/gl_backend.cc` marks every implementation below desktop OpenGL 4.3 unsupported via `epoxy_gl_version() >= 43`. It also unconditionally requires desktop extension names `GL_ARB_shader_draw_parameters`, `GL_ARB_clip_control`, and `GL_ARB_get_texture_sub_image`. A GLES 3.2 implementation needs GLES-aware version and capability checks, and explicit equivalents/fallbacks where available. Do not just bypass the support gate: later code relies on these features.
- The same backend queries SSBO limits across vertex, fragment, and compute stages and requires at least 12 binding locations. This must be validated against GLES 3.2 limits and the actual S10+ driver.
- `source/blender/gpu/opengl/gl_shader.cc` hardcodes `#version 430` in all four shader-stage preambles. The vertex preamble enables `GL_ARB_shader_draw_parameters` and maps `gpu_BaseInstance` to `gl_BaseInstanceARB`. GLES needs a separate `#version 320 es` path, precision declarations where required, and a verified shader-draw-parameters extension or a semantically correct draw fallback. Geometry-stage support also needs to be feature-gated; do not assume all existing shader stages/features are available on ES.
- These checks are initialization blockers before the previously identified state/framebuffer/draw-call issues. Porting should therefore start with a clear GLES capability table and API-specific shader preamble, not a blanket version substitution.

No source edits or build attempts were made in this inspection. Handoff update commit records the exact confirmed blockers; active branch remains isolated from `android`.


## First GLES shader/backend/draw adapter pass (2026-12-05)

Implemented and committed the first targeted GLES compatibility layer on `android-gles-dec1`:

1. `source/blender/gpu/opengl/gl_shader.cc` — all four shader-stage preamble builders (vertex, geometry, fragment, compute) now branch on `epoxy_is_desktop_gl()`. GLES gets GLSL ES 3.20 (`#version 320 es`), high-precision float/int defaults, stage defines, array compatibility, and the GLES derivative-control extension only when detected. Desktop GLSL 4.30 generation remains in its original branch.
   - Important limitation: GLES has no core shader-side BaseInstance builtin. For now the GLES preamble maps `gpu_BaseInstance` to zero and `gpu_InstanceIndex` to `gl_InstanceID`; this is explicitly provisional, not a full base-instance adapter.
2. `source/blender/gpu/opengl/gl_backend.cc` — backend version gate now accepts desktop GL 4.3+ or GLES 3.2+, instead of rejecting every non-desktop context. Desktop-only ARB extension and SSBO checks are now limited to desktop GL; GLES startup is marked experimental/incomplete rather than being rejected solely because it lacks desktop ARB extension names.
3. `source/blender/gpu/opengl/gl_batch.cc` — direct GLES instanced draws use GLES draw entry points and reject nonzero base-instance requests rather than silently drawing with incorrect instance data. Desktop draw calls remain unchanged.

Commits:
- `e8441ae37b7d878332ca905132dc269f152529b7` — GLES 3.2 shader preamble adapters.
- `f90dd78da6eef2aa7e4a3cb996faaf357af7a37f` — GLES-aware backend version gate.
- `472413593cf42f3c3eb96d741ac6a090c9eec362` — guarded GLES direct instanced draw path.

Compatibility caveats still open:
- Complete base-instance semantics for shader-side indexing and instanced attributes; GLES `EXT_base_instance` provides draw/attribute-offset entry points but does not by itself provide the desktop `gl_BaseInstanceARB` shader builtin. The temporary zero-base guard is safe against silently wrong draws but may stop code paths that request nonzero base instances.
- GLES indirect/multi-draw-indirect support and command structure handling.
- The shader preamble is not yet validated against every generated shader: extension macro dependencies, unsupported desktop GLSL constructs, and actual ES compiler diagnostics still need a real build/device pass.
- Backend capability initialization and all desktop-only state/framebuffer calls still need a complete GLES audit.

Validation status: source-level inspection only. No compile/configure/Gradle package/APK build or device test has been run. The December 1 `android` baseline is untouched.


## GLES state, texture, framebuffer, and capability adapters (2026-12-05)

Additional targeted compatibility changes are now committed:

- `gl_state.cc`: ported the reviewed GLES guards from the earlier experiment. Desktop-only seamless-cubemap/multisample enables, provoking-vertex and clip-control calls, polygon/line smoothing, and desktop program-point-size state are skipped on GLES. GLES vertex shaders own point size.
- `gl_framebuffer.cc`: two single-buffer selections now use `glDrawBuffers(1, ...)` instead of desktop `glDrawBuffer`.
- `gl_texture.cc`: texture views now use `GL_OES_texture_view` when available and fail cleanly when unsupported; GLES 2D texture readback uses a temporary framebuffer plus read-pixels path because GLES 3.2 lacks desktop `glGetTextureSubImage`. The initial fallback intentionally rejects non-2D readback rather than silently returning incorrect data.
- `gl_backend.cc` capability initialization now uses GLES 3.2 version assertions, queries varying limits with `GL_MAX_VARYING_VECTORS`, and reports geometry shader/multi-viewport/sRGB-view/stencil-texturing/derivative-control support according to API-specific capability checks. Derivative control recognizes `GL_OES_derivative_control` on GLES.

Commits:
- `84fb57f9d0ad60fc1480c8d0e6dbb8ed9de22e62` — GLES texture-view and readback fallbacks.
- `b6c21046ab5b12cf433ca905132dc269f152529b7` — desktop-only GL state guards.
- `c93ff007e79e716ede3b8836ed7235caf3bf4aa0` — GLES-compatible framebuffer draw-buffer calls.
- `e68a5cb29336bff6d09b33f6753c6b65e31ba071` — GLES 3.2 capability initialization.

Review note: the state and framebuffer changes were compared line-by-line against the previous experimental branch before being ported; only the GLES-specific hunks were carried over. The original December 1 `android` branch remains unchanged.

Still open: full indirect/multi-draw and base-instance handling, audit of every desktop-only API/extension, texture view/readback coverage beyond the initial fallback, and shader-source validation. No build or device test has been run yet.


## GLES indirect draw guard (2026-12-05)

- `gl_batch.cc` now has an explicit GLES branch for multi-draw-indirect. A single indirect command is routed through the GLES single-draw indirect entry point; counts greater than one are rejected with an explicit assertion/early return until a verified GLES multi-draw extension or CPU fallback is implemented. Desktop multi-draw remains unchanged.
- Commit: `136a94ba897081d35a94ef4d1ebaac3ec244b7a5`.
- This is a correctness guard, not complete feature parity. GLES indirect command base-instance semantics still need validation/adapter work.


## GLES packaging correction and first CI build started (2026-12-05)

### Important CMake correction
A fresh end-to-end review found an unconditional Vulkan setup block immediately after the GLES/Vulkan conditional in `build_files/cmake/platform/platform_android.cmake`. It re-enabled `WITH_VULKAN_BACKEND` and `WITH_GHOST_ANDROID` even when `BLENDER_ANDROID_GLES=ON`, defeating the GLES selection. Removed that duplicate unconditional block; the Vulkan headers/loader/adrenotools setup now remains inside the non-GLES branch only.
- Commit: `78b6f15e149389263691db228faa23fa4872e609`.

### Dependency correction
The Android platform file did not explicitly discover Epoxy or SDL3 even though the GLES path requires both. Added `find_package_wrapper(Epoxy REQUIRED)` and conditional `find_package_wrapper(SDL3 REQUIRED)` when `WITH_SDL` is enabled.
- Commit: `38aa260985488ffc3fa656fae66d1e9be5f109e5`.

### First automated build workflow
Created `.github/workflows/android-gles-test.yml`. It:
- Uses Ubuntu 24.04, Clang 18, Java 17, Android API 31 / platform 35, build-tools 35.0.1, NDK r30 beta1.
- Fetches Blender LFS assets from projects.blender.org and initializes the Linux host-tools and Android arm64 dependency submodules.
- Builds the lite host code generators, configures the dedicated Android GLES flavor, then runs the standard CMake/Gradle `gradle_assemble` packaging route (not the legacy NativeActivity packager).
- Checks the resulting APK and uploads it as a 14-day GitHub Actions artifact.

Workflow commit: `636ea0f83d299b5b4fa89499ac3ef3b7538919f2`.
First build run has been successfully queued by GitHub:
- Run ID: `47506332196`
- URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47506332196
- Trigger: push to `android-gles-dec1`
- At handoff update time: queued; no build result or APK yet.

This is the first actual CI build attempt. A queued run only confirms the workflow was accepted; it does not mean compilation or APK assembly has succeeded. The first result will expose real configure/compile/packaging blockers. The original December 1 `android` Vulkan branch remains unchanged.



## First CI attempt failed before Blender build; SDK setup corrected (2026-12-05)

The first automated run did start, but failed during the Android SDK setup step before dependency fetching, CMake configuration, compilation, or APK packaging.

- Run: [47506332196](https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47506332196)
- Job: `145631334067`
- Failed step: `Configure Android SDK and NDK`
- Exact cause in log: `sdkmanager tools` followed by `Warning: Failed to find package 'tools'`; the setup action exited with code 1.
- No Blender source was compiled and no APK was produced. This result says nothing about GLES source compatibility.

Google has retired the standalone Android SDK `tools` package. The setup action's older v3 default still requested it. Corrected the workflow by explicitly setting the setup action's package list to `platform-tools`; command-line tools and `sdkmanager` are already installed by the action, and the workflow separately installs the pinned build-tools/platform/NDK packages in the next step.

- Fix commit: `1ee7dd2bdbe7ecb3a4636dca5acf0be765eed87d`
- Workflow file: `.github/workflows/android-gles-test.yml`
- The change should trigger a fresh run on `android-gles-dec1`. Check the new run and continue from its first failure/success. Do not treat this SDK setup fix as a successful build.
- Original December 1 `android` branch remains untouched.


## Dec 5 CI correction — NDK package identifier

The second CI attempt (run 47506610817, commit 1ee7dd2) passed SDK setup but failed at “Install pinned Android packages” because it requested the literal package ID `ndk;30.0.14904198-beta1`. The Android SDK package identifier does not include the beta suffix: it is `ndk;30.0.14904198`, installed under `$ANDROID_HOME/ndk/30.0.14904198`. The build documentation had conflated the display label/version suffix with the SDK package path. The previous experimental workflow also used the unsuffixed identifier; that known-good detail was missed.

Corrected together:
- `build_files/android/env.sh`: default NDK directory changed to `30.0.14904198`.
- `build_files/android/BUILDING.md`: install command uses package ID `ndk;30.0.14904198` and enables channel 3 so preview packages are visible.
- `.github/workflows/android-gles-test.yml`: installs the same exact package ID with `--channel=3`.

Do not downgrade to NDK r28 or older. The Android arm64 prebuilt dependency bundle requires NDK r30; this is a package-path correction, not a toolchain downgrade.


## Dec 5 CI result — first native host-tools compile error

Third CI run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47506948518 (run `47506948518`, commit `2768e8dd78505671464f72861ee8bcca4dc93c1d`). Android SDK/NDK setup, pinned packages, LFS + both prebuilt dependency submodules, and the GLES configuration/dependency verification all passed. Native host code generator compilation began and stopped at 104/345 objects in `source/blender/blenlib/intern/kdtree.cc:134`:

`error: use 'template' keyword to treat 'allocate_array' as a dependent template name`

Corrected the call from `this->allocator->allocate_array<Node>(batch_size)` to `this->allocator->template allocate_array<Node>(batch_size)`.

Fix commit: `b470e2288849c30072b198a1192ce888e304162d`.

The next CI run will verify this compile fix and continue building host tools. Android target configuration and APK assembly have not yet run. Do not call this an APK build or a device-tested result.


## Dec 5 CI run #4 — target compile failure and root-cause corrections

Run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47508239582 (commit `9c9d98f8e0f8ee6ae1cfef052a8c8c6fa59ea3d7`).

What passed: SDK/NDK package installation, LFS and dependency downloads, configuration checks, native host tools, and Android GLES CMake configuration. The Android target then compiled to approximately 2,439/7,726 Ninja actions before failing in `source/blender/blenlib/intern/array_utils.cc:208` because `std::atomic_ref` was unavailable.

Two separate workflow/build defects were identified:

1. **Wrong NDK actually selected.** Although NDK r30 was installed, `android-actions/setup-android@v3` had already exported `ANDROID_NDK_ROOT` pointing at NDK 27.3. `env.sh` intentionally preserves an existing `ANDROID_NDK_ROOT`, so the compiler command used `/ndk/27.3.13750724`. The workflow now explicitly exports `ANDROID_NDK_VERSION=30.0.14904198` and `ANDROID_NDK_ROOT=$ANDROID_HOME/ndk/$ANDROID_NDK_VERSION` before sourcing env.sh in both target configure and compile steps, and checks the selected path.

2. **The atomic_ref polyfill was not reaching C++ compilation.** The platform file used `string(APPEND CMAKE_CXX_FLAGS ...)` while it is loaded during toolchain initialization, before `project()` initializes compiler flags. The generated compiler command therefore contained no `-include atomic_ref_compat.hpp`. Replaced this with C++-only directory `add_compile_options` entries, which persist through compiler initialization and apply to Android C++ targets.

These are corrections to the actual causes visible in the build log, not speculative edits to Blender's algorithm. The next CI run must confirm that the compiler command selects NDK r30 and includes the compatibility header before proceeding. No APK was produced in run #4. Do not describe the build as successful until the APK is assembled and package contents verified.


## Dec 5 CI run #5 — EGL headless context link failure

Run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47510589939 (commit `e3ddd7b97f177c44f9a8cb25fff64b0a92143cd8`).

The two prior fixes are now confirmed by the build: the configure and compile steps used the explicitly selected NDK r30, the atomic_ref compatibility header was accepted, and the Android target compiled through to the final link stage. The link then failed with an undefined reference to `GHOST_ContextEGL::GHOST_ContextEGL(...)`, originating from `GHOST_SystemHeadless::createOffscreenContext()` in `GHOST_SystemHeadless.hh`.

Root cause: `GHOST_SystemHeadless.hh` selected its Linux EGL offscreen-context branch using `defined(__linux__)`. Android's Clang target also defines the Linux platform macro, so that branch was compiled for Android. But `intern/ghost/CMakeLists.txt` deliberately compiles `GHOST_ContextEGL.cc` only under `UNIX AND NOT APPLE AND NOT ANDROID`; the Android GLES window path uses SDL's `GHOST_ContextSDL` instead. Thus the Android object referenced an EGL constructor that was correctly absent from the Android source list.

Fix committed: restrict the Linux-only headless EGL branch to non-Android with `&& !defined(__ANDROID__)`. This leaves normal Linux EGL builds unchanged and prevents Android from creating an unsupported Linux-headless EGL reference. Android's actual SDL window/offscreen context implementation remains the selected GLES context path.

No APK was produced in run #5. The next build should verify this platform-guard correction and continue to APK packaging. The original `android` Vulkan branch remains untouched.


## Dec 5 CI run #6 — headless EGL reference and Vulkan still enabled

Run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47517164495 (commit `70a1ea18e1ebdf229b49cc5e6b2d161703d7c1c2`).

Run #6 confirms the NDK r30 selection and atomic_ref compatibility fix. The Android target compiled to 4,731/7,726 actions before failing in `GHOST_ISystem.cc` while including `GHOST_SystemHeadless.hh`: `GHOST_ContextEGL` was unknown. The previous correction excluded Android from the EGL include but did not exclude Android from the corresponding OpenGL offscreen-context switch case. Applied the same `!defined(__ANDROID__)` guard to that case; Android GLES uses SDL contexts, not the Linux headless EGL context.

The compile command also unexpectedly contained `-DWITH_VULKAN_BACKEND`, despite the GLES platform file setting the normal CMake variable OFF. Root cause is CMake option/cache precedence: later root options can re-enable cached defaults. The GLES platform block now force-sets the four relevant options in the cache: Vulkan OFF, Android NativeActivity OFF, SDL ON, OpenGL ON. The CI configure command also passes those explicit `-D` values and prints the resulting cache entries so the configuration is auditable before the long compile begins.

Next run must confirm cache output exactly shows `WITH_VULKAN_BACKEND:BOOL=OFF`, `WITH_GHOST_ANDROID:BOOL=OFF`, `WITH_GHOST_SDL:BOOL=ON`, and `WITH_OPENGL_BACKEND:BOOL=ON`. The compile command must no longer contain `-DWITH_VULKAN_BACKEND`. No APK was produced in run #6.


## Dec 5 CI run #15 — build completed, Gradle staging lost NDK path

Run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47521468293 (commit `88543c59fd61fadba16f6b4ed6af8170e8fcdb79`).

This run is the first to complete all setup, dependency retrieval, host-tool compilation, Android GLES configuration, and the full Android target compilation/install phase. The CMake cache output confirmed the intended backend values: `WITH_VULKAN_BACKEND=OFF`, `WITH_GHOST_ANDROID=OFF`, `WITH_OPENGL_BACKEND=ON`; SDL is enabled in the cache (the workflow grep output showed the other three values; verify SDL in future cache output if needed).

Failure occurred only when Ninja invoked the Gradle staging script. The generated command contained `-DANDROID_NDK_ROOT=` (empty), and `platform_android_stage.cmake` stopped with `Gradle staging: No LLVM toolchain in`. The workflow exported the NDK root in the shell, but the CMake variable `ANDROID_NDK_ROOT` was not populated by the NDK toolchain file. `platform_android_gradle.cmake` forwards the CMake variable into the standalone staging script, so the shell environment alone was insufficient.

Fix committed to the active branch: `51cbd54e9fb98326054722b1b2bc7766f755c0f8`. The Android configure command now explicitly passes `-DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT"` into CMake. This preserves the selected NDK r30 path in the generated build system and lets the staging script locate LLVM tools and `libc++_shared.so`.

No APK was produced in run #15. Next CI run should pass Gradle staging, then attempt Gradle APK assembly. Do not confuse this staging failure with an Android runtime or GLES failure; no device test has happened yet.


## Dec 5 CI run #16 — first successful GLES APK (2026-12-05)

Run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47565588586
Commit built: `51cbd54e9fb98326054722b1b2bc7766f755c0f8`
Job: `145816495145` — completed successfully.

The missing NDK path from run #15 is fixed. Run #16 completed the full workflow and uploaded artifact:
- Artifact: `blender-android-gles-first-test`
- Artifact ID: `15953604241`
- APK inside ZIP: `blender-5.3.0-android-gles-test.apk`
- APK size: 321,720,363 bytes
- Artifact ZIP size: 316,879,175 bytes
- SHA-256 of uploaded ZIP: `5cc01c1eab78d94721066537f45cc0cdcff1ea7cf9cbad7783d756311bf75070`
- Artifact expires: 2026-12-19
- Download from the run's **Artifacts** section: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47565588586

Static package inspection performed after the successful run:
- APK contains Android DEX files (`classes.dex` through `classes5.dex`).
- DEX contains `org.libsdl.app.SDLActivity` (confirmed in classes3.dex/classes4.dex) and `org.blender.blender.BlenderActivity` (confirmed in classes4.dex). This resolves the prior SDLActivity packaging mismatch that caused the earlier Vulkan diagnostic APK to crash before graphics initialization.
- APK contains arm64-v8a `libblender.so`, `libSDL3.so`, and `libc++_shared.so`.
- This is a real arm64 APK artifact, not just a successful source compile.

Validation boundary:
- CI success and static APK contents are confirmed.
- The APK has NOT yet been installed or run on the Samsung Galaxy S10+.
- Runtime GLES context creation, Blender startup, and actual rendering remain untested. This is the first device test build, not a claim of working Blender yet.
- Next step: user installs the APK on the S10+ and reports whether it installs, launches, reaches UI/Workbench, and whether it crashes. If it fails, capture Android crash/logcat details and iterate from the exact runtime failure.


## First S10+ runtime crash — bugreport analysis (2026-12-05)

User installed and launched the first successful GLES APK on the Galaxy S10+ and supplied a full Android bugreport ZIP:
`bugreport-beyond2qltesq-SP1A.210812.016-2026-12-05-14-01-55.zip`.

### Confirmed device evidence

- Device fingerprint: `samsung/beyond2qltesq/beyond2q:12/SP1A.210812.016/G975USQU9IXE3:user/release-keys`.
- Two fresh native tombstones were captured during the test: `FS/data/tombstones/tombstone_19` and `tombstone_20`.
- Both are `SIGSEGV`, `SEGV_MAPERR`, fault address `0x0`: a null-pointer dereference.
- Both crashes occur on thread `SDLThread` inside `libblender.so`, with the same Build ID `7c6be217600d6389bd84dc2dffa4c66a3e932573`.
- Both backtraces have the exact same native offsets:
  - `#00 pc 0x356b078 libblender.so`
  - `#01 pc 0x37260e0 libblender.so`
  - `#02 pc 0x3536bd0 libblender.so`
  - `#03 pc 0x23f72b4 libblender.so`
  - `#04 pc 0x23fd75c SDL_main+488`
- The first crash occurred about 11 seconds after process start; the immediate relaunch reproduced the same crash about 2 seconds after process start. This is repeatable, not a one-off.
- APK static packaging checks had already confirmed the SDLActivity Java classes and native SDL library are present. This is now a runtime native-code failure, not the earlier missing-SDLActivity packaging issue.

### Strong lead: SDL Android single-window restriction

Inspection of the tombstone's captured memory found SDL diagnostic text indicating:
`Invalid window` and `Android only supports one window`.

The exact SDL message is also present in the APK's `libSDL3.so` string table. This makes a failed second SDL window creation the leading hypothesis. It is not yet proven which Blender startup path requests the extra window.

Relevant source reviewed on `android-gles-dec1`:

- `intern/ghost/intern/GHOST_WindowSDL.cc`: constructor calls `SDL_CreateWindow(...)`. If that returns null, it still immediately calls `setDrawingContextType(type)` without first rejecting the null `sdl_win_`. That can pass an invalid window into context creation and plausibly produce the observed null dereference.
- `intern/ghost/intern/GHOST_SystemSDL.cc`: `createWindow()` constructs `GHOST_WindowSDL` and only checks `window->getValid()` after the constructor has already attempted context creation. It does not preflight/guard SDL's single-window restriction.
- SDL3's own library strings include `Android only supports one window`.

### Next investigation / fix plan

1. Symbolize the repeated native offsets against matching unstripped build symbols or produce a symbol-enabled diagnostic build. The APK's `libblender.so` is stripped, so local `addr2line` cannot resolve the internal frames.
2. Trace all startup calls that can request a GHOST/SDL window, especially any secondary startup/splash/temporary window, and determine why SDL believes a window already exists.
3. Add robust null handling immediately after `SDL_CreateWindow`: if creation fails, capture/report `SDL_GetError()`, do not call `setDrawingContextType`, do not call window APIs on the null handle, and return an invalid GHOST window cleanly. This prevents the current null dereference but alone may not make Blender usable if startup truly requires multiple windows.
4. Implement or select a single-window Android startup strategy if the trace confirms Blender requests a second window. Preserve normal desktop behavior.
5. Build a diagnostic APK and verify the new failure mode before attempting broader GLES rendering work.

No source fix has been committed for this crash yet. The current test APK is confirmed to crash on the user's device. The clean `android` Vulkan branch remains untouched.


## Corrected launch chronology and symbol-diagnostic build (2026-12-05)

User clarified the exact test sequence:

1. Fresh install and first launch.
2. Android shows the app's all-files/storage access settings prompt.
3. User accepts the permission and returns; Blender has already crashed.
4. User immediately starts the bugreport.
5. User returns and manually launches Blender a second time; it crashes again.

Interpretation:
- Tombstones 19 and 20 are the two current GLES APK launch attempts. They occurred at 14:01:42 (process uptime 11 seconds) and 14:02:01 (process uptime 2 seconds), respectively.
- Both have identical native backtrace offsets and the same libblender.so Build ID. The crash is repeatable at the same code location.
- The permission/settings transition is part of the first-launch timeline and could interact with SDL's Android pause/resume lifecycle. However, the second launch after permission had already been granted also crashes, so the permission dialog alone is not an adequate explanation.
- Tombstones 17 and 18 in the same bugreport are older crashes from 00:52, with a different app install path/UID and the earlier ClassNotFoundException for org.libsdl.app.SDLActivity. They are historical packaging failures, NOT the current GLES APK's crash. Do not conflate them with tombstones 19 and 20.

Additional source facts:
- BlenderActivity.onCreate() performs runtime extraction and environment setup, calls super.onCreate(savedInstanceState), and then immediately calls requestAllFilesAccessIfNeeded(). The settings activity may therefore interrupt/resume the SDL app while its native startup thread is running.
- GHOST_WindowSDL calls SDL_CreateWindow(...); when that returns null, it currently still proceeds to setDrawingContextType(type), then calls setTitle(title). That is an unsafe null-window path and needs correction if symbolization confirms it is involved.
- Tombstone register memory contains SDL text 'Invalid window' and the string fragment 'Android only supports one window'. This strongly points toward an SDL window failure, but does not yet establish whether the root cause is a second window request, lifecycle/surface loss, or a failed first window. Treat it as a lead, not a proven diagnosis.

### Symbolization work committed

- Updated .github/workflows/android-gles-test.yml to compile the Release configuration with debug information (-O3 -DNDEBUG -g) while retaining Release optimization.
- Added a post-build step to search the build tree for an unstripped libblender.so and extract .debug_info into artifacts/debug/libblender.so.debug, with a candidate list and a notice if no matching debug file is found.
- Workflow update commit: f1e22c51ed363eb0a8a68bfeb441be81b030f005.
- This commit should trigger a fresh CI run on android-gles-dec1. Do not claim symbols were captured until the run artifact is inspected.
- Next step after CI: use the exact matching debug file (verify Build ID against 7c6be217600d6389bd84dc2dffa4c66a3e932573 if symbolizing the current crash) with NDK llvm-addr2line/symbolizer for offsets 0x356b078, 0x37260e0, 0x3536bd0, 0x23f72b4, and 0x23fd75c.
- Do not make a speculative window-count workaround before identifying the failing frames. Once symbolized, inspect the exact startup call chain and implement both the root fix and null-safe SDL window failure handling as appropriate.


### Follow-up: diagnostic workflow validation

- The first workflow-edit commit produced run 17 (47575309712), which failed before creating a job because the workflow YAML contained an accidentally literal `\\n` sequence in the artifact upload path.
- Fixed the malformed path, added a separate debug-symbol artifact upload, and corrected the `.debug_info` section match.
- Current diagnostic workflow commit: `36e8b6e6aaeb1f91f130cf882b9994d51b36b5e9`.
- Run 19: `47575361334` is now accepted and has started a real build job. It is currently at checkout; build and symbol capture are not yet verified.
- No application source changes have been made in response to this crash. The immediate goal is to obtain exact symbols for the existing crash before applying a targeted code fix.


## SDL window failure guard and first-stage diagnostics (2026-12-05)

A targeted source fix has now been committed in GHOST_WindowSDL.cc (commit `48fc8435f078bf78b85d782a9ea53d1169a5a1d2`):

- If SDL_CreateWindow returns null, the constructor now logs SDL_GetError() on Android and returns immediately. It no longer passes a null SDL_Window pointer into OpenGL context creation or calls window-title APIs on it.
- If an Android GLES context attempt fails, the exact ES version and SDL_GetError() are logged before trying the next fallback version.
- Desktop behavior is unchanged by the added diagnostics; the null-window early return is only a safety guard and applies consistently to the constructor.

This is a defensive fix for a confirmed unsafe code path, not yet a confirmed root-cause fix. If the actual window creation fails because of SDL's one-window restriction, this prevents the secondary null dereference and exposes the original SDL error in logcat. If window creation succeeds but GLES context creation fails, the new logs expose the failing context version/error.

The source commit triggers another CI run. No device retest is requested until a new APK is built and the current failure is better understood.


## 2026-12-06 — GLES first-test build #21 completed

- Workflow run #21: `47575433830`, completed successfully.
- Source commit: `48fc8435f078bf78b85d782a9ea53d1169a5a1d2` (`Guard SDL window failure and log GLES context errors`).
- APK artifact ID: `15963710256`, name `blender-android-gles-first-test`, ZIP size 316,879,243 bytes; contained APK `blender-5.3.0-android-gles-test.apk`, 321,722,347 bytes.
- Extracted APK SHA-256: `a6934561138ca584cd707175b4233349bfa63c09c083d9d60388bdc98ee15f91`.
- Package inspection confirms DEX includes `org.libsdl.app.SDLActivity` and `org.blender.blender.BlenderActivity`; arm64 package includes `libSDL3.so`, `libblender.so`, and `libc++_shared.so`.
- Debug-symbol artifact ID: `15962689959`, name `blender-android-gles-debug-symbols`, ZIP size 440,426,625 bytes. Contains `libblender.so.debug` (1,723,563,104 bytes), `candidates.txt`, and `source.txt`.
- Matching Build ID verified in APK's `libblender.so` and `libblender.so.debug`: `2cf542d6601845632a81ba761a4a152e1d1fb8cd`. The earlier device tombstones 19/20 were Build ID `7c6be217600d6389bd84dc2dffa4c66a3e932573`, so those old addresses must NOT be symbolized against this new symbol file. The new symbols are suitable for a fresh crash report from this build.
- Build success and package integrity are verified; device runtime behavior is NOT yet verified. The SDL window guard is diagnostic/defensive, not a confirmed crash fix.
- Test APK was downloaded and extracted locally at `/mnt/data/blender-5.3.0-android-gles-test.apk` for delivery to the user.
- GitHub run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47575433830
- APK artifact: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47575433830/artifacts/15963710256
- Debug-symbol artifact: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47575433830/artifacts/15962689959


## 2026-12-05 — build #21 crash symbolized; Android offscreen-window fix committed

User supplied a second bugreport:
`bugreport-beyond2qltesq-SP1A.210812.016-2026-12-05-18-41-56.zip`.

### New device evidence

- New tombstones: `FS/data/tombstones/tombstone_22` and `tombstone_23`.
- Both occurred on the S10+ (Android 12), process `org.blender.blender`, thread `SDLThread`.
- Both are SIGSEGV / SEGV_MAPERR, fault address `0x0`, process uptime 2 seconds.
- Both have identical backtrace offsets and matching `libblender.so` Build ID `2cf542d6601845632a81ba761a4a152e1d1fb8cd`, exactly matching build #21's debug symbols.
- Crash times: 18:41:41 and 18:42:02 local time.
- This confirms the failure is repeatable and these symbols are valid for both captures.

### Exact symbolized call chain

Using build #21's matching `libblender.so.debug`:

| Offset | Resolved function / source |
|---|---|
| `0x356b178` | `blender::WM_system_gpu_context_activate(GHOST_IContext*)`, `wm_window.cc:3769` |
| `0x37261e0` | `blender::ContextShared::ContextShared()`, `draw_gpu_context.cc:127` |
| `0x3536cd0` | `blender::DRW_gpu_context_create()`, `draw_gpu_context.cc:203` |
| `0x23f73b4` | `blender::WM_init_gpu_offscreen()`, `wm_init_exit.cc:186` |
| `0x23fd85c` | `SDL_main`, `creator_android.cc:91` (inlined `creator_main` startup) |

Source trace:
- `ContextShared::ContextShared()` calls `WM_system_gpu_context_create()`, then immediately activates its result.
- `WM_system_gpu_context_create()` calls `g_system->createOffscreenContext(gpu_settings)`.
- SDL's `GHOST_SystemSDL::createOffscreenContext()` previously constructed `GHOST_ContextSDL` with a null window.
- `GHOST_ContextSDL::initializeDrawingContext()` then attempted to create a second hidden SDL window named `Offscreen Context Windows`.
- SDL Android explicitly reports `Android only supports one window`; the earlier tombstone register memory contained this message and `Invalid window`.
- Therefore the strongest root-cause finding is that Blender's generic offscreen-context path tries to create a second SDL window on Android. The failed offscreen context returns null, then Blender dereferences it at `WM_system_gpu_context_activate()`.

### Fixes committed on active branch

1. Commit `0e88cee19b6bd7423c925e63c089ca645ad18a89` — `GHOST_SystemSDL::createOffscreenContext()` now obtains `SDL_GL_GetCurrentWindow()` on Android and uses the existing application window for the offscreen shared context. If no current window exists, it logs a clear SDL error and returns null. Non-Android retains the existing hidden-window behavior.
2. Commit `388964b934857cf898c80cf453298e901e00cf38` — `GHOST_ContextSDL::initializeDrawingContext()` now logs hidden-window/context creation failures and correctly returns failure if `SDL_GL_MakeCurrent()` fails (previous code accidentally overwrote the failure with success). Destructor now also cleans up a hidden window if context creation failed.

### Validation status and next actions

- The two new tombstones are fully symbolized and conclusively place the crash in offscreen GPU-context activation.
- The single-window offscreen-context explanation is strongly supported by both source control flow and SDL's captured diagnostic string; it is the root-cause target, not yet device-verified.
- The two source commits above are pushed to `android-gles-dec1`.
- A CI build should be triggered by these source changes. Inspect the newest workflow run and verify compile, APK packaging, DEX/manifest/native libraries, and matching debug symbols before asking the user to install.
- If the build succeeds, provide the GitHub Actions artifact link (not a sandbox link; sandbox downloads failed previously). The user should install the new APK over the previous test build and report startup behavior.
- If it still fails, collect the new tombstone and symbolize against that exact build's debug-symbol artifact. In particular, check whether the failure moved past `WM_system_gpu_context_activate()`, whether the offscreen context is current on the reused window, and whether a second shared context can be created on the same Android surface.
- Do not claim this fix works until tested on the S10+.


## 2026-12-06 — build #22 device crash symbolized; GLES shader-language mismatch confirmed

User installed build #22 and tested it twice. Both launches crashed. The screen briefly showed grey and remained alive longer than build #21.

### Build #22 identity and device evidence

- Workflow run #22: `47600194515`.
- Source commit: `0e88cee19b6bd7423c925e63c089ca645ad18a89` (the Android SDL offscreen-context window-reuse fix).
- APK artifact ID: `15969494213`, name `blender-android-gles-first-test`.
- Matching debug-symbol artifact ID: `15969693440`, name `blender-android-gles-debug-symbols`.
- APK's `libblender.so` Build ID: `4fbf88b13024d5a62db096d4d72ecf3ca7b2d426`; verified against the matching symbol artifact.
- Bugreport: `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-05-20-37-30.zip`.
- First launch: PID 20449, started 20:37:09, native crash at 20:37:21, uptime about 13 seconds. Persisted tombstone: `FS/data/tombstones/tombstone_24`.
- Second launch: PID 21109, started 20:37:35, native crash at 20:37:37, uptime about 3 seconds. Its full crash dump is present in dumpstate logcat output.
- Both crashes are SIGSEGV / SEGV_MAPERR, fault address `0x8`, null pointer dereference, on `SDLThread`.
- Both launches have identical native backtrace offsets and the same build #22 Build ID. This is a reproducible second-stage failure, not a different random crash.

### Exact symbolized crash path

Using build #22's matching `libblender.so.debug`, the leading frames resolve to:

| Offset | Resolved function / source |
|---|---|
| `0x302f228` | `GPU_shader_get_builtin_uniform(Shader*, int)`, `gpu_shader.cc:534`; inlined through `Shader::set_srgb_uniform()` and `GPU_shader_bind()` |
| `0x35b5158` | `blf_batch_draw()`, `blf_font.cc:325` |
| `0x35bc52c` | `blf_glyph_draw()`, `blf_glyph.cc:1581` |
| `0x35b55c8` | `blf_font_draw_ex()`, `blf_font.cc:611` |
| `0x35b5290` | `blf_font_draw()`, `blf_font.cc:628` |
| `0x35b3d04` | `BLF_draw()`, `blf.cc:603` |

The crash occurs while Blender flushes/draws its font glyph batch. `blf_batch_draw()` selects the built-in `GPU_SHADER_TEXT` shader, then the GPU bind path attempts to access its shader interface. The null dereference at address `0x8` is consistent with a null shader object reaching `GPU_shader_get_builtin_uniform()`.

### Direct driver evidence: built-in shaders fail to compile

The same bugreport's logcat for both launches shows:

- Blender detects `Vendor: Qualcomm`, `Renderer: Adreno (TM) 640`.
- Blender explicitly reports: `Experimental OpenGL ES 3.2 context detected. Renderer support is incomplete.`
- Immediately afterward, the Adreno shader compiler repeatedly reports `ERROR: Invalid #version`.
- Blender logs shader compilation failures for `gpu_shader_text` vertex and fragment stages, and many other built-in shaders (widget base, uniform color, polyline, image color, node socket, etc.).
- Compute shaders also report the same invalid-version error.

This establishes the next blocker: the ES 3.2 context is being created, but the shader source/preamble presented to the driver is rejected. The startup text shader is among the failed shaders, and Blender subsequently dereferences the missing shader during font drawing.

This is consistent with the already documented clean-source issue: `source/blender/gpu/opengl/gl_shader.cc` originally hardcodes desktop GLSL `#version 430` preambles. The GLES 3.2 context requires an ES shader-language path (normally GLSL ES `#version 320 es`, with appropriate precision declarations and API-specific syntax/extensions). The exact generated source/version string should be captured or inspected before changing it; do not assume a blanket version substitution alone will fix all desktop GLSL constructs.

### Interpretation

- Build #22's window-reuse change moved startup beyond the previous #21 crash in `WM_system_gpu_context_activate()`; this is strongly supported by the new, entirely different symbolized stack and longer first-launch uptime.
- Build #22 now reaches Blender's GPU shader initialization/font drawing, but the Adreno compiler rejects the built-in shaders with `Invalid #version`.
- The new crash is downstream of shader compilation failure. It is not evidence that the S10+ cannot run GLES.
- The first and second #22 launches reproduce the same shader/font crash path.

### Build #23 status and next work

- Workflow run #23: `47600211403`, source commit `388964b934857cf898c80cf453298e901e00cf38`, was already compiling when this analysis was recorded.
- #23 contains the #22 SDL window-reuse fix plus improved SDL context failure diagnostics/cleanup. It does NOT contain a shader-language fix, so do not ask the user to spend another test cycle on #23 as though it addresses this new crash. Let the already-running CI job finish and preserve its artifact/symbols for reference.
- Next source task: inspect the active branch's actual `gl_shader.cc` preamble generation and the runtime shader source logged by Blender; determine why the expected GLES-specific preamble is not reaching the Adreno compiler (or whether another shader-generation route is still emitting desktop GLSL). Verify the relevant commit history/source file in the exact #22 commit.
- Add a fail-fast guard/report when a required built-in shader fails compilation so Blender reports the actual shader failure rather than crashing later on a null shader.
- Implement and validate the smallest API-specific shader-generation correction, preserving desktop GL behavior. Then bundle related fixes into one CI build rather than triggering separate hour-long builds for each small commit.
- Do not claim the app works until a subsequent APK is tested on the S10+.



## 2026-12-06 — GLES shader preamble newline bug found and fixed

After symbolizing build #22 and finding the repeated Adreno `Invalid #version` errors, inspected the exact GLES shader preamble code in `source/blender/gpu/opengl/gl_shader.cc`.

Root cause found in our GLES-only preamble strings:
- The four GLES stage builders (vertex, geometry, fragment, compute) used C++ string literals containing a double-escaped newline: e.g. `"#version 320 es\\\\n"` in source text.
- This emitted the literal characters backslash+n instead of an actual newline after the GLSL version directive and after subsequent preamble lines.
- The Adreno compiler therefore rejected the shader version directive as `Invalid #version`.
- The desktop GL preamble strings used normal newline escapes and were not affected.

Fix committed:
- Commit `7748a7a34c0471451ab4ca120daf6ab244972318` — `Fix escaped newlines in GLES shader preambles`.
- Corrected all 24 double-escaped newline sequences in the GLES-only preamble section to normal C++ newline escapes.
- The desktop GLSL 4.30 preamble code was left unchanged.
- This is a direct source-level explanation matching the device's compiler error. It has not yet been compiled or tested on the phone.

Build queue:
- Build #23 (run `47600211403`, source commit `388964b934857cf898c80cf453298e901e00cf38`) was already compiling before this shader fix was committed. It does not contain this fix. Let it finish and retain the artifact, but it is not expected to resolve the #22 shader crash.
- Commit `7748a7a...` triggers the next CI build with the actual shader preamble correction. Verify that build and matching symbols before asking the user to test.
- Related fixes should continue to be batched before triggering expensive builds.



## 2026-12-06 — GLES first-test build #24 completed successfully

- Workflow run #24: `47609909816`, completed with conclusion `success`.
- Source commit: `7748a7a34c0471451ab4ca120daf6ab244972318` — `Fix escaped newlines in GLES shader preambles`.
- All workflow steps completed successfully, including dependency fetch, GLES configuration, native host-code generation, Android GLES compile/package, matching debug-symbol preservation, APK package verification, and both artifact uploads.
- APK artifact: `15972859494`, name `blender-android-gles-first-test`, size 316,880,946 bytes; SHA-256 digest reported by GitHub: `68f2d702fc70e14fb413b0fc19adb6377716dbd46d929aedbae9b667bf42b0cd`.
- Matching debug-symbol artifact: `15973526419`, name `blender-android-gles-debug-symbols`, size 440,476,647 bytes; digest `4ea033b58afc3873e11873baa639c37eabb0827cd85d4be8b01c9ac5c16e59ae`.
- Run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47609909816
- Device/runtime status: NOT YET TESTED. Build success and package verification do not prove the GLES shader correction works on the S10+.
- Next action: user installs build #24 and reports whether Blender reaches the interface. If it crashes, obtain a fresh bugreport and symbolize only against this build's matching debug-symbol artifact.
- Build #23 (run `47600211403`) was cancelled by the user and is confirmed cancelled; it did not produce the test APK.


## 2026-12-06 — Build #24 device crashes symbolized

User tested the build #24 APK from run `47609909816` twice, as usual: first launch after a fresh install, then a second launch after beginning the bugreport. Both launches crashed. Bugreport supplied: `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-05-22-09-22.zip`.

### Exact crash records

- First launch: tombstone_26, 2026-12-05 22:09:08.959, process uptime 10s.
- Second launch: tombstone_27, 2026-12-05 22:09:28.415, process uptime 2s.
- Both are SIGSEGV null-pointer accesses (fault address `0xf0`) on SDLThread, inside Qualcomm's vendor Adreno shader compiler:
  - `/vendor/lib64/libllvm-glnext.so`, `QGLCCompileToIRShader`
  - Called through `libGLESv2_adreno.so`.
- Both crashes have Blender library Build ID `1f1c49ce596014e7574c2c9656bf9b2f6ff7b9d9`.
- Downloaded #24 debug-symbol artifact `15973526419`; its `libblender.so.debug` Build ID exactly matches `1f1c49ce596014e7574c2c9656bf9b2f6ff7b9d9`. Symbolization is therefore against the correct #24 binary, not a prior build.

### Symbolized Blender call path

First launch's Blender frames:
- `0x33a4d30`: `blender::gpu::GLShader::create_shader_stage(...)`, `source/blender/gpu/opengl/gl_shader.cc:1347` — the call site reaches `glCompileShader(shader)`.
- `0x33a5844`: `blender::gpu::GLShader::compute_shader_from_glsl(...)`, `gl_shader.cc:1419`.
- `0x302b7a0`: `blender::gpu::ShaderCompiler::compile(...)`, `source/blender/gpu/intern/gpu_shader.cc:1014`.
- `0x3036da4`: `blender::gpu::StaticShader::get()`, `GPU_shader.hh:522`.
- `0x3670a50`: `blender::draw::DRW_subdiv_gpu_evaluator_probe()`, `source/blender/draw/intern/draw_cache_impl_subdivision.cc:1855`.
- `0x3536cdc`: `blender::WM_init(...)`, `source/blender/windowmanager/intern/wm_init_exit.cc:366`.

This is conclusive: the crash is triggered by Blender's Android startup preflight that compiles GPU subdivision compute shaders, not by the old font shader path. The first launch's longer uptime is consistent with reaching this later initialization stage.

### Shader-version correction status

The bugreport contains older logcat entries at 20:37 from a prior installed binary that still report Adreno `Invalid #version`. The two build #24 launch windows at 22:09 instead crash in the Adreno compiler during compute-shader compilation; there are no corresponding `Invalid #version` errors in those launch windows. This is encouraging evidence that build #24's GLES preamble newline correction got past the previous shader-version failure, although it does not establish that all shaders compile successfully.

### Next targeted fix

The active branch's Android-only startup code explicitly calls `DRW_subdiv_gpu_evaluator_probe()` immediately after UI GPU initialization. That probe eagerly compiles three subdivision compute shaders:
- `PATCH_EVALUATION`
- `BUFFER_NORMALS_ACCUMULATE`
- `BUFFER_LNOR`

The S10+'s Adreno compiler crashes on the first compute shader compilation. The branch already has a capability flag and CPU fallback path:
- `GPU_subdivision_evaluation_set_broken()` / `GPU_subdivision_evaluation_broken()` in `GPU_capabilities.hh`.
- `drw_subdiv_fallback_to_cpu_if_broken()` re-tags geometry for reevaluation so the modifier can use CPU subdivision instead.

Next change should avoid compiling these unsupported/unstable GPU subdivision compute shaders on this Android GLES target and mark GPU subdivision as broken before the first mesh evaluation, allowing Blender's existing CPU fallback. Keep this scoped to the Android GLES fork; do not alter desktop GL or the separate Vulkan baseline. Then build once and test. Do not claim full startup success until tested.


## 2026-12-06 — Build #25 source fix committed; awaiting CI

After symbolizing both #24 crashes, changed only the Android startup subdivision capability handling:

- Source commit: `710f0952e06a901f7d069d9c740270e7c167f525`.
- File: `source/blender/windowmanager/intern/wm_init_exit.cc`.
- Added `GPU_capabilities.hh`.
- Removed the Android startup call to `draw::DRW_subdiv_gpu_evaluator_probe()`, which was compiling the exact compute shader that crashed the Adreno driver.
- Replaced it with `GPU_subdivision_evaluation_set_broken()` before the first scene/object evaluation. This tells Blender to use its existing CPU subdivision fallback instead of invoking the unstable GPU compute evaluator.
- Scope is only `__ANDROID__` in the GLES branch. Desktop GL is unchanged; the separate Vulkan baseline branch is untouched.
- This intentionally trades GPU subdivision performance for stability on Android. It does not remove subdivision functionality; it routes subdivision through the CPU path.
- CI has not yet been run for this commit. Next: trigger one build, verify successful package + matching symbols, then ask user to test. Do not claim fixed until device test.


- Build #25 triggered by the workflow-path adjustment: run `47617625046`, source commit `f909805cba15c6bf3a78909769c31663a75a6e92` (includes code fix commit `710f0952e06a901f7d069d9c740270e7c167f525`). At time of this note it is queued; no APK or build result yet.
- Updated workflow path filters to include `source/blender/windowmanager/**`, so future window-manager startup compatibility fixes automatically trigger this CI workflow.
- Run URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47617625046


## 2026-12-06 — Build #25 device crash and GLES shader errors identified

User tested build #25 from workflow run `47617625046` and supplied fresh bugreport:
`bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-00-00-59.zip`.

### Confirmed crash and exact symbol match

- Newest Blender crash: `FS/data/tombstones/tombstone_29`, timestamp 2026-12-06 00:00:45.860, process uptime 15 seconds.
- Process: `org.blender.blender`, SDLThread; SIGSEGV null-pointer dereference at address `0x8`.
- Crashing library Build ID: `c47d10f4f8d1242fac42943c4eb3efc724d8e798`.
- Downloaded the matching #25 debug-symbol artifact `15976764559`; its `libblender.so.debug` Build ID is exactly `c47d10f4f8d1242fac42943c4eb3efc724d8e798`. Symbolization is therefore against the exact tested #25 binary.
- Symbolized Blender stack:
  - `GPU_shader_get_builtin_uniform()` — `source/blender/gpu/intern/gpu_shader.cc:534`
  - `Shader::set_srgb_uniform()` — `gpu_shader.cc:765`
  - `GPU_shader_bind()` — `gpu_shader.cc:405`
  - `blf_batch_draw()` — `source/blender/blenfont/intern/blf_font.cc:325`
  - then glyph drawing, interface widget text, region drawing, and the main window loop.
- The null pointer is a missing built-in shader used during font/UI drawing. This is not the subdivision compute-shader path. The #25 subdivision workaround did not solve startup; it allowed investigation to reach this distinct UI shader failure.

### Actual Adreno compiler errors captured during both #25 launches

The report contains Blender and Adreno logs for process PID 13209 at 00:00:38 and a second process PID 13964 at 00:01:05. Both show the GLES 3.2 context and the same families of shader compile failures. The second launch's compile errors were captured before a second tombstone appeared in the report.

The old `Invalid #version` message does not appear in the #25 launch logs. The corrected `#version 320 es` preamble is now getting through; the current failures are GLSL ES compatibility issues:

1. **Desktop-only depth declaration emitted into GLES fragment shaders.** Adreno reports `depth_unchanged` is not a legal layout qualifier and `gl_FragDepth` is a reserved built-in name. The generated declaration comes from `GLShader::fragment_interface_declare()` in `source/blender/gpu/opengl/gl_shader.cc`, which unconditionally emits `layout(depth_unchanged) out float gl_FragDepth;`.
2. **Signed/unsigned integer mismatches in built-in BSL shaders.** `gpu_shader_text.bsl.hh` compares unsigned `shadow_type` / `num_channels` values against signed integer literals. `gpu_shader_polyline.bsl.hh` adds signed integer literals to unsigned indices returned by `gpu_attr_load_index()`. Adreno rejects these operations.
3. **Local array initializer syntax rejected by the GLES compiler.** Logs point to brace-initialized local arrays in `gpu_shader_text.bsl.hh` (blur weight tables) and `gpu_shader_widget_base.bsl.hh` (arrow/point coordinate tables). The compiler reports syntax errors at the initializer braces.

### Next compatibility patch prepared

The next patch is deliberately grouped before a single CI run:
- Emit the `layout(depth_*) out float gl_FragDepth` declaration only for desktop OpenGL. GLES already provides `gl_FragDepth` as a built-in.
- Use unsigned integer literals where BSL shader values and index expressions are unsigned.
- Replace the affected local brace-initialized arrays with explicit element assignments, avoiding the syntax rejected by the Adreno GLES compiler.
- Preserve desktop behavior; the changes are scoped to the affected shader generation and source expressions.

The grouped compatibility patch was committed as `fd9b6d6babb413a9e18a92a27172c09848553876` (`Fix GLES built-in shader compatibility for Adreno`). It still needs a successful APK build and device test. Do not claim launch success until the next APK is tested on the S10+.


### Build #26 — grouped GLES shader compatibility patch

- Patch commit: `fd9b6d6babb413a9e18a92a27172c09848553876`.
- Workflow run #26: `47626493612`, currently `in_progress`.
- Run URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47626493612
- Changed files:
  - `source/blender/gpu/opengl/gl_shader.cc`: emit the explicit depth output layout declaration only for desktop OpenGL; GLES uses its built-in `gl_FragDepth`.
  - `source/blender/gpu/shaders/gpu_shader_text.bsl.hh`: make unsigned comparisons type-correct and replace the two brace-initialized blur-weight arrays with explicit element assignments.
  - `source/blender/gpu/shaders/gpu_shader_polyline.bsl.hh`: use unsigned literals in seven index-offset expressions.
  - `source/blender/gpu/shaders/gpu_shader_widget_base.bsl.hh`: replace four brace-initialized local coordinate arrays with explicit element assignments.
  - This handoff was updated with the exact #25 diagnosis and patch/build status.
- These are source-level compatibility corrections based on the actual #25 Adreno compiler errors. They have not yet been validated by CI or on the phone.
- Next: monitor #26; if it builds, verify APK and matching debug symbols, then send the APK to the user for device testing.


### Build #26 — CI completed successfully; APK ready for device test

- Workflow run #26: `47626493612`, conclusion `success` (completed 2026-12-06 09:41 UTC).
- Source commit: `fd9b6d6babb413a9e18a92a27172c09848553876`.
- APK artifact:
  - ID: `15980379152`
  - Name: `blender-android-gles-first-test`
  - Size: 316,882,086 bytes
  - SHA-256: `7a778d3c54d81c63cca4b1c2e9b12820e37031634ae9db6a9bbc196f2afee406`
  - Expires: 2026-12-20
  - URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47626493612/artifacts/15980379152
- Matching debug-symbol artifact:
  - ID: `15980608510`
  - Name: `blender-android-gles-debug-symbols`
  - Size: 440,466,573 bytes
  - SHA-256: `182ae16bcb377b0990b16f612579050b9b81651bd406d525523c42738af3a017`
  - Expires: 2026-12-20
  - URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47626493612/artifacts/15980608510
- CI build and artifact uploads succeeded. This does not establish that the app launches on the S10+.
- Next: user installs/tests this APK. If it crashes, collect a fresh bugreport using the same two-launch procedure and symbolize only with artifact `15980608510`. If it launches, perform a basic Workbench smoke test before claiming the first test milestone.


## 2026-12-06 — Build #26 device crash symbolized; next GLES shader errors identified

User tested build #26 (workflow run `47626493612`) and supplied fresh bugreport:
`bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-02-01-10.zip`.

### Confirmed #26 crash and exact symbol match

- Newest Blender tombstone: `FS/data/tombstones/tombstone_31`, timestamp 2026-12-06 02:00:59.933 -0800, process uptime 14 seconds.
- Process: `org.blender.blender`, SDLThread; SIGSEGV null-pointer dereference at address `0x0`.
- Crashing `libblender.so` Build ID: `9ca94582cfa6d8de2d10bf4dba18ffc6b475ecfd`.
- Downloaded matching #26 debug-symbol artifact `15980608510`; symbolized against its `libblender.so.debug` (exact Build ID match).
- Symbolized stack:
  - `GPU_shader_bind()` — `source/blender/gpu/intern/gpu_shader.cc:393`
  - `immBindShader()` — `source/blender/gpu/intern/gpu_immediate.cc:59`
  - `immBindBuiltinProgram()` — `gpu_immediate.cc:66`
  - `vicon_keytype_draw_wrapper()` — `source/blender/editors/interface/interface_icons.cc:295`
  - then widget/icon drawing, Action Editor header drawing, offscreen window drawing, and `WM_main_loop_body()`.
- The requested builtin is `GPU_SHADER_KEYFRAME_SHAPE`. Its shader compilation failed immediately before the crash, so `immBindBuiltinProgram()` passed a null shader into `GPU_shader_bind()`. This is a clear continuation of the prior missing-builtin-shader failure, now specifically the keyframe-shape vertex/fragment shader.

### Exact Adreno errors from #26 launch logs

The bugreport's `dumpstate.txt` contains logs for both test launches:

1. First launch, PID 28121, 2026-12-06 02:00:59: Adreno rejects integer literals mixed with floats in `gpu_shader_keyframe_shape.bsl.hh`:
   - `ViewportSize.x > 0` (float vs int)
   - `gl_Position.xy + 1` and `adj_pos / scale - 1` (float vectors vs int)
   - `v_in.size - 10` (float vs int)
   - `ceil(...) * 2 + 1` (float vs int)
   - fragment `1 - smoothstep(...)` and `outline_dist < 0` (float vs int).
   - Both keyframe-shape vertex and fragment shaders fail compilation; subsequent UI draw calls dereference the missing builtin shader.
2. Second launch, PID 28508, 2026-12-06 02:01:17: additional errors in `gpu_shader_2D_node_socket`:
   - Four declarations in `gpu_shader_node_socket.bsl.hh` assign runtime expressions to `const float2` variables.
   - Adreno reports `assigning non-constant to 'const 2-component vector of float'` at generated GLSL lines 1261, 1263, 1272, and 1274, mapping to `rect_corner` and `mirrored_uv` in the VOLUME_GRID and LIST socket branches.

### Next grouped patch

Prepare one build with the directly evidenced fixes:
- In `gpu_shader_keyframe_shape.bsl.hh`, use floating-point literals (`0.0f`, `1.0f`, `2.0f`, `10.0f`) for the diagnosed float comparisons and arithmetic.
- In `gpu_shader_node_socket.bsl.hh`, remove the `const` qualifier from the two runtime-derived `float2` locals (`rect_corner` and `mirrored_uv`) in both branches.
- Keep all changes scoped to these built-in shader sources; no desktop/Vulkan branch changes.
- CI should trigger on this branch for `source/blender/gpu/**`. Verify successful APK + matching symbols before asking for the next device test. Do not claim fixed until device launch is confirmed.


## 2026-12-06 — Build #27 crash logs and depth-clear API fix

User tested build #27 twice and supplied:
`bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-03-29-07.zip`.

### Correctly separated old and new app runs

- Tombstone `FS/data/tombstones/tombstone_01` at 03:26:52 is the accidental old-app launch the user asked us to ignore.
- Its `libblender.so` Build ID is `9ca94582cfa6d8de2d10bf4dba18ffc6b475ecfd`, matching build #26 symbols, not #27.
- Build #27 symbol artifact `15984792952` has Build ID `cf938d2d4f320e0fba449b14b442ee7e60684530`.
- The two build #27 launches are visible in logcat, but Android did not preserve tombstones for them. Both process exits are logged as SIGABRT:
  - PID 12566 at 03:28:56.540.
  - PID 13039 at 03:29:12.898.
- Immediately before both aborts, Blender logs:
  `No provider of glClearDepth found. Requires one of: Desktop OpenGL 1.0`.
- This is the confirmed build #27 failure. It is no longer the earlier keyframe-shape shader failure; the new build progressed to framebuffer depth clearing.

### Root cause

- `source/blender/gpu/opengl/gl_framebuffer.cc` calls desktop-only `glClearDepth()` in both:
  - `GLFrameBuffer::clear()`
  - `GLFrameBuffer::clear_attachment()`
- OpenGL ES exposes the equivalent operation as `glClearDepthf()`.
- The desktop function name is not available through the active GLES API provider, so Blender's GL dispatch aborts.

### Fix committed

- Commit: `7a41ba638983e8c80654d454b84b7ea53360e645`
- Added a small `gl_clear_depth(float)` helper:
  - Desktop GL calls `glClearDepth()`.
  - GLES calls `glClearDepthf()`.
- Routed both framebuffer depth-clear call sites through the helper.
- This preserves desktop behavior and uses the GLES 3.x API on Android.
- Source-level patch validation passed; no APK build has completed yet.
- Since this change is under `source/blender/gpu/**`, the Android GLES workflow should trigger automatically. Next: verify CI result and matching APK/symbol artifacts before the next device test.

### Broader compatibility review

The user specifically requested a broader pass to avoid one-fix-per-hour iteration. Continue auditing the OpenGL backend and startup built-in shader set for desktop-only entry points or GLES-invalid GLSL, rather than assuming this fix is the only remaining issue. Do not add speculative changes without source evidence. Existing desktop-only calls in `gl_state.cc` are guarded by `epoxy_is_desktop_gl()`; apply the same explicit API split wherever desktop/GLES function names differ.


## Build #28 device diagnostics and grouped overlay compatibility pass (2026-12-06)

Build #28:
- Commit: `7a41ba638983e8c80654d454b84b7ea53360e645`
- Workflow run: `47644950040` (CI success).
- APK artifact: `15988481921`.
- Matching symbols artifact: `15988950070`.
- APK native library Build ID: `ccd3e4d46c9246c6743492094883abdc94bbcf6b`, exactly matching the #28 debug-symbol artifact.

Device report:
- File: `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-12-06-25.zip`.
- Two fresh build #28 launches are visible in logcat (PIDs 30184 and 30505); the accidental older-app launch is excluded.
- First launch produced `FS/data/tombstones/tombstone_02`: process uptime 14 seconds, SIGSEGV at 0xf0 in Qualcomm `libllvm-glnext.so` while compiling a GLES vertex shader. Native stack enters Blender at `GLShader::create_shader_stage()`, `vertex_shader_from_glsl()`, then `ShaderCompiler::compile()`.
- Symbolized caller frames from matching #28 symbols:
  - `overlay::Resources::init(bool)`, `overlay_private.hh:732`, specifically `shaders->extra_wire.ensure_compile_async()`.
  - `overlay::Instance::init()`, `overlay_instance.cc:31`.
  - Overlay engine initialization during `DRWContext::engines_init_and_sync()`.
- This is a crash inside the Adreno shader compiler during compilation requested by Blender, not a Blender null dereference.

Fresh #28 shader diagnostics:
1. First launch PID 30184:
   - `overlay_antialiasing_pipeline` vertex/fragment shader compilation reports 19/21 errors.
   - `overlay_shader_shared.hh`: `VertexClass` values and `OVERLAY_ParticleShape` use signed integer literals despite uint32_t underlying type; Adreno reports non-matching const initializer types.
   - `overlay_antialiasing.bsl.hh`: runtime-derived `const int2 texel` is rejected; inferred local array initializer for `TexelData neighbors[] = {...}` is rejected (syntax error).
   - `overlay_extra_wire` compilation then reports `draw_shader_shared.hh:83`: `static uint drw_view_id = 0` assigns a signed literal to uint.
   - Ray-query include diagnostics appear in the failed-source mapping after the shader errors; not independently confirmed as a root cause.
2. Second launch PID 30505:
   - Reproduces `overlay_extra_wire_object` and `overlay_extra_wire` vertex/fragment shader failures.
   - Same signed/unsigned constant issues in `draw_shader_shared.hh` and `overlay_shader_shared.hh`.
   - Additional return-type errors are downstream of failed shader preprocessing/compilation; re-evaluate after primary type issues are corrected.

Grouped source changes:
- `overlay_shader_shared.hh`: use unsigned literals for every `VertexClass` and `OVERLAY_ParticleShape` enumerator; make `OVERLAY_UVLineStyle` values explicit unsigned constants.
- `draw_shader_shared.hh`: initialize `drw_view_id` with `0u`.
- `overlay_antialiasing.bsl.hh`: remove const from runtime-derived `texel`; replace inferred aggregate array initializer with a fixed four-element array and explicit element assignments.
- `image_shader_shared.hh`: convert uint32_t enum values to unsigned literals as a preventive shared-header fix.
- `gpencil_shader_shared.hh`: make the stroke-vertex bit macro unsigned.
- Workflow: add `source/blender/draw/**` to push path filters. Previously the workflow watched GPU paths but not draw paths, so draw-only compatibility patches would not automatically trigger CI.

Additional review:
- Reviewed all `uint32_t` host-shared enums in draw engine shared headers. Other inspected enum groups already use unsigned literals; the image flags enum was the other clear unsigned-literal inconsistency and is corrected preventively.
- Reviewed the overlay BSL shader set for the same local `const int2` and inferred-array initializer patterns; the anti-aliasing shader contained the confirmed offending pattern.
- No ray-query implementation change is made because the current logs do not establish that include as an independent root cause.

Validation:
- These are targeted source changes based on both #28 launch logs and the matching symbolized stack.
- CI build and APK validation are still pending.
- Do not claim runtime success until the user tests the resulting APK.


## 2026-12-06 — Build #29 device crash diagnosis and next startup strategy

User tested build #29 from workflow run 47697047642 and supplied:
`bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-14-53-40.zip`.

### Exact crash / symbol match

- Tombstone: `FS/data/tombstones/tombstone_05`, timestamp 2026-12-06 14:53:30.100 -0800, process uptime 15 seconds.
- Process `org.blender.blender`, SDLThread, SIGSEGV at address `0xf0` inside Qualcomm `libllvm-glnext.so`.
- Crashing `libblender.so` Build ID: `a58fb68337dc2f41f7583a6da4b14f16f6c1d17a`.
- Downloaded build #29 debug symbols artifact `16011666055`; `libblender.so.debug` has the exact same Build ID.
- Symbolized Blender frames:
  - `GLShader::create_shader_stage()` — `gl_shader.cc:1350`
  - `GLShader::vertex_shader_from_glsl()` — `gl_shader.cc:1398`
  - `ShaderCompiler::compile()` — `gpu_shader.cc:945`
  - `ShaderCompiler::async_compilation()` — `gpu_shader.cc:1097`
  - `StaticShader::ensure_compile_async()`
  - `overlay::Resources::init(bool)` — `overlay_private.hh:732`
  - `overlay::Instance::init()` — `overlay_instance.cc:31`
  - then draw engine initialization and viewport rendering.
- This confirms the same Adreno shader-compiler crash family as #28, still triggered during eager compilation of the overlay engine's `extra_wire` vertex shader. It is not the earlier UI null-shader dereference.

### Confirmed new #29 shader diagnostics

Both fresh app launches are present in logcat (PIDs 24891 and 25540); the same shader failures repeat. Important errors include:

1. `overlay_antialiasing.bsl.hh`: two runtime-derived local variables still declared `const`:
   - `original_center_has_alpha`
   - `kernel_size`
   Adreno rejects assigning non-constant expressions to const locals.
2. `draw_model_lib.glsl:40`: `drw_resource_id_raw()` returns unsigned `uint` but its fallback is signed `return 0;`. This propagates failures to several overlay shaders, including `overlay_extra_wire`, `overlay_depth_mesh`, and point/other overlay variants. The other uint-returning fallback in `drw_custom_id()` has the same defect.
3. `overlay_armature.bsl.hh`: generated GLSL for `views.get(0)` becomes `_get(draw_View_ctor_(), 0)`, which Adreno rejects as no matching overload. This is an additional lazy-feature blocker for armature overlays.
4. `draw_gsplat_lib.bsl.hh`: several independent GLES type/const issues:
   - signed shift expression `(1 << 22) - 1u`;
   - uint/int mismatch in shape indexing and modulo/division;
   - float comparisons against integer zero;
   - runtime-derived local variables declared const.
5. Grease Pencil overlay shader logs show mixed signed/unsigned expressions, texel-fetch index type issues, and a precision complaint at `draw_command_shared.hh:150` (`DispatchCommand` uint members).
6. Additional overlay shader failures appear in pointcloud, armature, GPencil, and gsplat variants. These are optional paths and are not all needed for the initial empty-scene Workbench launch.

### Build #30 targeted startup strategy

Rather than compile every optional overlay shader on the Android GLES startup thread, the next patch will:
- Keep desktop eager overlay shader precompilation unchanged.
- Skip the overlay engine's bulk `ensure_compile_async()` precompile list on Android. `StaticShader::get()` already compiles an individual shader on demand, so shaders actually used by the current scene can still compile; unused armature/GPencil/gsplat/pointcloud variants will not be compiled at startup.
- Remove the two confirmed runtime `const` qualifiers in `overlay_antialiasing.bsl.hh`.
- Change uint-returning fallback literals in `draw_model_lib.glsl` from `0` to `0u`, fixing the common error affecting the wire shader and several depth shaders.

This is a deliberate first-launch compatibility/performance tradeoff for the Android GLES branch only. It does not claim the optional shader families are fixed; their diagnostics remain recorded for later passes. Desktop behavior and the separate Vulkan `android` branch remain unchanged.

Build #30 must still complete CI, pass APK static checks, and be tested on the S10+ before any runtime success claim.


### Build #30 source commit and CI trigger correction

- Implemented source patch commit: `c25b3bb8e2e530e72b17a71b50af782ce98f5804`.
- Added workflow comment/trigger commit and preserved the source tree in commit: `4f95916b31749bc09c75cd6f544dd2986dfac8cb`.
- Files changed for the source patch:
  - `overlay_private.hh`: wraps the bulk overlay shader `ensure_compile_async()` list in `#if !defined(__ANDROID__)`. Android GLES now relies on the existing `StaticShader::get()` on-demand compile path; desktop eager precompilation is unchanged.
  - `overlay_antialiasing.bsl.hh`: removes `const` from the two runtime-derived locals identified by #29 logs.
  - `draw_model_lib.glsl`: changes both uint-returning fallback literals to `0u`.
- Verified the active branch contains these source edits after the workflow-trigger commit.
- CI workflow run: `47713709448`, run number `32`, head commit `4f95916b31749bc09c75cd6f544dd2986dfac8cb`; status was `pending` when recorded.
- Run URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47713709448
- No APK or device validation exists for this patch yet. Wait for CI completion, inspect the APK and matching symbols, then ask for a phone test.


## Build #32 device result — 2026-12-06

- Workflow run #32: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47713709448
- Source commit: `4f95916b31749bc09c75cd6f544dd2986dfac8cb`.
- APK artifact ID: `16018246042`; artifact SHA-256: `20b7a294c0a72a880cc714ae7464cc99f1aefbfa3e3be3cfb904b3a5784b70dc`.
- Matching debug-symbol artifact ID: `16018082460`.
- Independently downloaded #32 APK and extracted `lib/arm64-v8a/libblender.so`; its GNU Build ID is `c0ba5f229fedfde671fd3825674e6af73c39e9e3`. Matching debug-symbol library has the same Build ID.
- User confirmed they deliberately downloaded and tested the #32 APK.
- Fresh bugreport: `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-17-06-20.zip`.
- The bugreport's retained tombstones are historical and top out at 2026-12-06 14:53:51; those tombstones contain Build ID `a58fb683...` (#29). Do not misattribute them to #32.
- The current bugreport's system log shows a fresh Blender launch at 17:06:37 (PID 11709, app UID 11063) and process death at 17:06:40. Zygote reports process exit due to signal 6 (SIGABRT).
- Immediately before process death, Blender logs: `No provider of glTexStorage1D found. Requires one of: Desktop OpenGL 4.2, GL_ARB_texture_storage, GL_EXT_texture_storage`.
- This is the new #32 failure lead, distinct from the old #29 Adreno compiler SIGSEGV. The current bugreport does not retain a fresh native tombstone/backtrace for the SIGABRT, so exact caller is not yet symbolized.
- Source trace: `source/blender/gpu/opengl/gl_texture.cc`, `GLTexture::init_internal()`, lines 73–83, unconditionally calls `glTexStorage1D()` when texture dimensions count is 1. GLES 3.2 has no 1D texture storage API. The invocation and intended compatibility strategy must be traced before patching; do not blindly replace all 1D textures without checking texture target/sampler semantics.
- Next: inspect how Blender represents/uses 1D textures on GLES and whether a specific startup resource triggers this path. Capture an abort stack if possible. Then implement a narrowly scoped GLES-compatible path (or reject unsupported 1D texture creation cleanly) while preserving desktop GL behavior. Keep all changes on `android-gles-dec1`.


## 2026-12-06 — Build #32 expanded GLES texture audit (in progress; no patch/build yet)

User requested a full audit of the failing glTexStorage1D call and all connected code/dependencies before making another build. Do not stop after replacing the one function. Trace call sites, all texture operations, shader types, capability checks, and consumers.

### Reconciled #32 device evidence

- Fresh bugreport: bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-17-06-20.zip.
- The archive's dumpstate.txt (129,733,899 bytes) contains two later app launches:
  - 16:51:31.607, PID 4007: Blender logs "No provider of glTexStorage1D found", followed by process exit due to signal 6 (Aborted) at 16:51:31.873.
  - 17:06:40.139, PID 11709: same missing-provider message, then process death shortly afterward.
- The missing-provider message is real and is immediately associated with the #32 launch failures. Earlier inspection searched only tombstones and missed it in dumpstate; do not repeat that mistake.
- The archive's retained native tombstones are older attempts (including earlier #32 attempts around 12:06). Those earlier tombstones show the separate Adreno driver crash while compiling a generated geometry shader. Keep this as a distinct earlier #32 blocker; do not conflate it with the later signal-6 texture-storage abort.
- Exact native caller for the later glTexStorage1D abort is not available from the retained tombstones. The log identifies the unresolved GL entry point, not the C++ caller.

### Confirmed OpenGL ES texture API incompatibility

- The device reports an experimental OpenGL ES 3.2 context.
- Khronos ES 3.2 spec section 8.1 lists supported texture targets as 2D, 3D, 2D array, buffer, cube map, cube map array, and multisample variants; it has no TEXTURE_1D or TEXTURE_1D_ARRAY target. ES 3.2 spec also has no 1D texture image/storage commands. Source reference: https://registry.khronos.org/OpenGL/specs/es/3.2/es_spec_3.2.pdf
- source/blender/gpu/opengl/gl_texture.cc:
  - GLTexture::init_internal() line 76 calls glTexStorage1D() whenever dimensions_count()==1; there is no GLES fallback.
  - 1D update paths also call glTexSubImage1D() / glCompressedTexSubImage1D().
  - 1D proxy checks call glTexImage1D() / glCompressedTexImage1D().
  - DSA 1D updates use glTextureSubImage1D() / glCompressedTextureSubImage1D(); verify capability gating remains desktop-only.
  - GLTexture::proxy_check() uses proxy targets and glTexImage*/level queries. GLES has no proxy texture targets, so the entire proxy check needs an ES-safe path (manual limit validation and no proxy target calls), not just a 1D special case.
  - read() already has a GLES-only 2D framebuffer readback fallback and rejects non-2D textures; preserve/assess this limitation.
  - framebuffer_get() asserts against 1D textures.
- source/blender/gpu/opengl/gl_texture.hh maps GPU_TEXTURE_1D to GL_TEXTURE_1D and GPU_TEXTURE_1D_ARRAY to GL_TEXTURE_1D_ARRAY; both are invalid GLES targets.
- source/blender/gpu/intern/gpu_texture_private.hh retains 1D and 1D-array types, dimensions, and layer semantics. source/blender/gpu/intern/gpu_texture.cc creates them unconditionally; there is no backend capability rejection or emulation.
- source/blender/gpu/opengl/gl_shader.cc emits GLSL sampler/image names for 1D and 1D-array types.
- source/blender/gpu/opengl/gl_shader_interface.cc recognizes desktop GL 1D sampler and image enum types without an explicit GLES guard. These types are not valid GLES shader interfaces.
- Need audit all additional parameter, filtering, copy, texture-view, binding, shader-resource, and format paths before deciding the design.

### Connected default Workbench 1D-array path

- source/blender/draw/engines/workbench/workbench_resources.cc unconditionally creates dummy_tile_data_tx with ensure_1d_array() during Workbench scene resource initialization.
- source/blender/draw/engines/workbench/workbench_mesh_passes.cc binds it at WB_TILE_DATA_SLOT for every mesh pass.
- source/blender/draw/engines/workbench/shaders/workbench_image.bsl.hh declares sampler1DArray imageTileData and uses it in tile_lookup().
- This is a separate, connected GLES blocker: 1D-array textures and sampler1DArray are not GLES 3.2 features. The array's GLTexture::init_internal() path has dimension count 2, so it reaches glTexStorage2D() with invalid target GL_TEXTURE_1D_ARRAY rather than the specific glTexStorage1D() entry point. It may surface as a later GL error or shader failure even after the plain 1D call is addressed.
- Workbench creates this dummy array unconditionally, even when no UDIM/tiled image is present. Any fix must preserve the tile-mapping semantics when tiled images are actually used, not merely remove the dummy binding.

### Other confirmed 1D creation paths requiring caller/usage review

- source/blender/compositor/cached_resources/intern/ocio_color_space_conversion_shader.cc:
  - GPUShaderCreator::allow_texture_1D_ defaults to true.
  - Its addTexture() creates GPU_texture_create_1d() and a Float1D shader sampler for OCIO 1D LUTs.
  - Determine whether this creator is involved in the failing startup route and whether GLES should call setAllowTexture1D(false); do not assume this is the abort caller without a stack.
- source/blender/imbuf/opencolorio/intern/libocio/libocio_gpu_shader_binder.cc:
  - The 1D LUT path creates a 1D texture when the generated shader contains sampler1D.
  - Its current comment says the Blender default OCIO config does not use 1D LUTs; a custom ACES config can. Verify current bundled config and startup route.
- source/blender/python/gpu/gpu_py_texture.cc exposes explicit 1D and 1D-array texture creation to Python scripts; this is not a default-startup caller but should fail cleanly or be emulated on GLES.
- GPU_texture_create_error(1, true) is used for tiled-image fallback paths and creates a 1D-array texture; trace all consumers.

### Audit status / rules

- No source patch or new build has been made for this audit.
- Do not implement a global 1D-to-2D conversion until shader sampling semantics, texture array layer indexing, UV/texel coordinate mapping, update/copy/read paths, and OCIO-generated shader text are all traced.
- Next audit passes: enumerate all 1D/1D-array creation call sites; inspect all GL texture API operations and GLES capability checks; trace Workbench and tiled-image shaders/resources; inspect OCIO creator selection and default config; check sampler wrap/filter/border state, image binding, copy/view, proxy checks, mipmaps, and readback; then inspect adjacent GLES-only texture paths and shader types for additional desktop-only calls.
- The earlier generated-geometry-shader Adreno crash remains a separate known #32 blocker and must stay in the handoff.


### Further confirmed unconditional viewport texture creators and shader consumers

The audit has now identified three independent texture creations in the normal viewport initialization/sync path. These are not hypothetical user-script or optional material cases:

1. Overlay weight ramp:
   - source/blender/draw/engines/overlay/overlay_instance.cc: Instance::init() calls ensure_weight_ramp_texture() unconditionally.
   - ensure_weight_ramp_texture() creates resources.weight_ramp_tx using ensure_1d() (256 texels), then immediately uploads pixels with GPU_texture_update().
   - This reaches glTexStorage1D() during overlay initialization and is the strongest source-level candidate for the 16:51 / 17:06 missing-provider abort. The exact caller is not proven by a native stack, so instrument/log the texture name if a diagnostic build is needed.
   - The upload path is another required part of the fix: current 1D update maps to glTexSubImage1D(), also unavailable on GLES.
   - Shader consumers in this branch declare sampler1D in source/blender/draw/engines/overlay/shaders/infos/overlay_edit_mode_infos.hh (five declarations) and source/blender/draw/engines/overlay/shaders/infos/overlay_paint_infos.hh. Matching GLSL uses texture(weight_tx, scalar) / texture(colorramp, scalar) in overlay_edit_mesh_analysis_vert.glsl, overlay_edit_particle_strand_vert.glsl, overlay_edit_particle_point_vert.glsl, overlay_edit_lattice_wire_vert.glsl, and overlay_paint_weight_frag.glsl. Convert resource declarations and sampling coordinates together if using a 2D height-one representation.
   - Other overlay call sites bind the same ramp for particle, lattice, curve/mesh weight overlays; inspect all bind sites before changing its resource type.

2. Workbench volume dummy ramp:
   - source/blender/draw/engines/workbench/workbench_engine.cc calls volume_ps_.sync(resources_) from begin_sync() unconditionally.
   - source/blender/draw/engines/workbench/workbench_volume.cc: VolumePass::sync() unconditionally creates dummy_coba_tx_ with ensure_1d(), even if the scene contains no volume.
   - source/blender/draw/engines/workbench/shaders/workbench_volume.bsl.hh declares sampler1D flame_color_tx and sampler1D transfer_tx. The dummy ramp is bound as the fallback for these resources.
   - This is a second plain-1D allocation that will hit glTexStorage1D after the first one is fixed. It also needs 2D height-one resource declarations, upload/binding compatibility, and sampling-coordinate changes.

3. Workbench tiled-image dummy mapping:
   - source/blender/draw/engines/workbench/workbench_resources.cc: SceneResources::init() unconditionally calls dummy_tile_data_tx.ensure_1d_array().
   - source/blender/draw/engines/workbench/workbench_engine.cc calls resources_.init() during engine init.
   - source/blender/draw/engines/workbench/workbench_mesh_passes.cc binds dummy_tile_data_tx at WB_TILE_DATA_SLOT for every mesh pass.
   - source/blender/draw/engines/workbench/shaders/workbench_image.bsl.hh declares sampler1DArray imageTileData and tile_lookup() uses texelFetch() with the 1D-array coordinate convention.
   - This is not the glTexStorage1D entrypoint: GPU_TEXTURE_1D_ARRAY has dimensions_count()==2 and reaches glTexStorage2D() with target GL_TEXTURE_1D_ARRAY. The target itself is not supported by GLES 3.2, so it remains a separate mandatory startup fix.
   - A 2D-array emulation must preserve the old 1D-array indexing: old coordinates are (x, layer); equivalent 2D-array texel coordinates need (x, 0, layer). Audit texelFetch, textureSize, mip level, layer count, upload, and any image/tile fallback paths.

### Other 1D and 1D-array consumers discovered in upstream Blender source search

These paths exist in Blender and should be compared against this branch before claiming the entire feature surface is covered:
- source/blender/gpu/intern/gpu_material.cc creates a 1D-array material color-ramp texture; shader nodes use sampler1DArray in gpu_shader_common_color_ramp.bsl.hh and gpu_shader_common_curves.bsl.hh.
- source/blender/blenkernel/intern/image_gpu.cc creates a 1D-array UDIM tile-mapping texture; consumers include gpu_shader_tiled_image_lookup.bsl.hh, gpu_shader_material_tex_image.bsl.hh, workbench_image.bsl.hh, and the image engine tiled shader.
- source/blender/draw/intern/draw_fluid.cc creates a 1D transfer-function texture for fluid rendering.
- source/blender/compositor/cached_resources/intern/ocio_color_space_conversion_shader.cc can create plain 1D OCIO LUTs; allow_texture_1D_ defaults true.
- source/blender/imbuf/opencolorio/intern/libocio/libocio_gpu_shader_binder.cc can create plain 1D LUTs when generated OCIO shader source contains sampler1D. The current source comment says Blender's default config does not use 1D LUTs, but custom configs can.
- source/blender/imbuf/opencolorio/intern/gpu_shader_binder.cc creates an OCIOCurveMap 1D texture only when curve mapping is active. source/blender/imbuf/intern/colormanagement.cc gates that path on COLORMANAGE_VIEW_USE_CURVES; default state must be checked, not assumed.
- source/blender/python/gpu/gpu_py_texture.cc exposes 1D and 1D-array creation to scripts; this is not normal startup but must be rejected cleanly or supported.
- GPU_texture_create_error(1, true) in image_gpu.cc creates a 1D-array fallback for tiled-image mapping.
- Workbench volume also uses 1D sampler resources for optional volume rendering; the dummy 1D texture is nevertheless created unconditionally.
- The compositor hue-correct shader and generic compositor texture helpers use 1D / 1D-array sampler types; audit their GLES activation and fallback behavior.

### Sampler and GLES capability checks

- source/blender/gpu/opengl/gl_backend.cc gates desktop DSA on GL_ARB_direct_state_access, so GLES should leave direct_state_access_support false. Keep all DSA-only texture calls behind that capability.
- The Galaxy S10+ bugreport's Adreno extension string includes GL_EXT_texture_border_clamp, GL_EXT_texture_buffer, GL_EXT_texture_cube_map_array, GL_EXT_texture_storage, and GL_OES_texture_view. These extensions do not add 1D texture targets to OpenGL ES; the Khronos ES 3.2 spec still omits TEXTURE_1D, TEXTURE_1D_ARRAY, and PROXY_TEXTURE targets.
- GLTexture::proxy_check() still needs an explicit GLES branch: use manually queried size limits and skip proxy-target creation/query entirely.
- GLContext::texture_filter_anisotropic_support is extension-gated. Keep sampler border-clamp state extension-gated or use a safe clamp-to-edge fallback if absent.
- Continue checking texture view, buffer textures, cube-map arrays, multisample textures, sampler objects, swizzle, filtering, copy, mipmap, framebuffer attachment, and readback paths against the actual Adreno extension set. Do not mistake presence of GL_EXT_texture_storage for support for glTexStorage1D.

### Immediate design implications (not yet implemented)

- A targeted compatibility layer must cover both plain 1D and 1D-array textures. A plain 1D texture can be represented by a 2D texture of height one; a 1D array can be represented by a 2D array with height one. But the shader types and coordinates must be adapted consistently.
- For a 1D sampler, texture coordinates change from scalar t to vec2(t, 0.5); texelFetch changes from int x to ivec2(x, 0).
- For a 1D-array sampler, coordinates change from vec2(t, layer) to vec3(t, 0.5, layer); texelFetch coordinates change from ivec2(x, layer) to ivec3(x, 0, layer); textureSize and layer-count handling must be checked.
- Do not only change the GL storage target. Update the GPU texture abstraction, creation/update/copy/mipmap/readback/proxy logic, shader resource declarations, generated GLSL types, and every active shader call site.
- No code patch or build has been made for this audit.


### Final texture-backend dependency sweep (additional findings)

- Full GL call inventory of source/blender/gpu/opengl/gl_texture.cc confirms the 1D-only desktop calls are not limited to allocation:
  - glTexStorage1D (allocation).
  - glTexSubImage1D / glCompressedTexSubImage1D (updates).
  - glTexImage1D / glCompressedTexImage1D (proxy check).
  - glTextureSubImage1D / glCompressedTextureSubImage1D (DSA update branch; DSA is currently disabled on GLES).
  - All 1D operations must be covered if emulating 1D as 2D.
- The 1D-array target is a distinct problem: current code uses glTexStorage2D/glTexSubImage2D with target GL_TEXTURE_1D_ARRAY. The GLES entrypoints exist, but that target does not. A correct 2D-array emulation requires glTexStorage3D/glTexSubImage3D with height 1 and layer count as depth, plus offset/extent remapping.
- GLTexture::copy_to() uses glCopyImageSubData with the texture's current target and type-specific offsets. The Adreno extension list includes GL_EXT_copy_image, so the function is available; however 1D/1D-array target and coordinate remapping still need to be addressed.
- GLTexture::init_internal(gpu::Texture *src) already has a correct GLES-specific GL_OES_texture_view path; the device extension list includes GL_OES_texture_view. Preserve that path and adjust its target/layer mapping only if emulating 1D types.
- GLContext::direct_state_access_support is set only from GL_ARB_direct_state_access. It remains false on GLES, so the desktop DSA texture calls are not the current missing-provider cause.
- The device extension list includes GL_EXT_texture_border_clamp, GL_EXT_texture_buffer, GL_EXT_texture_cube_map_array, GL_EXT_texture_storage, GL_EXT_copy_image, GL_OES_texture_view, and anisotropic filtering. These cover several adjacent texture features. They do not add 1D or 1D-array texture targets; GL_EXT_texture_storage does not provide glTexStorage1D on this GLES context.
- GLTexture::proxy_check() calls GL_PROXY_TEXTURE_* targets for every texture type after its manual size checks. Khronos ES 3.2 has no proxy texture targets. Add an explicit GLES path that skips proxy target creation/query and relies on validated limits plus actual allocation failure handling. Do not assume Qualcomm's nonstandard behavior is portable.
- Additional connected upload issue: GLPixelBuffer::map() in gl_texture.cc calls glMapBuffer(GL_PIXEL_UNPACK_BUFFER, GL_WRITE_ONLY). Khronos ES 3.2 exposes MapBufferRange, not MapBuffer. The current PBO upload path can therefore hit another missing-provider abort when used. Replace with glMapBufferRange using the appropriate write/invalidate flags or provide an ES-specific branch; glUnmapBuffer and glBufferData are available.
- The current GLES readback fallback in GLTexture::read() intentionally supports only 2D textures through a temporary framebuffer and glReadPixels; non-2D texture readback asserts. Preserve this known limitation or implement per-layer handling if a 2D-array emulation is introduced.
- Texture views, copy-image, texture buffers, sampler objects, border clamp, and anisotropic filtering were cross-checked against the Adreno extension list. No new missing provider was found in those paths; still verify actual use and format support in runtime logs.

### Confirmed source-level call sequence for the first plain 1D allocation

- Overlay Instance::init() calls ensure_weight_ramp_texture() unconditionally.
- ensure_weight_ramp_texture() calls resources.weight_ramp_tx.ensure_1d() and then GPU_texture_update().
- DRW Texture::ensure_1d() calls GPU_texture_create_1d().
- GPU_texture_create_1d() creates GPU_TEXTURE_1D.
- GLTexture::init_internal() sees dimensions_count()==1 and invokes glTexStorage1D().
- This is the strongest source-level explanation for the early glTexStorage1D missing-provider log. Since there is no retained native stack for the signal-6 exit and Workbench VolumePass::sync() also creates a plain 1D dummy texture, keep the caller technically marked as highly likely rather than proven. A short debug log of texture name/type immediately before the storage call can conclusively identify which allocation is first.


### Source-level audit checkpoint — complete enough for grouped patch design

- The source-level audit of the 1D / 1D-array failure family and its adjacent OpenGL texture backend paths is complete. No source fix or test build has been made yet.
- Confirmed immediate startup family:
  - Overlay Instance::init() unconditionally creates the weight-ramp 1D texture and uploads it.
  - Workbench VolumePass::sync() unconditionally creates a dummy 1D transfer/color ramp.
  - Workbench SceneResources::init() unconditionally creates a dummy 1D-array tile-map texture.
- The first missing-provider call is most likely one of the two plain 1D dummy/ramp creations; Overlay's weight-ramp creation is a strong candidate because it occurs during Overlay Instance::init(). The Workbench volume dummy is another unconditional plain 1D call. Since no native tombstone was retained for the signal-6 abort, add a temporary log of texture name/type immediately before storage if exact first-caller confirmation is still needed.
- The default viewport shader consumers are mapped:
  - Overlay weight paint/edit shaders use sampler1D and scalar texture coordinates.
  - Workbench volume shaders use sampler1D for transfer and flame color ramps.
  - Workbench image shader uses sampler1DArray and texelFetch with (x, layer) coordinates.
- The wider optional feature surface is mapped:
  - Material color ramps and curve maps; blackbody/wavelength spectra; UDIM image tile mapping; compositor curves/hue correction; OCIO GPU LUTs and optional curve mapping; fluid transfer functions; Python GPU texture API; generic texture pools and error-texture fallbacks.
- Backend dependency sweep is complete for the GLTexture implementation:
  - 1D allocation/update/proxy calls; 1D-array targets and storage/update; proxy checks; texture views; copies; mipmaps; framebuffer/readback/clear; sampler state; texture pools; shader resource type generation and binding; PBO uploads.
  - Separate confirmed GLES gap: GLPixelBuffer::map() calls desktop glMapBuffer rather than ES MapBufferRange.
  - GLES proxy targets are not in ES 3.2; skip proxy checks on GLES and rely on validated limits plus safe allocation error handling.
  - Adreno extension list confirms the relevant 2D/3D storage, texture-view, copy-image, texture-buffer, border-clamp, and anisotropy extensions. None adds 1D texture targets or sampler1D types.
- Recommended grouped patch scope for the first launch milestone:
  1. Represent the three unconditional startup resources using GLES-supported 2D / 2D-array textures with height 1.
  2. Update the matching Overlay, Workbench Volume, and Workbench Image shader resource types and coordinate conventions.
  3. Add a GLES-safe proxy-check path.
  4. Replace GLPixelBuffer::map() with an ES-compatible MapBufferRange path.
  5. Add a clear GLES guard or fallback for optional unconverted 1D/1D-array requests so they cannot abort in epoxy; retain a list of optional feature call sites for subsequent compatibility work.
  6. Preserve desktop GL behavior and the separate Vulkan branch.
- Before triggering CI, review the complete grouped diff for coordinate/layer/mipmap/update/copy consistency. Then build once and use the matching debug symbols for device diagnosis.
- The earlier #32 Adreno generated-geometry-shader compiler crash is independent and remains a separate known blocker; this texture patch must not be described as fixing it.


## 2026-12-06 — Grouped GLES texture compatibility patch prepared (not built yet)

Patch work is on temporary branch android-gles-texture-audit-patch, based on the audited android-gles-dec1 head. All intermediate commits used [skip ci]; no workflow build has been triggered. The final reviewed commit will be fast-forwarded to android-gles-dec1 once the static review is complete, causing one CI build.

### Startup texture resources converted

- Overlay weight ramp:
  - ensure_1d() changed to ensure_2d(width, 1).
  - Overlay edit-mode and paint shader resource declarations changed from sampler1D to sampler2D.
  - All matching weight/color-ramp samples now use vec2(t, 0.5), preserving the original 1D lookup across the single row.
- Workbench volume:
  - The unconditional dummy color-band texture changed from 1D to 2D(width 1, height 1).
  - The actual fluid transfer-function texture in draw_fluid.cc changed from GPU_texture_create_1d() to GPU_texture_create_2d(width, 1).
  - Workbench volume shader resources changed from sampler1D to sampler2D; samples use vec2(value, 0.5).
- Workbench tiled-image map:
  - Unconditional dummy tile-map texture changed from 1D-array to 2D-array(width 1, height 1, one layer).
  - Actual UDIM tile-map creation in image_gpu.cc changed to a 2D-array(width, height 1, two layers).
  - Error fallback changed from GPU_texture_create_error(1, true) to GPU_texture_create_error(2, true).
  - Workbench image, shared tiled-image lookup, material image, and image-editor shader resource declarations now use sampler2DArray.
  - 1D-array texelFetch coordinates (x, layer) were converted to 2D-array coordinates (x, 0, layer).

### Connected material/compositor array textures converted

- gpu_material.cc now creates the shared color-band/curve texture as a 2D-array(width, height 1, layers).
- Updated BSL consumers to sampler2DArray and vec3(t, 0.5, layer):
  - common color ramp and curves nodes,
  - blackbody and wavelength nodes,
  - principled volume spectrum,
  - compositor hue-correct node.
- This preserves the existing width/layer layout while using GLES-supported 2D-array storage.

### Additional plain-1D paths converted

- OCIO view curve mapping:
  - GPUCurveMappping now allocates a 2D texture(width, 1), updates extent as (width, 1, 1), and declares ImageType::Float2D.
  - Display-transform shader texelFetch now uses ivec2(index, 0).
- Fluid transfer function:
  - draw_fluid.cc now creates a 2D texture(width, 1), matching the Workbench volume sampler2D change.

### GLES backend safety changes

- GLTexture::init_internal() now rejects any remaining GPU_TEXTURE_1D / GPU_TEXTURE_1D_ARRAY request on GLES before calling an unavailable desktop GL entry point, and logs the texture name/type. Desktop GL behavior is unchanged.
- GLTexture::proxy_check() now skips proxy texture targets on GLES after its manual size/layer-limit checks. ES 3.2 has no proxy texture targets.
- GLPixelBuffer::map() now uses glMapBufferRange() with write/invalidate flags instead of desktop-only glMapBuffer().
- Direct-state-access calls remain behind the existing desktop-only GL_ARB_direct_state_access capability flag.

### CI trigger coverage

- android-gles-test.yml path filters now include source/blender/blenkernel, compositor, nodes, and imbuf in addition to the existing GPU/draw paths, so these compatibility changes trigger the test workflow.

### Remaining explicitly optional 1D paths

- The OCIO lib shader binder can still request 1D LUTs for non-default/custom OCIO configs.
- The compositor OCIO GPUShaderCreator still defaults allow_texture_1D_ to true; its 1D LUT path needs a dedicated GLES setting/fallback if compositor color conversion is exercised.
- Python GPU scripts can explicitly request 1D or 1D-array textures.
- These requests are caught by the GLES GLTexture guard and logged rather than invoking missing GL functions. Their callers/shader behavior still need follow-up testing; do not claim full optional-feature support yet.

### Review / test status

- No APK build or device test has been run for this patch yet.
- Static review must verify every changed texture type matches its shader resource type, all 1D-array layer/coordinate conversions are correct, and the updated workflow paths cover every modified file.
- The earlier #32 Adreno generated-geometry-shader compiler crash remains a separate blocker and is not fixed by this texture patch.


### Static review pass #1 — patch scope cross-checked

- The temporary patch branch is 32 commits ahead of the audited base and changes 30 files, including the workflow trigger filter and this handoff. No build has run.
- Rechecked the default startup callers:
  - Overlay weight ramp no longer calls ensure_1d().
  - Workbench volume dummy ramp no longer calls ensure_1d().
  - Workbench dummy tile mapping no longer calls ensure_1d_array().
- Rechecked the corresponding active shader/resource types:
  - Overlay weight/paint resources now use sampler2D and sample at y=0.5.
  - Workbench volume resources now use sampler2D and sample at y=0.5.
  - Workbench/image/UDIM/material tile-map resources now use sampler2DArray and layer-aware ivec3 texelFetch coordinates.
  - Material color-band/curve/spectrum resources now use 2D-array storage and sampler2DArray consumers.
  - OCIO view curve mapping now uses 2D storage and a 2D texelFetch coordinate.
- Rechecked data layout: 1D-array data was width × layers; the replacement is width × 1 × layers, preserving contiguous layer-major upload order. Scalar 1D data is width × 1. All corresponding updates and shader coordinates were reviewed.
- Rechecked the new backend guard: unconverted 1D/1D-array requests are rejected before glTexStorage1D or invalid 1D-array targets can be called; the texture name/type is written to stderr for diagnosis. Texture creation failure is handled by the existing gpu_texture_create() cleanup path.
- Rechecked the GLES proxy skip occurs after manual width/height/depth/layer limits are checked.
- Rechecked PBO mapping uses glMapBufferRange() on the already-bound GL_PIXEL_UNPACK_BUFFER; glUnmapBuffer() remains in place.
- Rechecked workflow path filters cover every modified source subtree: blenkernel, compositor, draw, GPU, imbuf, and nodes.
- Remaining optional plain-1D paths are explicitly listed above (custom OCIO LUTs, compositor OCIO LUT generation, and Python-created 1D textures). They are guarded/logged but not yet feature-converted. Do not claim these optional features are fully supported.
- Static review is not a substitute for a compiler run. The first CI build is still required to catch C++/shader compiler issues.
- The #32 generated-geometry-shader Adreno crash remains independent and may reappear after the texture startup blocker is passed.


### Build #33 — grouped GLES 1D/1D-array compatibility patch

- Source commit: d1b0189408fc9934c21a638d8041304cb0d39724.
- Workflow run ID: 47731124466.
- Run URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47731124466
- Workflow name: Android GLES first test APK.
- Trigger: push to android-gles-dec1 after the grouped patch was fast-forwarded from android-gles-texture-audit-patch.
- Latest observed status: in_progress, job "Build GLES APK (lite)".
- No APK or debug symbols have been delivered yet. Once complete, verify both artifacts and matching native-library Build ID before asking for a device test.


## 2026-12-06 — Adreno generated-geometry-shader crash audit opened

User has established a new test-failure procedure: after every failed app test, perform an extensive audit of the complete affected source dependency chain before preparing another fix. This includes relevant callers, create-info declarations, shader sources/includes, generated GLSL, backend capability detection, API requirements, and related call sites—not a one-line patch based only on the top crash symbol. Record inspected files, findings, modifications, and unresolved items here. The scope is the complete affected failure family, not unrelated files across the entire Blender repository.

### Build #33 status at audit start
- Workflow run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47731124466
- Source: `d1b0189408fc9934c21a638d8041304cb0d39724`
- Status last checked: in progress; dependency/LFS fetch stage running.
- No APK or device result yet. This build tests the grouped texture compatibility patch; it does not include a geometry-shader fix.

### Confirmed geometry fallback behavior
Reviewed:
- `source/blender/gpu/opengl/gl_shader.cc`
- `source/blender/gpu/opengl/gl_shader.hh`
- `source/blender/gpu/opengl/gl_backend.cc`
- `source/blender/gpu/opengl/gl_context.hh`
- `source/blender/draw/intern/shaders/draw_view_infos.hh`
- `source/blender/draw/engines/overlay/overlay_private.hh`
- `source/blender/draw/engines/overlay/shaders/infos/overlay_extra_infos.hh`
- `source/blender/draw/engines/overlay/shaders/overlay_extra_wire_vert.glsl`
- `source/blender/draw/engines/overlay/shaders/overlay_extra_wire_frag.glsl`
- `source/blender/draw/engines/overlay/shaders/overlay_common_lib.glsl`
- `source/blender/draw/engines/overlay/shaders/overlay_common.bsl.hh`
- `source/blender/draw/engines/overlay/overlay_shader.cc`

Findings:
- `GLShader::finalize()` generates and compiles a workaround geometry shader when `do_geometry_shader_injection()` returns true.
- The generated shader is a triangle passthrough stage. It copies vertex outputs, optionally forwards layer/viewport values, and optionally generates barycentric varyings.
- Injection is triggered when a shader requests barycentric coordinates but native barycentric support is absent; when layer output is requested but neither layered rendering nor vertex-stage layer output is supported; or when viewport-index output is requested but neither layered rendering nor vertex-stage viewport output is supported.
- The GLES backend explicitly disables layered rendering, vertex shader viewport index, vertex shader layer, and native barycentric support in its GLES capability setup. Any shader requesting one of those builtins is therefore routed through the generated geometry-shader fallback.
- GLES 3.2 includes geometry-shader functionality, so GLES alone does not prove geometry shaders are unsupported. The Adreno crash may be a driver compiler defect, generated-source incompatibility, or a particular shader/create-info interaction. Do not disable all geometry shaders without identifying the actual trigger.
- The reviewed overlay extra-wire create-info declares vertex/fragment stages and draw resources but does not itself declare a geometry source or any of the three triggering builtins. The earlier stack reference to `overlay_extra_wire` is therefore not proof that this exact create-info caused geometry injection. The shader actually reaching `geometry_shader_from_glsl()` and its complete source must be identified from matching diagnostics.
- Android eager overlay precompilation is already excluded by `#if !defined(__ANDROID__)` in `overlay_private.hh`; this does not prevent later lazy compilation when a shader is first used.

### Next audit work — not yet complete
1. Recover the exact Build #32 tombstone/log evidence and identify the shader name, geometry source, and call path reaching `GL_GEOMETRY_SHADER`.
2. Inventory every shader create-info requesting barycentric, layer, or viewport-index builtins, plus every explicit geometry-stage source used by startup/Workbench.
3. Trace the affected shader's full include/resource/interface chain and inspect generated GLSL, including stage preamble and geometry layout declarations.
4. Compare the generated stage against GLES 3.2 requirements and Adreno's reported extensions/limits. Separate unsupported language/API use from likely driver compiler defects.
5. Only then choose the smallest correct fallback or GLES-specific workaround. Preserve desktop GL and the separate Vulkan/Turnip branch.
6. Review every file touched by the grouped fix before one CI build; update this handoff with exact file list and review status.

No geometry-shader source has been modified yet. This is an audit checkpoint, not a completed fix.


## 2026-12-06 — Build #33 device bugreport and expanded audit

### Exact test identity and crash

- Fresh user upload: `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-19-52-10.zip`.
- Build #33 source commit: `d1b0189408fc9934c21a638d8041304cb0d39724`; workflow run: `47731124466`.
- Downloaded Build #33 debug-symbol artifact `16025464102`. Its `libblender.so.debug` GNU Build ID is `983b3cc9bc68b75413397fe79f1871ef53b08022`, exactly matching the latest native tombstone `tombstone_07`.
- `tombstone_07`: 2026-12-06 19:51:51.913 -0800, PID 32300, SDLThread, SIGSEGV, fault address `0x8`, uptime 17 seconds.
- Exact matching symbolization:
  - `GPU_shader_get_uniform()` — `source/blender/gpu/intern/gpu_shader.cc`
  - `workbench::OpaquePass::sync()` — `source/blender/draw/engines/workbench/workbench_mesh_passes.cc`
  - `workbench::Instance::begin_sync()`
  - `DRWContext::engines_init_and_sync()`
- The dumpstate log records the same Workbench shader compile errors again during a later launch around 19:52:20 (PID 428). No second tombstone for that attempt is present in this archive; do not call it a confirmed second native crash.

### Confirmed Workbench shader compilation errors

The failing shader is the Workbench opaque resolve shader selected by `ShaderCache::resolve_get()`.

- `source/blender/draw/engines/workbench/shaders/workbench_common.bsl.hh`: `n.z = 1 - f / 2;` mixes integer literals with floating-point operands. Change to explicitly floating-point literals (e.g. `1.0f - f / 2.0f`).
- `source/blender/draw/engines/workbench/shaders/workbench_composite.bsl.hh`: `views.get(0)` is translated to `_get(draw_View_ctor_(), 0)`, but `draw::View::get` in `draw_view.bsl.hh` takes an unsigned `uint` index. Use `0u`.
- These are shader compile errors, not an OpenGL texture-storage failure.

### Confirmed null-shader failure chain

Reviewed:
- `source/blender/draw/engines/workbench/workbench_mesh_passes.cc`
- `source/blender/draw/engines/workbench/workbench_shader_cache.cc`
- `source/blender/draw/intern/draw_pass.hh`
- `source/blender/draw/intern/draw_command.cc`
- `source/blender/gpu/intern/gpu_shader.cc`
- `source/blender/gpu/GPU_shader.hh`

Findings:
- `gpu::StaticShader::get()` returns null when shader compilation fails.
- `OpaquePass::sync()` passes the returned pointer directly to `deferred_ps_.shader_set()`, then immediately requests a push-constant uniform and binds resources without checking for failure.
- `PassBase::push_constant_offset()` calls `GPU_shader_get_uniform()`; that function dereferences `shader->interface` without a null check. This is the exact tombstone crash.
- The failure path is broader than the first null dereference: `PassBase::shader_set()` queues a ShaderBind command even for null, and `ShaderBind::execute()` calls `GPU_shader_get_default_constant_state(shader)` before binding. Draw/dispatch methods also assert that a shader exists. Resource-name lookups dereference the shader interface.
- Fix must cover failed shader use consistently: safe null behavior for shader interface queries/bind, skip invalid shader-bind/specialization/draw/dispatch work, and ensure a failed pass cannot submit a draw with stale shader state. Do not fix only `GPU_shader_get_uniform()` and leave the later command path unsafe.

### Texture patch result

- Current dumpstate contains no `glTexStorage1D`, “No provider of glTexStorage1D”, `glMapBuffer`, `GPU_TEXTURE_1D`, or `GL_TEXTURE_1D_ARRAY` failure strings.
- This is positive device evidence that the Build #33 1D/1D-array startup blockers no longer appear in this test. It does not prove optional custom-OCIO/Python 1D paths are fully supported; those remain documented above.

### Reconciliation of the old “geometry shader crash” diagnosis

- The current archive retains older tombstones from Build #28 (Build ID `ccd3e4d46c9246c6743492094883abdc94bbcf6b`, 12:06/12:10) and Build #29 (Build ID `a58fb68337dc2f41f7583a6da4b14f16f6c1d17a`, 14:53).
- These were symbolized with their own exact Build #28 and #29 debug artifacts. Their Blender call paths reach `GLShader::vertex_shader_from_glsl()` / `create_shader_stage(GL_VERTEX_SHADER)` during Overlay startup. They are vertex-stage Adreno compiler crashes, not generated-geometry-stage crashes.
- The Build #32 report at 17:06 had a fresh `glTexStorage1D` abort; its retained 12:06/14:53 tombstones were older Build #28/#29 attempts, not Build #32. The prior handoff wording that classified those retained tombstones as a Build #32 generated-geometry crash was incorrect and is superseded by this exact-symbol correction.
- The current Build #33 tombstone is the Workbench null-shader crash above. This archive contains no confirmed Build #33 geometry-stage compiler crash.

### Actual GLES geometry-fallback source defect found

Reviewed the generated fallback in `source/blender/gpu/opengl/gl_shader.cc` and the GLES shader preamble path.

- GLES backend capability flags disable native barycentric support and vertex-stage layer/viewport-index support, so a shader requesting one of those builtins can enter `do_geometry_shader_injection()`.
- The generated geometry stage declares `noperspective out vec3 gpu_BaryCoordNoPersp;`; the fragment stage declares `noperspective in vec3 gpu_BaryCoordNoPersp;`.
- The generated geometry and fragment stages use the GLES `#version 320 es` preamble. GLSL ES 3.20 only defines `smooth` and `flat` interpolation qualifiers; `noperspective` is not part of the ES 3.20 language. Khronos GLSL ES 3.20 specification, section 4.5: https://registry.khronos.org/OpenGL/specs/es/3.2/GLSL_ES_Specification_3.20.html
- This is a genuine generated-geometry fallback incompatibility to fix even though it is not the cause of the Build #33 tombstone.
- Correct emulation candidate: retain `flat gpu_pos[3]` and smooth barycentrics, then reconstruct screen-space barycentrics in the fragment stage using `gpu_BaryCoord * vec3(gpu_pos[0].w, gpu_pos[1].w, gpu_pos[2].w)`, normalized by the component sum. This follows from the perspective-correct interpolation equation; verify against all consumers and generated interfaces before implementing.
- Existing fallback hardcodes triangle input/output. Its comment acknowledges that non-triangle primitives are unsupported. Audit all actual layer/viewport/barycentric trigger sites and ensure the fallback is only applied to triangle-compatible shaders or provide correct layouts.
- No geometry or Workbench source has been changed yet. No new build has been started.

### Next work before any new build

1. Finish tracing all consumers of `gpu_BaryCoord` and `gpu_BaryCoordNoPersp`, confirm the reconstruction formula and interface matching, and audit the triangle-only fallback assumption against all builtin trigger sites.
2. Patch Workbench float literals and the unsigned view index.
3. Add complete failed-shader handling across Draw Pass command recording/execution and GPU shader query/bind APIs; inspect every affected overload before editing.
4. Review all changed files and dependencies together. Run CI only after all three issue families are addressed and the complete source review is recorded.
5. Preserve desktop GL behavior and keep the Vulkan/Turnip branch untouched.


## 2026-12-06 — Build #34 recovery and crash-fix audit (in progress)

### Build identity reconciliation

- User explicitly corrected that **Build #34 is the latest/last build**. Do not describe Build #33 as the latest build.
- Exact Build #34 source commit, workflow run ID, APK artifact ID, debug-symbol artifact ID, and device-test result have not yet been recovered. Keep these fields unresolved rather than guessing.
- The active `android-gles-dec1` branch is three commits ahead of Build #33 source commit `d1b0189408fc9934c21a638d8041304cb0d39724`; comparing those commits shows that all three later commits changed only this handoff file. No source-code change after Build #33 is present on the active branch. This does not prove which source commit was used for Build #34.
- Build #33 remains a useful known reference only: source `d1b0189408fc9934c21a638d8041304cb0d39724`, workflow run `47731124466`, APK artifact `16025229812`, debug-symbol artifact `16025464102`. Its device tombstone was the Workbench null-shader crash documented above, not a confirmed texture-storage failure.

### Temporary source-fix branch

- Created `android-gles-build34-fix-audit` from `android-gles-dec1`.
- The workflow is restricted to pushes on `android-gles-dec1`; updates on this temporary branch have not triggered CI. No workflow-dispatch build was started.
- Workbench shader compile fixes:
  - `workbench_common.bsl.hh`: changed mixed integer/float expression `1 - f / 2` to `1.0f - f / 2.0f`.
  - `workbench_composite.bsl.hh`: changed `views.get(0)` to `views.get(0u)`, matching the unsigned index parameter.
- GLES barycentric fallback:
  - The BSL `BARY_COORD` resource maps to `gpu_BaryCoord`.
  - Current shader-source search finds no consumer of `gpu_BaryCoordNoPersp`; it appears only in generated backend declarations.
  - GLES now generates only the smooth `gpu_BaryCoord` varying. It omits the unsupported GLSL ES 3.20 `noperspective` varying and its associated `gpu_pos[3]` varying. Desktop GL generation remains unchanged.
  - Production EEVEE barycentric consumers are surface shaders. Mesh surfaces use triangles; curves, point-cloud surfaces, and GSplat surfaces use triangle strips. GLES sets `GCaps.multi_viewport_support` false, so conditional EEVEE viewport-index builtins are not enabled. No production BSL layer builtin use was found. The current injected triangle geometry layout is therefore compatible with the identified production triggers.
- Failed-shader safety:
  - GPU shader binding, resource-query getters, uniform setters, debug-name lookup, cache warming, and default-specialization-state lookup now tolerate null shader pointers.
  - Draw command execution now clears invalid shader state and skips resource binds, push constants, specialization updates, regular/multi/indirect draws, and compute dispatches when no valid shader is bound. This prevents a failed pass from drawing with stale shader state.
  - `ResourceBind::execute` now receives `RecordingState`; the only pass submission call was updated accordingly.
- Files changed on the temporary branch:
  - `source/blender/draw/engines/workbench/shaders/workbench_common.bsl.hh`
  - `source/blender/draw/engines/workbench/shaders/workbench_composite.bsl.hh`
  - `source/blender/gpu/opengl/gl_shader.cc`
  - `source/blender/gpu/intern/gpu_shader.cc`
  - `source/blender/draw/intern/draw_command.hh`
  - `source/blender/draw/intern/draw_command.cc`
  - `source/blender/draw/intern/draw_pass.hh`
- Latest source-fix commit before this handoff update: `d391e61f3d4a8b42ac389860b64b086d61f21cca` (also guards null input to `GPU_shader_set_parent`).
- No CI build, APK, or device test has been produced from this temporary branch.

### Texture-path caution

- The current GLES `GLTexture::init_internal()` rejects `GPU_TEXTURE_1D` and 1D-array types before its dimension-one `glTexStorage1D` branch. Buffer textures use the separate `init_internal(VertBuf *)` overload.
- Build #33's bugreport contained no `glTexStorage1D` failure string. Do not change this texture path based only on the older Build #32 failure; first recover Build #34's actual log/tombstone and establish the exact texture type and initialization route.

### Next work

1. Finish static review of all null-shader API/command paths and the generated GLES shader interface.
2. Reconcile Build #34's exact source/run/artifacts/test result before selecting the next build number or claiming what its crash was.
3. Review the complete seven-file patch as one change, then update this handoff with any corrections.
4. Only after review, fast-forward the patch to `android-gles-dec1` for one CI build. Preserve the Vulkan/Turnip branch untouched.


### Additional artifact reconciliation note

- The Library's newest raw bugreport currently available in this session is `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-06-12-06-25.zip`.
- The active handoff explicitly identifies that archive as **Build #28** (commit `7a41ba638983e8c80654d454b84b7ea53360e645`, run `47644950040`), and its latest tombstone is a Qualcomm Adreno vertex-shader compiler crash. It is not Build #34 and must not be used as Build #34 evidence.
- The raw Build #33 report referenced above (`2026-12-06-19-52-10.zip`) is not present in the current Library/conversation file listing; the Build #33 findings here are preserved from the prior handoff analysis.


## 2026-12-06 — Build #35 triggered from reviewed crash-fix patch

- The reviewed seven-source-file patch was fast-forwarded from `android-gles-build34-fix-audit` to active branch `android-gles-dec1`.
- Workflow comment updated to identify this validation build.
- Source commit used for the workflow trigger: `61c2bc24d2063326b2505cdf14150e609fad7801`. The functional source-fix commit immediately before the workflow-comment-only commit is `d391e61f3d4a8b42ac389860b64b086d61f21cca`.
- Android GLES workflow run: **#35**, run ID `47754912555`, status `pending`.
- At handoff update time, no job had been created/reported yet; no APK or symbols artifact is available. Do not ask the user to install anything until CI completes and both artifacts are checked.
- Build #34 remains the latest user-reported prior build, but its exact commit, run ID, artifacts, and device result remain unresolved. Build #35 is the first build of the reviewed fix patch.


## 2026-12-07 — Build #34 reconciliation and pre-build audit

### Build identity correction

- Recovered **Build #34**: workflow run ID `47754857731`, run number `34`, event `push`, branch `android-gles-dec1`, head commit `4ce24e1e76b3c4e1ec76c6cf20257c6b3dd97731`.
- The run's head commit message is `Refresh handoff with final null-shader guard commit`.
- Comparing Build #34 head `4ce24e1e76b3c4e1ec76c6cf20257c6b3dd97731` against functional source-fix commit `d391e61f3d4a8b42ac389860b64b086d61f21cca` shows exactly one difference: `ANDROID_GLES_DEC1_HANDOFF.md`. Therefore **Build #34 already contains the complete seven-file source-fix patch**. This supersedes the earlier unresolved Build #34 source identity and the earlier statement that Build #35 would be the first build of the patch.
- Build #34 is still `in_progress`. Its only job, `Build GLES APK (lite)` (job ID `146415796059`), is currently in `Fetch Blender LFS data and prebuilt dependencies`; compilation and APK assembly have not started. No artifacts are available yet.
- The workflow job log endpoint currently returns BlobNotFound while this job is running; retry after the job advances or completes.

### Build #35 is a duplicate queued run

- Build #35 is run ID `47754912555`, run number `35`, head commit `61c2bc24d2063326b2505cdf14150e609fad7801`, status `pending`.
- Comparing Build #35's head with Build #34's head shows only `.github/workflows/android-gles-test.yml` changed (the build-identification comment). The Blender source tree is identical.
- The workflow concurrency group is `android-gles-first-test` with `cancel-in-progress: false`, so #35 is queued behind #34. It is a duplicate validation of the same source, not a new code build. Do not trigger another build. The available GitHub connector actions do not expose a workflow-cancel operation; leave #35 queued rather than attempting an unsupported cancellation.

### Pre-build source audit completed

- Rechecked all seven changed source files and the Android GLES workflow on `android-gles-dec1`.
- Workbench BSL fixes are present: floating-point literals in the normal-depth expression and unsigned literal for `View::get(uint)`.
- GLES barycentric fallback emits only the smooth `gpu_BaryCoord` varying. It does not emit the unsupported GLES `noperspective` varying or the associated `gpu_pos[3]` varying. Desktop GL retains the previous noperspective path. The BSL barycentric resource maps to `gpu_BaryCoord`; the existing passthrough geometry workaround still assumes triangle input, and that limitation remains explicit.
- Audited every `GPU_shader_*` function in `gpu_shader.cc` that accepts a shader pointer. Null inputs are either handled directly or safely passed through guarded helpers; `GPU_shader_free(nullptr)` is safe via `delete nullptr`.
- Failed shader binds clear recorded shader state and unbind the GPU shader. Resource binds, push constants, specialization constants, draw calls, and compute dispatches are skipped when no valid shader is active. Regular draw instance offsets still advance before the skip. The `ResourceBind::execute(RecordingState &)` declaration, definition, and sole call site agree.
- Workflow review confirms the Android GLES configuration explicitly enables GLES/OpenGL and disables Vulkan, pins Android NDK r30, uses a conservative two-job build, and separately uploads the APK and native debug symbols.
- No local C++ compilation was performed; CI remains the compile validation. No additional source changes were made during this audit.

### Next actions

1. Monitor Build #34 through dependency setup, compilation, APK assembly, symbol preservation, and artifact upload.
2. If Build #34 succeeds, inspect the APK and debug-symbol artifact and verify the native Build ID matches before any device test.
3. If Build #34 fails, inspect the failing step and concise relevant log excerpt before changing source.
4. Build #35 is queued with the same source. Do not trigger another build or treat #35 as a distinct source revision.
5. Keep the Vulkan/Turnip branch untouched.


## 2026-12-09 — Build #35 verified and ready for device test

- Current branch HEAD: `906cc773e8ec84f696a464256834ea293bcfbd9c`. Compared with Build #35 head `61c2bc24d2063326b2505cdf14150e609fad7801`, the two intervening commits modify only this handoff. No source changes have occurred since Build #35; no Build #36 or later GLES run exists.
- Build #34 (run `47754857731`) failed at Gradle project configuration because Maven Central returned HTTP 429 while resolving `com.android.tools.build:gradle:9.2.0`. Native C++ compilation and symbol preservation completed; APK assembly did not. This was a dependency rate-limit failure, not a source compile failure.
- Build #35 (run `47754912555`) completed successfully. Native compilation, APK assembly, package verification, debug-symbol preservation, and both artifact uploads succeeded.
- Build #35 APK artifact ID `16038983455`; ZIP SHA-256 `5f624ad92bdae8b9a421a70db9e3fd31468fb5cbb87b0fff37ccc2e415a098dd`.
- Build #35 symbols artifact ID `16038599390`; ZIP SHA-256 `5eba628d89805f5393b63d1a9250aedadb0ff0a4da3ffdbfb6756b6877a4bcc3`.
- Extracted APK `blender-5.3.0-android-gles-test.apk`: 321,720,851 bytes; SHA-256 `3d212b9d18ca323e400cd5574114c52dfdeda6036f0ac4d3ecc62df20a38d8f6`.
- APK `lib/arm64-v8a/libblender.so` Build ID and symbols `libblender.so.debug` Build ID both equal `f332f6c30418c513f790c7ba0d8b05e218b8fc7a`. Exact match verified; this is the APK to test.
- Build #34 and #35 use the same reviewed seven-file source-fix set. The source fixes cover Workbench shader type errors, the GLES barycentric fallback's unsupported ES `noperspective` varying (desktop path unchanged), and null/failed-shader safety across GPU shader APIs and Draw Pass commands.
- The two recoverable Dec 5 prior-thread summaries establish the initial scope and repo but are not complete transcripts; they contain no later APK test result. Use the handoff and GitHub run/artifact records as the authoritative chronology. User's target remains Galaxy S10+ / Snapdragon 855 / Adreno 640 / Android 12. Keep Vulkan/Turnip untouched.
- Next: user tests Build #35 on the S10+. If it fails, obtain a fresh bugreport and audit the complete implicated failure family before another code change or build. Do not start Build #36 before that test result.



## 2026-12-09 — Build #35 device crash audit and fluid-overlay compatibility patch

### Fresh device evidence
- Inspected uploaded report `bugreport-beyond2qltesq-SP1A.210812.016-2026-12-09-15-49-17.zip`.
- Newest tombstone: `FS/data/tombstones/tombstone_13`, timestamp `2026-12-09 15:49:06.941793198-0800`, process uptime 16s, `org.blender.blender`, SDLThread, SIGSEGV / SEGV_MAPERR at `0xf0`, null pointer dereference.
- Dumpstate contains a second launch crash at `15:49:28.079254544-0800`, process uptime 5s, same SIGSEGV/fault address and identical stack. These are two distinct app launches, not one continuous crash.
- Both tombstones carry Build ID `f332f6c30418c513f790c7ba0d8b05e218b8fc7a`, matching the verified Build #35 APK and debug symbols. This confirms the report is testing the expected APK.
- Crash occurs inside Qualcomm `libllvm-glnext.so` during `QGLCCompileToIRShader`, called by Adreno GLES. It is a driver compiler crash, not Blender's own null-shader dereference.
- Build #35 symbols resolve the Blender stack:
  - `GLShader::create_shader_stage`, `gl_shader.cc:1364` at `glCompileShader`.
  - `GLShader::vertex_shader_from_glsl`, `gl_shader.cc:1412`.
  - `ShaderCompiler::compile`, `gpu_shader.cc:1014`.
  - `StaticShader::get`, `GPU_shader.hh:522`.
  - `overlay::Fluids::begin_sync`, `overlay_fluid.hh:58`.
  - Caller: `overlay::Instance::begin_sync`, `overlay_instance.cc:491`.
- This is not the earlier generated geometry-shader crash. The failing stage is a plain vertex shader; the create-info has no geometry source.

### Complete affected source/dependency audit
Inspected:
- Overlay orchestration and lazy/eager shader setup: `overlay_instance.cc`, `overlay_instance.hh`, `overlay_private.hh`, `overlay_shader.cc`, `overlay_fluid.hh`, `overlay_base.hh`.
- Fluid shader declarations and sources: `overlay_volume_infos.hh`, `overlay_volume_velocity_vert.glsl`, `overlay_volume_gridlines_vert.glsl`, `overlay_varying_color.glsl`, `overlay_common_lib.glsl`.
- Shader dependencies and interfaces: `draw_object_infos_infos.hh`, `draw_model_lib.glsl`, `draw_view_infos.hh`, `draw_view_lib.glsl`, `draw_volume.bsl.hh`, selection shader library.
- GPU shader generation/compilation: `GPU_shader.hh` (`StaticShader`), `gpu_shader.cc`, `gl_shader.cc`, GLES `gpu_shader_compat_glsl.glsl` and generated vertex preamble.
- Pass safety/order: `draw_pass.hh`, `draw_command.cc`, and `ShapeInstanceBuf` implementation in `overlay_private.hh`.

Confirmed findings:
1. `Resources::init` excludes Android from eager overlay shader compilation, but `Fluids::begin_sync` still calls `.get()` for all six fluid shader variants unconditionally. `StaticShader::get()` compiles synchronously when no async handle exists. Thus every normal viewport startup compiles fluid shaders even if the scene has no fluid modifier.
2. The first unconditional request is `overlay_volume_velocity_needle`. Its `USE_NEEDLE` vertex path contains function-local `constexpr` arrays for corner coordinates and edge indices, with dynamic indexing by `gl_VertexID`. GLES compatibility maps `constexpr` to GLSL `const`.
3. The three grid-lines variants share `overlay_volume_gridlines_vert.glsl`, which contains the same function-local constant-array/dynamic-index pattern. They are queued immediately after the velocity variants, so fixing only the first shader would leave the same pattern in the next fluid shader family.
4. The common shader dependencies use GLES 3.2-supported vertex ID, instance ID, sampler3D, `textureSize`, `texelFetch`, UBO and SSBO features. The selected default shader is non-selectable, making the selection helper a no-op. No geometry stage or geometry builtin is requested by these create infos.
5. The same `Fluids::end_sync` unconditionally calls `extra_shape.get()` even when its cube instance buffer is empty. `ShapeInstanceBuf::end_sync` itself returns early for an empty buffer, so this shader request is also unnecessary on a scene with no fluid objects.
6. The two crash records repeat the same first shader path and Build ID. No GLES shader compiler diagnostic or expanded source dump was preserved in this bugreport, so the exact internal Adreno compiler defect is not proven; the local constant-array pattern is the concrete source-level suspect and is being removed without changing vertex order or geometry.

### Patch assembled on temporary branch `android-gles-build36-fluid-audit`
- Defer each of the six fluid shader `shader_set(...get())` calls from `begin_sync` to the corresponding `object_sync` path. Only compile the velocity/gridline variant actually selected by an active fluid object.
- Guard the parent `extra_shape.get()` call behind a non-empty fluid voxel-cube buffer.
- Replace the local constant arrays and dynamic indexing in both affected vertex shaders with switch-based corner lookup. The original needle vertex-to-corner mapping and gridline edge order/coordinates are preserved.
- No Vulkan/Turnip code is touched.
- This is a source patch under review only. No CI build or device test has been run yet.
- Next: review the exact patch/diff, then fast-forward to `android-gles-dec1` for one CI build. If the APK builds, verify its native Build ID against debug symbols before asking for another phone test. If the next device run fails, audit the new failure before changing source.


### Build #36 CI status
- The reviewed fluid-overlay patch was fast-forwarded to `android-gles-dec1` at source commit `180cb6bda5bb8c9d6e6b72eda2588e1315d05935`.
- Android GLES workflow run **#36**, run ID `48435584035`, is now `in_progress`: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/48435584035
- Job: `Build GLES APK (lite)`, job ID `148773400343`.
- This run includes the three source files audited above plus the workflow label update. No further source edits have been made since the run started.
- No APK or symbols are available yet. Once CI finishes, verify both artifacts and matching Build IDs before another device test.
