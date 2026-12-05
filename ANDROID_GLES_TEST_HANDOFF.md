# Blender Android — GLES first-test handoff

Updated: 2026-12-05 UTC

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
- Latest source commit: `2272fc8de2af2da9038d369f2d84c0d205170cb7`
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

## Verification so far
- The fork is writable and the branch was created successfully.
- The source commit was created and the GitHub diff was fetched and reviewed.
- The patch changes only the three files listed above.
- The CMake option is opt-in, so default Android builds do not change.
- No source compilation, CMake configure, APK packaging, installation, or phone test has been run.
- No APK artifact exists yet.

## Important remaining blockers
- Blender's OpenGL backend currently has desktop-only checks: it expects desktop GL 4.3+, desktop ARB extensions, and queries such as `GL_MAX_VARYING_FLOATS`. GLES 3.2 reports version 3.2 and does not expose every desktop enum/extension. Enabling context creation alone will not make Blender's renderer GLES-ready.
- The next source pass must add an API-aware GLES branch to `GLBackend::platform_init()` and `capabilities_init()`, with conservative capability flags and startup logging. Do not simply bypass unsupported-feature checks or advertise unsupported features.
- The GL state manager and default framebuffer assumptions also need a GLES-safe audit before expecting a stable viewport.
- The first target should be an experimental launch/Workbench smoke test; EEVEE and broad shader/readback compatibility are later work.

## Build environment status
- The repository tree at the base commit contains no `.github/workflows/` Actions workflows.
- The repository documents a cross-build requiring Android SDK/NDK, host build tools, Android ARM64 dependency trees, and Gradle packaging.
- The current assistant runtime has no local Blender checkout, Android SDK/NDK, adb, or populated Android dependency checkout. GitHub file/commit access alone cannot compile Blender.
- Do not invent a build runner or label a source commit as a test build. A real Android-capable build environment must be provisioned before APK creation.

## Next actions
1. Continue the GLES API-aware backend work in `gl_backend.cc` and related capability initialization, then audit `gl_state.cc` for ES-invalid state calls.
2. Check the exact pinned SDL3 headers/source for ES profile attribute support and validate the new context code against that version.
3. Find/provision an Android NDK/SDK-capable build runner with the required `lib/android_arm64` dependencies; then configure the SDL Gradle APK route with `-DWITH_OPENGL_BACKEND=ON`.
4. Build and inspect the APK, then test on the S10+ and record the first runtime logs.
