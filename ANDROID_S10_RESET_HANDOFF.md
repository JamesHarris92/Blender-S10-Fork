# S10+ Blender Android — Reset / Recovery Handoff

Updated: 2026-12-05

## User impact and working agreement

The user has lost many hours following our build investigation. This was avoidable. The assistant failed to keep the project strategy clear, made unsupported claims about the source base, and introduced a custom Android packaging/build path that caused a diagnostic APK to crash before reaching the Vulkan code. Treat this as an engineering/process failure, not user error.

The user explicitly authorizes discarding experimental work and restarting cleanly if that is the right technical choice. Do not preserve work merely because time was spent on it. Keep explanations short and nontechnical; avoid flooding the Android ChatGPT app with tool output. Keep a detailed handoff here and update it after meaningful changes.

## Correct source baseline — verified

Repository: https://github.com/JamesHarris92/Blender-S10-Fork

The correct baseline branch in the user's fork is **`android`**. It is based on the Wide Support project, not a generic Blender checkout.

Verified against the published December 1 Wide Support source tag:
- Upstream repo: https://github.com/simfeo/blender
- Tag: `v5.3.0-android.20261130`
- The following file blobs on our fork's `android` branch exactly match that tag:
  - `source/blender/blenkernel/BKE_blender_version.h`
  - `build_files/android/build_apk.sh`
  - `build_files/cmake/platform/platform_android.cmake`
  - `source/blender/windowmanager/intern/wm_event_system.cc`
- Blob SHA values matched exactly for all four files.
- GitHub compare within our fork confirms:
  - `android-gles-first-test` is 68 commits ahead of `android`, 0 behind.
  - `android-vulkan-diagnostic` is 16 commits ahead of `android`, 0 behind.
  - Therefore both experimental branches descend directly from the correct Wide Support baseline. The prior statement that we had started from a generic/wrong Blender source tree was inaccurate. The base was right; our custom experimental changes and build/package approach were the problem.

Official release notes:
- December 1 update: https://blenderandroid.github.io/updates/2026-12-01-main-v5-3-0-android-20261130/
- Wide Support describes the Dec 1 update as a Mali Grease Pencil/dual-source blending hotfix on top of the Nov 29 stable Android release. The Dec 1 source tag is `v5.3.0-android.20261130`.

## What went wrong

The first Vulkan diagnostic APK was built and uploaded, but it was not ready for device testing. The user's crash report and APK inspection showed:
- The APK included `libSDL3.so`.
- SDL native startup attempted to load/register `org.libsdl.app.SDLActivity`.
- The APK's DEX did not contain that Java class.
- The custom package used a NativeActivity-style app entry while the Blender build linked SDL. The SDL Java side was omitted.
- The app aborted during SDL startup; no Vulkan diagnostic marker appeared. Vulkan initialization was never reached.

This means that crash was caused by our build/package integration mismatch, not evidence that Turnip or the S10+'s Adreno 640 Vulkan driver caused the crash. Do not tell the user the Vulkan driver itself was diagnosed. The SDL packaging fix was committed on the experimental Vulkan branch and a rebuild was started, but that branch should no longer be treated as the project foundation.

The GLES experiment also created a custom CMake/build route and accumulated backend compatibility edits. It had not produced a tested APK. Do not carry these changes forward wholesale. Review individual patches only if they solve a demonstrated issue on the correct baseline.

## Current builds — cancellation not confirmed

At the last check, both GitHub Actions jobs were still `in_progress`:
- GLES run 47500568072: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47500568072
- Vulkan run 47502073191: https://github.com/JamesHarris92/Blender-S10-Fork/actions/runs/47502073191

Both runs are now confirmed **completed / cancelled** on GitHub. They are no longer consuming build time. The available GitHub connector tools in this session did not expose a cancel-workflow-run action, so the user likely cancelled them through the run pages. Do not restart either experimental workflow. No replacement build has been started.

## Reset plan

1. Use `android` as the sole clean working baseline. Do not continue development on `android-gles-first-test` or `android-vulkan-diagnostic`.
2. Confirm the exact upstream tag/revision and branch ancestry before editing. Keep a record of source refs and commit SHAs.
3. Read the Wide Support build instructions and existing Android workflow/build scripts first. Preserve their SDL Android activity, Gradle packaging, dependency setup, signing, and app manifest as designed.
4. Build the existing Wide Support app unchanged first, using its own documented build route. Confirm APK contents and startup packaging before introducing any S10+-specific diagnostic patch.
5. Test the untouched Wide Support APK on the S10+ if possible before making driver changes. This establishes whether the baseline itself starts on the device.
6. Only then add a small, isolated diagnostic patch to the correct Vulkan/Turnip path. Do not invent a parallel NativeActivity packaging setup.
7. Every diagnostic APK must pass static package checks before being handed to the user: correct SDL Java classes/DEX, expected native libraries, manifest/activity consistency, ABI, and APK signature. Do not ask the user to install an APK that fails these checks.
8. If the baseline fails on the phone, gather the startup log first and change only what the evidence points to.
9. Keep GLES as a separate later investigation. The Dec 1 Wide Support release is Vulkan-only; do not assume an OpenGL ES fallback exists. Any GLES path would be a separate porting project, not a quick driver toggle.

## Important user/device context

- Device: Samsung Galaxy S10+ (SM-G975U / beyond2qltesq), Adreno 640.
- Android version reported in device logs: Android 12 / API 31.
- User is Android-only, has no PC available, and cannot run local build commands.
- GitHub Actions is the build environment.
- User wants us to handle the technical work and only ask them to install/test when the APK has passed static checks.
- The user values initiative but expects honest status, no invented success, and a handoff that records what actually happened.

## Links

- User fork clean baseline: https://github.com/JamesHarris92/Blender-S10-Fork/tree/android
- Wide Support source: https://github.com/simfeo/blender
- December 1 Wide Support release notes: https://blenderandroid.github.io/updates/2026-12-01-main-v5-3-0-android-20261130/
- GLES experimental handoff (historical only): https://github.com/JamesHarris92/Blender-S10-Fork/blob/android-gles-first-test/ANDROID_GLES_TEST_HANDOFF.md
- Vulkan experimental handoff (historical only): https://github.com/JamesHarris92/Blender-S10-Fork/blob/android-vulkan-diagnostic/ANDROID_VULKAN_DIAGNOSTIC_HANDOFF.md

