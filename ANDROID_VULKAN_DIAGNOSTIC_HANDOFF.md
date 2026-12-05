# Android Vulkan / Turnip Diagnostic Handoff

## Goal
Produce a Galaxy S10+ (SM-G975U, Adreno 640) Blender 5.3 Turnip/Vulkan diagnostic APK. The user cannot build or inspect it locally; GitHub Actions is the build/test delivery route. Keep user-facing updates short and avoid large tool dumps.

## Successful initial APK build
- Workflow run: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47494070546
- Artifact: `blender-lite-turnip-vkdiag` (artifact ID `15924421416`)
- Commit: `ee0bef22da0df5f46758f87ac5657a8418ebe449`
- Build and artifact upload succeeded. This does NOT mean the APK ran successfully on-device.
- APK was downloaded and inspected at `/mnt/data/blender-lite-turnip-vkdiag.apk` in the assistant runtime.

## Device crash report (2026-12-05)
Claude reviewed the user's bugreport for build `60df2e70`:
- App aborts during `System.loadLibrary("SDL3")`.
- Logcat reports failure registering methods for `org/libsdl/app/SDLActivity`, then `ClassNotFoundException` because that class is absent from base.apk.
- No `blender-vkdiag` diagnostic lines appear. Vulkan diagnostic code has not run; no conclusion about Turnip/Vulkan driver crash can yet be drawn.

## Independent APK inspection (confirmed)
- APK contains `lib/arm64-v8a/libSDL3.so`.
- `readelf -d libblender.so` confirms direct `NEEDED` dependency: `libSDL3.so`.
- APK's `classes.dex` contains BlenderActivity classes but no `org/libsdl/app/SDLActivity`.
- This is not an R8/ProGuard shrinker issue: custom package path uses aapt2/d8 directly, and does not enable minification.
- Root `CMakeLists.txt` states SDL is the only supported Android GHOST backend and unconditionally sets `WITH_GHOST_SDL ON` for Android.
- However custom `build_files/android/apk/package.sh` compiles only `build_files/android/apk/app/src/main/java/org/blender/blender/BlenderActivity.java`. It omits the SDL Java sources under `release/android/app/src/main/java/org/libsdl/app/`.
- Custom manifest/activity uses a separate NativeActivity-based launcher. This packaging/backend mismatch explains why SDL3's JNI_OnLoad cannot find its Java support class.

## Fix committed; awaiting rebuild
- Commit: `732c8e214f7430d6ac6d4cceb6a83008fa7a7aa0`
- File changed: `build_files/android/apk/package.sh`
- Packaging now compiles all Java files in `release/android/app/src/main/java/org/libsdl/app/` alongside custom BlenderActivity.java before running d8. It fails explicitly if SDL Java sources are missing.
- Purpose: ensure SDL3 JNI_OnLoad can resolve `org.libsdl.app.SDLActivity` and register its native methods.
- This is a minimal diagnostic packaging fix. It does not yet prove that the NativeActivity launcher is a fully correct lifecycle host for SDL; after this gets past JNI_OnLoad, inspect the next startup logs carefully. If SDL lifecycle/window initialization fails later, reconcile the app activity with the SDL backend (likely port the runtime extraction/intent/IME behavior onto SDLActivity or build against the intended native backend).
- Workflow `.github/workflows/android-vulkan-diagnostic.yml` triggers on changes under `build_files/android/**`; check the run associated with the commit above.
- After build success, verify the new APK's DEX includes `org/libsdl/app/SDLActivity` before giving it to the user. Then ask user to install and capture a fresh bugreport/logcat.
- Do not claim Vulkan diagnostic ran until log contains `starting Vulkan dispatch diagnostic` / `blender-vkdiag` markers.

## Diagnostic code
Patch supplied by Claude is in `source/blender/gpu/vulkan/vk_device.cc`. It logs 16 candidate Volk function pointers, null count, command pool function/creation/allocation checks, and safe `process_vm_readv` inspection. It is intended to locate a null Vulkan dispatch pointer once Blender reaches Vulkan initialization.

## User/device constraints
- Android-only; Galaxy S10+; no PC available.
- User wants assistant to handle build engineering and provide installable APK links via GitHub Actions artifact page.
- Keep responses informal, brief, and nontechnical. Put details here rather than chat. Avoid huge tool outputs because the Android ChatGPT app has crashed during large tool messages.
