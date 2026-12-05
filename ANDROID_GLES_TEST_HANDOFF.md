# Blender Android — GLES first-test handoff

Updated: 2026-12-05 UTC

## Latest GLES work (source-level, not yet compiled)
- `725978f918`: guarded desktop-only GL state calls in `gl_state.cc` (seamless cube-map/multisample enables, provoking-vertex selection, clip control, polygon/line smoothing, and legacy point-size state) so GLES contexts do not issue unsupported desktop commands.
- `e2241eb8b3`: guarded desktop stereo-buffer queries and desktop front/back-left selectors in `gl_context.cc`; GLES logical front/back wrappers now use the single `GL_BACK` drawable buffer.
- `9b180cacf9`: replaced the remaining `glDrawBuffer` calls in `gl_framebuffer.cc` with the GLES 3-compatible `glDrawBuffers` API.
- These are reviewed source edits only. No compile or Android runtime test has been run; shader compatibility remains a major blocker.

## Goal and constraints
- Target: Samsung Galaxy S10+ (SM-G975U, Adreno 640).
- User is Android-only; no PC is available.
- Active target is the SDL GHOST / SDLActivity Android route and an experimental OpenGL ES build. Do not switch back to the Turnip Vulkan diagnostic unless explicitly requested.
- Deliver a first experimental APK, even if it exposes further runtime failures. Never claim an APK exists until it is built and verified.
- Keep user updates short and update this handoff after meaningful changes.

## Repository state
- Writable fork: `JamesHarris92/Blender-S10-Fork`
- Working branch: `android-gles-first-test`
- Base commit: `ee5957e36dc9330f84fa0b8569748f98b05233d9`
- Latest source-code changes now also include the GLES-compatible SSBO readback implementation (`bcadd9b...`), removal of obsolete persistent-map cleanup (`9d6fc80...`), and removal of the now-unused `persistent_ptr_` member (see latest commit below).
- Latest branch commit is the header cleanup recorded immediately before this handoff update; see Git history for exact SHA.

## Changes committed
1. Root `CMakeLists.txt`
   - Android now has an explicit `WITH_OPENGL_BACKEND` CMake option, default OFF.
   - Existing Android behavior remains unchanged unless the experimental option is enabled.
   - Desktop and Apple behavior is preserved.
2. `intern/ghost/intern/GHOST_WindowSDL.cc`
   - Android OpenGL window contexts request ES 3.2, then 3.1, then 3.0.
   - Non-Android keeps desktop GL 4.6 down to 4.3.
3. `intern/ghost/intern/GHOST_SystemSDL.cc`
   - The same ES version fallback is applied to offscreen contexts.
   - Non-Android offscreen contexts retain GL 4.6 down to 4.3.
4. `source/blender/gpu/opengl/gl_backend.cc`
   - Detects desktop GL versus GLES using the pinned Epoxy API.
   - Recognizes Qualcomm/Adreno devices.
   - Allows experimental GLES 3.2 through the platform support gate while retaining desktop GL 4.3 requirements and desktop-only extension checks.
   - Uses `GL_MAX_VARYING_VECTORS` for GLES and conservative capability flags for unsupported desktop-only features.

## Verification so far
- The fork is writable and the branch was created successfully.
- Source commits were created and their GitHub diffs were fetched and reviewed.
- The initial GLES bring-up changes touched four source files; subsequent compatibility work additionally changed `source/blender/gpu/opengl/gl_state.cc`, `gl_context.cc`, and `gl_framebuffer.cc`.
- The CMake option is opt-in, so default Android builds do not change.
- No source compilation, CMake configure, APK packaging, installation, or phone test has been run.
- No APK artifact exists yet.
- The GLES backend changes are source-level experimental edits only; their compatibility with the exact Android GLES driver is unverified.

## Important remaining blockers
- The backend now has a preliminary API-aware GLES 3.2 branch, but it has not been compiled or device-tested. It deliberately does not claim full GLES compatibility.
- The first GLES compatibility pass now guards several desktop-only state calls in `gl_state.cc`, avoids desktop stereo/default-buffer selectors in `gl_context.cc`, and replaces desktop `glDrawBuffer` calls with GLES-compatible `glDrawBuffers`. These are source-reviewed only; behavior still needs compilation and runtime verification.
- The GLES logical `front_left` wrapper currently aliases the single `GL_BACK` drawable buffer. Verify this does not break any code that assumes front/back are distinct.
- Shader generation still hardcodes GLSL 4.30 and desktop-only extensions. The investigation confirmed the preamble is assembled in `gl_shader.cc` through four stage-specific `glsl_patch_*_get()` functions and `gpu_shader_glsl_extension.glsl` is a runtime-generated extension reference.
- GLES 3.2 requires `#version 320 es`; simply changing the version is insufficient. The vertex preamble currently requires `GL_ARB_shader_draw_parameters` and maps `gpu_BaseInstance` to `gl_BaseInstanceARB`. A GLES adapter must detect `GL_EXT_shader_draw_parameters` (and map its GLES built-ins if available) or provide a real draw-batching/base-instance fallback. Do not silently define base instance as zero without proving all draw paths are compatible.
- Geometry shaders and compute shaders are part of GLES 3.2, but desktop-only extension names and built-ins must be filtered per API. Keep shader preambles separate for desktop GL and GLES to avoid regressions.
- Additional draw-path blocker found in `gl_batch.cc`: regular draws unconditionally call desktop `glDrawElementsInstancedBaseVertexBaseInstance` / `glDrawArraysInstancedBaseInstance`; indirect and multi-draw-indirect paths also use desktop entry points. These need API/extension-aware wrappers or safe fallbacks. This is directly related to `gpu_BaseInstance` in the shader preamble; do not implement a shader-only adapter and assume batching works.
- The first target should be an experimental launch/Workbench smoke test; EEVEE and broad shader/readback compatibility are later work.

## Build environment status
- The repository tree at the base commit contains no `.github/workflows/` Actions workflows.
- `build_files/android/BUILDING.md` states that the GitHub repository is a mirror without the required LFS/submodule content; the Android ARM64 prebuilt dependencies and host libraries must be fetched separately from projects.blender.org. It also requires NDK r30 beta1, Android SDK/build tools, CMake 3.26+, Ninja, Java, and host GCC 14+/Clang 17+.
- The checked-in `build_files/android/build_apk.sh` packages through `build_files/android/apk` and is documented as a NativeActivity/Vulkan route; do not assume it creates the requested SDLActivity APK.
- The SDLActivity route is the root CMake + `release/android` Gradle staging path (`platform_android_gradle.cmake`). The exact reproducible configure command still needs to be recovered.
- The current assistant runtime has no local Blender checkout, Android SDK/NDK, adb, or populated Android dependency checkout. GitHub file/commit access alone cannot compile Blender.
- Do not invent a build runner or label a source commit as a test build. A real Android-capable build environment must be provisioned before APK creation.

## Next actions
1. Continue auditing remaining OpenGL backend files for desktop-only calls and enum assumptions; confirm the framebuffer changes against the pinned GLES headers.
2. Audit `GLBatch` draw entry points and determine the available GLES equivalents/extensions (`GL_EXT_base_instance`, indirect and multi-draw-indirect support) before designing the `gpu_BaseInstance` shader fallback.
3. Design the GLES shader preamble as a separate adapter: select `#version 320 es`, emit only supported GLES extensions, and resolve `gpu_BaseInstance` / draw-parameter behavior before enabling shader compilation.
4. Verify the exact SDL3 version bundled/used by this source and confirm the ES profile attribute constants against its headers.
5. Provision a Linux build runner with the official host/Android dependency trees, NDK r30 beta1, SDK/build tools, CMake 3.26+, Ninja, and Java. Do not use the NativeActivity package script as a substitute for the SDL Gradle route.
6. Recover the exact SDL Gradle configure invocation, configure with `-DWITH_OPENGL_BACKEND=ON`, build/package the APK, inspect it, then test on the S10+ and record the first runtime logs.


## Additional GLES draw/shader audit (2026-12-05)
- Confirmed the standard batch path in `source/blender/gpu/opengl/gl_batch.cc` calls `glDrawElementsInstancedBaseVertexBaseInstance` for indexed batches and `glDrawArraysInstancedBaseInstance` for non-indexed batches, without an API/extension branch.
- The same file uses `glDrawElementsIndirect` / `glDrawArraysIndirect` and `glMultiDrawElementsIndirect` / `glMultiDrawArraysIndirect` for indirect paths. These need independent GLES capability checks/fallbacks; do not assume every ES 3.2 driver exposes multi-draw-indirect.
- `gl_batch.hh` already contains `vao_base_instance_` and `base_instance_` fields commented as a fallback for missing ARB base-instance support, but the current `GLBatch::draw()` implementation does not use them. This may be a useful existing design hook, but its intended semantics must be recovered before reuse.
- GLES-specific base-instance support is exposed by `GL_EXT_base_instance` on implementations that provide it (EXT-suffixed entry points). A fallback must preserve both instanced-attribute indexing and shader-visible `gpu_InstanceIndex`; simply dropping the base-instance argument is incorrect when `i_first` is nonzero.
- The current desktop shader preamble enables `GL_ARB_shader_draw_parameters` unconditionally and maps `gpu_BaseInstance` to `gl_BaseInstanceARB`. GLES cannot inherit this desktop preamble. The GLES path needs a deliberate strategy: use a supported ES extension if present, otherwise provide a per-draw uniform/attribute-offset fallback for ordinary draws and explicitly gate paths whose per-draw metadata cannot be emulated safely.
- Shader compatibility source is at `source/blender/gpu/shaders/compat/gpu_shader_compat_glsl.glsl` (not directly under `shaders/`). It is a broad shared GLSL compatibility header, not an ES translator by itself. Its current runtime-generated extension reference only defines desktop GL 4.3 and Vulkan 4.5 branches.
- The four stage preambles in `gl_shader.cc` each hardcode `#version 430`. An ES branch should be generated separately with `#version 320 es`, ES precision defaults, and only extensions verified on the active context. Keep the existing desktop preambles unchanged.
- Khronos documentation confirms base-instance affects instanced attribute fetch independently of `gl_InstanceID`; the shader's explicit instance-index mapping must be preserved. References: Khronos OpenGL ES extension registry and OpenGL base-instance semantics.
- No code was changed in this audit. This is a source investigation only; no compilation or runtime verification has occurred.

## Immediate implementation sequence
1. Add explicit GLContext capability flags for GLES base-instance, draw-parameter shader support, and multi-draw-indirect only after confirming the pinned Epoxy headers expose the needed extension names/functions.
2. Implement ordinary draw fallbacks first, preserving base-vertex and base-instance semantics; use the existing VAO fallback fields only if their required rebinding/offset behavior is verified.
3. Gate or emulate indirect/multi-draw paths separately; do not silently route multi-draw through a single-draw API if shader draw IDs or command-specific base instance are used.
4. Add a separate GLES shader preamble path and compile representative built-in shaders before attempting broad Blender shader coverage.
5. Keep first target as Workbench/launch smoke test; EEVEE and complete shader feature parity are out of scope for the first APK.


## Texture and storage-buffer audit (2026-12-05)
- Reviewed `gl_texture.cc` and `gl_storage_buffer.cc`. The existing `GLContext::direct_state_access_support` branches already route many desktop DSA operations to bind-based alternatives, so those guarded calls are not all immediate GLES blockers.
- Important unconditional texture calls remain:
  - `glTextureView` in texture-view initialization.
  - `glCopyImageSubData` in texture copying.
  - `glGetTextureSubImage` in texture readback (both source-view and normal texture paths).
  - The readback function is especially important: GLES has no desktop-style `glGetTextureSubImage` core entry point; a supported framebuffer/PBO readback route or a carefully scoped unsupported-path guard is needed.
- Texture updates, parameter changes, mip generation, and buffer-texture setup mostly have existing `direct_state_access_support` branches with bind-based alternatives. Preserve and verify those paths rather than rewriting them unnecessarily.
- Storage-buffer issues:
  - `async_flush_to_host()` unconditionally allocates the readback buffer with `glBufferStorage(... GL_MAP_PERSISTENT_BIT ...)`. Persistent buffer storage/mapping is not guaranteed by GLES 3.2 and needs an extension-gated or non-persistent fallback.
  - The synchronous `read()` fallback calls `glGetBufferSubData`, which is not a GLES core readback API. A map-after-sync path using supported buffer mapping, or another explicit GLES readback strategy, is required.
  - `glCopyNamedBufferSubData` and `glGetNamedBufferSubData` are already behind desktop DSA checks, but their non-DSA fallback also needs review: `glGetBufferSubData` is still desktop-only.
  - `glMemoryBarrier`, sync objects, and `glMapBufferRange` are available in GLES 3.x, but persistent mapping flags/semantics are a separate capability.
- This audit did not change implementation code. The earlier source-level compatibility edits and this audit remain uncompiled and untested.


### Texture audit correction
- `glCopyImageSubData` is part of OpenGL ES 3.2 core, so it should **not** be treated as a desktop-only blocker for the requested ES 3.2 context. The earlier bullet listing it among possible blockers is superseded by this correction.
- `glTextureView` is not an ES 3.2 core function; GLES implementations expose texture views through `GL_OES_texture_view` / `glTextureViewOES` (or vendor-equivalent extension). The current unconditional unsuffixed call needs an extension-aware path or a fallback that avoids texture views.
- Khronos' ES 3.2 specification confirms `CopyImageSubData` is part of the core ES API; the ES extension registry lists `GL_OES_texture_view`. The target phone's actual extension string still needs runtime confirmation.


## First implementation step: GLES-safe SSBO readback (2026-12-05)
- Changed `source/blender/gpu/opengl/gl_storage_buffer.cc` in commit `bcadd9b33c18ad8794aa66a28a7f4f65e51d6fb8`.
- Removed the unconditional dependency on `glBufferStorage` + `GL_MAP_PERSISTENT_BIT` for the asynchronous host-readback buffer. It now allocates ordinary `GL_STREAM_READ` storage and maps only after the GPU copy fence completes.
- Replaced the non-DSA synchronous `glGetBufferSubData` path with `glMapBufferRange(..., GL_MAP_READ_BIT)`, copy, and unmap. GLES 3.x supports buffer mapping; `glGetBufferSubData` is desktop-only.
- Changed the post-copy barrier to `GL_BUFFER_UPDATE_BARRIER_BIT`, matching the subsequent buffer-map/read operation rather than relying on client-mapped persistent storage.
- This is an initial compatibility implementation, not yet compiled. It trades persistent-map efficiency for a portable readback path and keeps the async fence behavior.
- Follow-up required: check every caller's expectation for `async_flush_to_host()`, ensure failed map results are handled in release builds, and compile/test on CI. The obsolete `persistent_ptr_` member has now been removed from `gl_storage_buffer.hh`; a repository-wide source check found no remaining use in the implementation file.


## Follow-up cleanup (2026-12-05)
- Removed the unused `persistent_ptr_` member from `source/blender/gpu/opengl/gl_storage_buffer.hh`. The previous implementation change had already removed all persistent-mapping allocation and destructor cleanup; this completes the cleanup and avoids leaving a misleading dead member.
- The latest `gl_texture.cc` inspection confirms the two desktop-only texture hazards remain at `glTextureView` (texture-view initialization) and `glGetTextureSubImage` (both texture readback branches). `glCopyImageSubData` remains GLES 3.2 core and is not a blocker.
- The Vulkan diagnostic workflow run #12 is currently in progress on commit `ee0bef22da0df5f46758f87ac5657a8418ebe449`; its artifact-upload fix has not yet been verified.


## Verified GLES extension distinction (2026-12-05)
- Confirmed from the Khronos/OpenGL ES extension header that `GL_EXT_base_instance` exposes the three EXT-suffixed draw entry points: `glDrawArraysInstancedBaseInstanceEXT`, `glDrawElementsInstancedBaseInstanceEXT`, and `glDrawElementsInstancedBaseVertexBaseInstanceEXT`.
- Important correction to the shader plan: `GL_EXT_base_instance` documents draw-command functionality; it does not itself add shader built-ins such as `gl_BaseInstanceEXT`. Do not assume that enabling this extension makes Blender's `gpu_BaseInstance` shader macro valid. The shader-visible base-instance value needs a separate supported extension or a real uniform/VAO fallback.
- Khronos' desktop `GL_ARB_shader_draw_parameters` defines `gl_BaseInstanceARB`, `gl_BaseVertexARB`, and `gl_DrawIDARB`, but it is a desktop extension and cannot be emitted unconditionally in an ES 3.2 preamble.
- Texture readback investigation: `GLFrameBuffer::read()` already uses `glReadPixels`, and `GLTexture::framebuffer_get(mip)` can create/cache a framebuffer attachment for a texture mip. This gives us a plausible GLES readback fallback for ordinary 2D textures. Layered/3D/cube cases require explicit layer attachment handling and should not be treated as solved by the simple 2D route.
- The direct `glGetTextureSubImage` call occurs in both texture-view and normal readback branches. A fallback should preserve view mip/layer offsets, format/type conversion, and the existing readback dimensions.


## GLES texture-view extension implementation (2026-12-05)
- Updated `source/blender/gpu/opengl/gl_texture.cc` so texture-view creation now selects the desktop `glTextureView` entry point on desktop GL, or `glTextureViewOES` only when `GL_OES_texture_view` is advertised on GLES.
- If the GLES driver does not advertise `GL_OES_texture_view`, texture-view initialization now returns `false` instead of calling the desktop entry point and leaving an invalid GL call. This is a deliberate fail-closed behavior; it does not emulate texture views.
- Khronos' ES extension header defines `glTextureViewOES` as the OES-suffixed function for `GL_OES_texture_view`. The exact function's availability in the pinned Android Epoxy build still needs compile verification, and support on the S10+ driver still needs runtime verification.
- No APK or runtime test has been produced for this GLES branch.


## GLES 2D texture readback fallback (2026-12-05)
- Updated `GLTexture::read()` in `source/blender/gpu/opengl/gl_texture.cc` to avoid desktop-only `glGetTextureSubImage` on GLES.
- For GLES `GPU_TEXTURE_2D`, readback now attaches the requested mip level through the existing cached `framebuffer_get(mip)` helper and uses `GLFrameBuffer::read()` / `glReadPixels`. The plane is selected as depth or color from the texture format, and the channel count comes from `GPU_texture_component_len(format_)`.
- This also handles a 2D texture view by attaching the view object itself, rather than trying to read the parent with desktop-only APIs.
- This first fallback deliberately rejects non-2D GLES texture readback (3D, arrays, cube maps) with an assertion and early return rather than pretending that a single `glReadPixels` call can read layered data. Those types need a layer-aware fallback. This is an explicit first-pass limitation, not full GLES readback coverage.
- Khronos ES 3.2 specifies framebuffer texture attachment and `ReadPixels` for GLES, which are the APIs used here. <https://registry.khronos.org/OpenGL/specs/es/3.2/es_spec_3.2.pdf>
- Not compiled or device-tested yet; the next step is a real GLES build to catch API/include/signature mismatches before broadening coverage.


## Conservative GLES batch draw fallback (2026-12-05)
- Updated `GLBatch::draw()` in `source/blender/gpu/opengl/gl_batch.cc` to use GLES 3.2 core `glDrawArraysInstanced` / `glDrawElementsInstancedBaseVertex` rather than desktop base-instance entry points when running GLES.
- This first pass only permits `i_first == 0`. Nonzero base-instance draws fail explicitly with an assertion and return, because GLES base-instance affects instanced attribute fetch and shader-visible instance indexing must be preserved; dropping it would render incorrect data. The `GL_EXT_base_instance` extension may enable the attribute-fetch part, but it does not by itself solve Blender's `gpu_BaseInstance` shader macro.
- Updated `multi_draw_indirect()` so GLES uses the core single-command indirect entry point when `count == 1`; multiple commands fail explicitly until `GL_EXT_multi_draw_indirect` support or a correct CPU fallback is implemented. Desktop behavior is unchanged.
- Khronos ES 3.2 documents the instanced/base-vertex commands and the single-command indirect draw entry points. This change avoids unconditional calls to desktop-only base-instance and multi-draw APIs on GLES. https://registry.khronos.org/OpenGL/specs/es/3.2/es_spec_3.2.pdf
- This is a conservative bring-up path, not complete draw feature parity. It has not yet been compiled or run on the S10+.


## Android GLES build route enabled (2026-12-05)
- Added `BLENDER_ANDROID_GLES` option to `build_files/cmake/platform/platform_android.cmake`. Default remains OFF, preserving the existing NativeActivity/Vulkan build. When ON, Vulkan headers/library and adrenotools setup are skipped, `WITH_VULKAN_BACKEND` and `WITH_GHOST_ANDROID` are OFF, and SDL/GHOST SDL/OpenGL backend are ON.
- This selects the existing `release/android` Gradle project whose `BlenderActivity` extends SDLActivity, and uses the existing `platform_android_gradle.cmake` `gradle_assemble` target. This is the intended SDL/Gradle path, not the NativeActivity APK packager.
- Extended `build_files/android/build_apk.sh`: `BLENDER_ANDROID_GLES=1` selects a separate `-gles` build tree, passes `-DBLENDER_ANDROID_GLES=ON`, sets an install prefix inside that build tree, then invokes `gradle_assemble` and copies the result to `artifacts/blender-gles-<config>.apk`. The normal Vulkan packaging path is unchanged. Also removed the script's unconditional SDK/NDK environment unsets so CI-provided toolchain paths survive.
- Made the Vulkan Android hardware feature optional in the shared Gradle manifest so the same app shell can be installed on GLES-only devices.
- Added `.github/workflows/android-gles-test.yml` with the pinned NDK r30 beta1, Android SDK 36, Java 17, host build tools, Android prebuilt libraries, and a lite first-test APK artifact. Workflow is currently manual-dispatch only while the port is being edited, to avoid queuing a full multi-hour build for every small commit.
- Three early workflow runs were automatically queued during initial setup before switching to manual dispatch; they may fail because they captured intermediate commits. The intended final run will be triggered manually once the build setup and source changes are ready.
- Important unresolved check: verify SDL3 is found/linked in the Android dependency prefix when `WITH_GHOST_SDL` is enabled. The Gradle stage script copies all installed shared libraries, so the SDL3 shared library must be present in the install lib directory for `BlenderActivity.getLibraries()` to load it.
- The GLES build route has not yet completed a configure, compile, Gradle assembly, or device test.


## GLES shader and CI bring-up (2026-12-05)
- Added separate GLES shader preambles in `gl_shader.cc` for vertex, geometry, fragment, and compute stages. They use `#version 320 es`, highp float/int defaults, and avoid the desktop-only `GL_ARB_shader_draw_parameters` and `GL_ARB_derivative_control` directives. The vertex path defines `gpu_BaseInstance` as zero and maps `gpu_InstanceIndex` to `gl_InstanceID`, matching the current conservative draw path that rejects nonzero `i_first`.
- The fragment preamble enables `GL_OES_derivative_control` only when the existing GLES capability check reports it. Desktop shader preambles remain unchanged.
- Corrected the generated-source assembly and C++ newline escaping in a follow-up commit. Still requires compilation and runtime shader validation; this does not yet guarantee every Blender shader uses only ES 3.2 features.
- Added a Gradle-based GLES workflow using NDK `30.0.14904198-beta1`, SDK platform/build-tools 36, Java 17, and the lite feature set. The workflow is now manual-dispatch only while development continues, with a concurrency group to prevent future duplicate long builds.
- Three intermediate workflow runs were already queued before manual-only mode was committed; they are all still fetching LFS/submodules as of the latest check. They captured intermediate commits and should not be treated as validation of the final current branch.
- `build_apk.sh` now sets `CMAKE_INSTALL_PREFIX` inside the isolated GLES build tree so the Gradle install/stage target does not attempt to write into a system-wide prefix.


## Texture readback attachment synchronization correction (2026-12-05)
- Follow-up review found that `FrameBuffer::attachment_set()` only marks the FBO dirty; it does not immediately apply the attachment. The GLES readback path now calls `GLFrameBuffer::bind(false)` before `read()` so the requested mip attachment is committed before `glReadPixels` runs. This also refreshes the framebuffer's viewport/scissor state and avoids reading from a stale attachment.


## Follow-up investigation (2026-12-05)
- Early GLES CI runs 47497394280 / 47497428559 / 47497431918 all stopped at SDK setup, before CMake or source compilation. Root cause: workflow used `set -euo pipefail` with `yes | sdkmanager --licenses`; sdkmanager accepted all licenses and exited, causing `yes` to receive SIGPIPE and the pipeline to return 141. Workflow now tolerates this expected early pipe close (`|| true`); next manual run will validate the SDK/NDK install step.
- Vulkan diagnostic run 47494070546 remains in progress at the actual SDL/Turnip compile step; not yet a confirmed APK.
- Base-instance audit: `GPU_UNIFORM_BASE_INSTANCE` maps to shader name `gpu_BaseInstance`, and Blender's interface machinery can locate it, but current draw code does not automatically populate this uniform. GLES `GL_EXT_base_instance` draw entry points alone do not provide the shader builtin. The conservative `i_first != 0` rejection therefore remains intentional until both shader-visible instance index and instanced attribute offsets can be preserved. Do not replace it with a draw-only extension call that silently changes shader results.


## First GLES Gradle CI attempt started (2026-12-05)
- Fixed the SDK license acceptance pipeline issue described above. The three earlier runs failed before build setup because `yes` received SIGPIPE after `sdkmanager` successfully accepted all licenses.
- Started a clean first GLES build workflow run: **47498839309**. It is currently installing host build tools after checkout; no compile result yet. Run URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47498839309
- The workflow's push trigger is restricted to the one-shot `.github/gles-first-test-trigger` file; future code/handoff commits will not queue duplicate multi-hour builds. Manual dispatch remains available.
- A prior trigger attempt (47498806617) was cancelled when a second trigger-file commit arrived during the concurrency window. The current run has been left alone and should not be cancelled.


## Shader extension follow-up and active build (2026-12-05)
- Fragment GLES preamble now enables `GL_EXT_shader_framebuffer_fetch` only when `GLContext::framebuffer_fetch_support` reports the extension. This mirrors the existing desktop preamble's conditional behavior. A follow-up corrected the emitted newline escape; current source has a normal GLSL line break.
- The one-shot GLES CI trigger produced run **47498879100**, currently fetching Blender LFS files and Android/Linux prebuilt libraries. Earlier run 47498839309 was cancelled by the subsequent trigger-file push; current run 47498879100 is the one to monitor. Do not push the trigger file again.
- No GLES configure/compile result yet. The Vulkan diagnostic run 47494070546 was still in the build step at the last status check.


## Framebuffer-fetch note corrected (2026-12-05)
- A short-lived fragment-preamble change attempted to emit `GL_EXT_shader_framebuffer_fetch` when the capability was true. Review of `GLBackend::capabilities_init()` showed Blender explicitly resets `GLContext::framebuffer_fetch_support = false` until this feature is proven safe. Removed the unnecessary directive rather than documenting a path that cannot currently activate. GLES framebuffer fetch remains disabled for the first test.


## Build snapshot note (2026-12-05)
- GLES run 47498879100 was triggered from commit `a947f7f626f9c38d801c6aa5930c020f3de1c20d`. Subsequent branch commits only removed an unused framebuffer-fetch preamble directive (the capability is forcibly disabled) and updated the handoff. The active run therefore tests the same substantive GLES implementation, though it does not include that cleanup.


## SDL GLES context version correction (2026-12-05)
- Audited `GHOST_SystemSDL.cc` and `GHOST_WindowSDL.cc`: both already request `SDL_GL_CONTEXT_PROFILE_ES` and attempt GLES 3.2 first. However, both then fell back to 3.1 and 3.0 even though `GLBackend::capabilities_init()` asserts GLES >= 3.2. Changed Android `last_minor` from 0 to 2 in both paths. The Android SDL route now requests GLES 3.2 only, matching Blender's backend minimum instead of potentially creating an invalid lower-version context.
- These two context-loop edits landed after active CI run 47498879100 was triggered, so the current first APK build snapshot does not include them. They will be included in the next build attempt if the current run gets through configure/compile.


## SDK package name correction (2026-12-05)
- First clean GLES workflow run 47498879100 passed host-tool installation and LFS/prebuilt fetch, then failed during SDK package installation because the workflow requested `ndk;30.0.14904198-beta1`. The package's SDK path is `ndk;30.0.14904198` (the beta suffix is not part of the SDK package directory/version string). Corrected both `ANDROID_NDK_VERSION` and the `sdkmanager` package argument to `30.0.14904198`. This is still the intended NDK r30 beta1 compiler release, not a change to another NDK revision.


## Second GLES CI attempt (2026-12-05)
- After correcting the SDK NDK package path, the next workflow run started successfully: **47499423828**, source commit `1e143c3ffa154cf461d4ff25405fba4c28880532`. It is currently checking out Blender source. This snapshot includes the GLES 3.2-only SDL context request correction in both `GHOST_SystemSDL.cc` and `GHOST_WindowSDL.cc`.
- Previous run 47498879100 is a completed setup failure, not a code compile failure: `sdkmanager` could not find the incorrectly suffixed NDK package name.


## First GLES compile failure and targeted source fix (2026-12-05)
- Run **47499423828** completed with failure during the preliminary host-tools build, before Android cross-compilation, GLES backend compilation, or Gradle packaging. The failing target was `source/blender/blenlib/CMakeFiles/bf_blenlib.dir/intern/kdtree.cc.o`.
- Clang 18 diagnosed line 134: `use 'template' keyword to treat 'allocate_array' as a dependent template name` at `this->allocator->allocate_array<Node>(batch_size)`. This is a standard C++ dependent-name disambiguation issue in the nested/template context, not a GLES API or driver error.
- Applied the minimal source fix on `android-gles-first-test`: `this->allocator->template allocate_array<Node>(batch_size)`.
- Fix commit: `8ca6322b3c7043023b8ba638fd825ed834016918`.
- Next action: launch a fresh GLES workflow against this branch head. If host tools pass this point, continue through configure and Android build; record the next distinct failure rather than assuming the port is validated.
- The first Vulkan diagnostic build **47494070546** completed successfully on commit `ee0bef22da0df5f46758f87ac5657a8418ebe449`; uploaded artifact `blender-lite-turnip-vkdiag`, artifact ID `15924421416`, size 315,444,177 bytes. Build success confirms APK packaging/upload, not device runtime behavior.


## Retry after host-tools template fix (2026-12-05)
- Triggered a fresh GLES run after commit `8ca6322b3c7043023b8ba638fd825ed834016918` fixed the dependent-template syntax error. Run **47500568072**, source commit `ef5fe1b3c6257f86e01aa29935bd1a2396103779`, URL: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47500568072
- Latest status at handoff update: `in_progress`. Await its result before making further GLES source changes.
- Vulkan run 47494070546 produced a downloadable APK artifact. Extracted `blender-lite-turnip.apk` from artifact ZIP to `blender-lite-turnip-vkdiag.apk` (304 MB). It is a valid Android package according to the host `file` utility. This confirms packaging only; it has not been installed or run on the user's S10+.
