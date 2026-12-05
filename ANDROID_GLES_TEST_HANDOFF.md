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
- Latest source commit: `2373cd524a7b6efcca79481a64c158b4fc40ae0d`
- Source commit message: `Android: add opt-in SDL OpenGL ES context path`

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
- The changes currently touch four source files listed above.
- The CMake option is opt-in, so default Android builds do not change.
- No source compilation, CMake configure, APK packaging, installation, or phone test has been run.
- No APK artifact exists yet.
- The GLES backend changes are source-level experimental edits only; their compatibility with the exact Android GLES driver is unverified.

## Important remaining blockers
- The backend now has a preliminary API-aware GLES 3.2 branch, but it has not been compiled or device-tested. It deliberately does not claim full GLES compatibility.
- `gl_state.cc` still contains desktop-oriented state calls such as `glClipControl`, desktop multisample/cube-map state, and other enum/feature assumptions that need an ES-safe audit.
- The GL default-framebuffer assumptions (`GL_FRONT_LEFT` / `GL_BACK_LEFT`, stereo queries) also need an ES-safe audit before expecting a stable viewport.
- Shader generation still hardcodes GLSL 4.30 and desktop-only extensions; the GLES shader preamble and required built-ins remain a major blocker. Do not expect Workbench to render until this is addressed.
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
2. Audit and adapt the shader preamble for GLES 3.2; shader compatibility remains the largest blocker.
3. Verify the exact SDL3 version bundled/used by this source and confirm the ES profile attribute constants against its headers.
4. Provision a Linux build runner with the official host/Android dependency trees, NDK r30 beta1, SDK/build tools, CMake 3.26+, Ninja, and Java. Do not use the NativeActivity package script as a substitute for the SDL Gradle route.
5. Recover the exact SDL Gradle configure invocation, configure with `-DWITH_OPENGL_BACKEND=ON`, build/package the APK, inspect it, then test on the S10+ and record the first runtime logs.
