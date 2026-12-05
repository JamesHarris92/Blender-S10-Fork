# Android GLES Port — December 1 Baseline Handoff

Updated: 2026-12-05

## Goal
Create a separate OpenGL ES (GLES) build of Blender Android for the Samsung Galaxy S10+ (SM-G975U / beyond2qltesq, Adreno 640, Android 12/API 31), using the December 1, 2026 Wide Support release as the source baseline.

The user is Android-only, has no PC, and cannot compile or test locally. Builds and static validation must be handled through the repository's hosted CI. Keep user updates concise and avoid large tool dumps.

## Repository and branch
- Repository: `JamesHarris92/Blender-S10-Fork`
- New working branch: `android-gles-dec1-port`
- Branch created directly from the verified `android` branch.
- Upstream release tag: `simfeo/blender:v5.3.0-android.20261130`
- Upstream tag commit: `ee5957e36dc9330f84fa0b8569748f98b05233d9`
- The `android` branch was previously verified against this tag for key Android build/source files. Do not use the old `android-gles-first-test` branch as the base.

## Important prior failure to avoid
A previous custom APK packaged `libSDL3.so` but omitted `org.libsdl.app.SDLActivity` from DEX, causing SDL startup to abort before Vulkan initialized. This was a packaging mismatch, not evidence of GPU driver incompatibility. Preserve the December 1 app entry point, activity implementation, manifest, packaging and dependency handling. Do not invent a NativeActivity/SDL hybrid.

## Initial source inspection (December 5)
Inspected on the new branch:
- `build_files/android/build_apk.sh`
- `build_files/android/apk/package.sh`
- `build_files/android/env.sh`
- `build_files/android/android_features_common.cmake`
- `build_files/android/android_features_lite.cmake`
- `build_files/android/android_features_full.cmake`
- `build_files/cmake/platform/platform_android.cmake`
- `source/blender/gpu/CMakeLists.txt`
- `source/blender/windowmanager/CMakeLists.txt`
- `build_files/android/BUILDING.md`

Findings:
1. December 1 Android build is currently Vulkan-oriented. `platform_android.cmake` searches for newer Vulkan headers, sets `VULKAN_INCLUDE_DIRS`, calls `find_library(VULKAN_LIBRARY vulkan REQUIRED)`, and sets `VULKAN_FOUND ON`.
2. GPU CMake has separate backend source selection:
   - `WITH_OPENGL_BACKEND` adds `${OPENGL_SRC}` and epoxy.
   - `WITH_VULKAN_BACKEND` adds Vulkan sources, VMA, volk and Vulkan dependencies.
   Thus GLES work likely needs both a working OpenGL backend and an Android EGL/GLES context implementation in GHOST; enabling the GPU OpenGL backend alone is not enough.
3. `android_features_common.cmake` currently forces `WITH_SDL OFF`. Do not assume SDL is the activity route in this baseline; inspect the actual Android GHOST/activity source before changing it.
4. `build_apk.sh` calls the original `apk/package.sh`. Preserve that route and all of its packaging checks.
5. Existing `BUILDING.md` explicitly describes Vulkan headers as a required build prerequisite. A GLES branch should not require Vulkan headers/library once the GLES configuration is correctly separated.

## Work completed
- Created branch `android-gles-dec1-port` from `android`.
- No source/build changes have been made yet. This is intentional until the backend/context architecture is understood.

## Next steps
1. Inspect root CMake Android settings, GHOST Android window/context sources, Android Java/Kotlin activity/manifest and EGL/GLES dependencies in the Dec 1 source.
2. Determine whether Blender 5.3 already has a usable Android EGL/GLES GHOST context or whether one must be implemented. Do not confuse generic OpenGL GPU backend support with EGL surface/context creation.
3. Map CMake options and dependencies needed for GLES. Ensure Vulkan is optional/disabled only for this branch, not removed from the Vulkan baseline.
4. Add a separate GLES feature/configuration and isolated platform CMake changes; preserve the original APK package script and activity.
5. Add/adjust CI only after the build route is understood. Build first, then statically validate APK manifest/activity, DEX, ABI, native library dependencies, and signature before asking user to install.
6. Update this handoff after every meaningful code/config/build change, recording exact commit SHAs, run IDs, failures and results.

## User expectations
- User authorized proceeding with the GLES project from the Dec 1 base.
- Do not ask them to do technical work on-device until a statically validated APK exists.
- Do not claim GLES will work on the S10+ until the user tests it.
- Keep the Vulkan and old GLES experiments archived; this branch is the only GLES work branch.

## Additional GHOST/EGL findings (December 5)
Further inspection confirms the native Android platform is not an SDL app:
- Android manifest declares `org.blender.blender.BlenderActivity`, extending NativeActivity and loading native library `blender`.
- `intern/ghost/CMakeLists.txt` compiles `GHOST_AndroidMain.cc`, `GHOST_SystemAndroid.cc`, and `GHOST_WindowAndroid.cc` when `WITH_GHOST_ANDROID AND ANDROID`; it links Android/log and NDK native_app_glue.
- `GHOST_WindowAndroid.cc` includes/constructs `GHOST_ContextVK` only when `WITH_VULKAN_BACKEND`; without Vulkan it currently returns no drawing context.
- `GHOST_SystemAndroid.cc` includes `GHOST_ContextVK.hh` unconditionally and creates Vulkan-only offscreen contexts.
- Existing `GHOST_ContextEGL.hh/.cc` implementation is present in the source and uses epoxy EGL/GL. This is a potential reusable implementation, but it is not yet proven to be suitable for Android's ANativeWindow or GLES profile.
- `intern/ghost/CMakeLists.txt` adds `GHOST_ContextEGL.cc` only in other platform branches (not Android). It must be added conditionally for the Android GLES configuration, with EGL/GLES system libraries and correct epoxy linkage.
- `source/blender/gpu/CMakeLists.txt` already has independent OpenGL and Vulkan backend source blocks. The OpenGL backend block links epoxy; however this alone does not create the Android EGL context/surface.
- The existing Android manifest's Vulkan feature declaration is optional (`required=false`); it does not prevent GLES builds.
- `android_features_common.cmake` forces `WITH_SDL OFF`; preserve that and the NativeActivity implementation. The earlier SDL crash belongs to the discarded custom build route and is not a reason to add SDL here.

Current assessment: likely path is to add a dedicated Android GLES configuration that enables `WITH_OPENGL_BACKEND`, disables Vulkan for that flavour, provides EGL/GLES libraries/headers through the Android NDK, and adds an Android-specific EGL context path using the existing `GHOST_ContextEGL` where compatible. Before editing, inspect the exact EGL context initialization/config selection and how GHOST requests drawing-context types. Also audit all unconditional Vulkan references in Android sources and CMake so a no-Vulkan configuration can compile cleanly.
