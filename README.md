# CubeCut

One-click trigger effect presets for Geometry Dash creators — a Geode mod by Sharlai.

**Status:** v0.2.1. The CubeCut editor button opens the Glitch preset panel (Soft / Drop / VHS / Cyberpunk / Chaos, strength / duration / shake / RGB sliders) with a live animated mini preview at the top showing the current preset/sliders. Apply places a native Glitch + Chromatic Glitch + Shake chain at the camera center with shader-off triggers, a free marker Group ID, and editor-undo registration; "Remove last" deletes the chain. v0.2.1 also fixes the v0.2.0 layout bug where the values row overlapped the RGB slider.

**Target:** Geometry Dash 2.2091, Geode 6.1.0, Android64 (arm64-v8a). Tested device: Samsung Galaxy A16 (SM-A165F).

## Build

### Option A: GitHub Actions (recommended)

Push this repository to GitHub. The included workflow (`.github/workflows/build.yml`) builds the Android64 `.geode` package with the official `geode-sdk/build-geode-mod` action. Download the `CubeCut-Android64` artifact from the workflow run — it contains `sharlai.cubecut.geode`.

### Option B: Local build

Requirements: Geode CLI, Geode SDK 6.1.0, Android NDK, CMake, Ninja.

```bash
# Install Android Geode binaries
geode sdk install-binaries -p android64

# Point CMake at the SDK and NDK
export GEODE_SDK=/path/to/geode-sdk
export ANDROID_NDK_ROOT=/path/to/android-ndk

# Build for Android64
geode build -p android64
```

The built package is in `build-android64/sharlai.cubecut.geode`.

## Install on the phone (manual test build)

1. Copy `sharlai.cubecut.geode` to the phone into:
   `/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/`
2. Restart Geometry Dash through the Geode launcher.
3. Open Geode's Installed tab and make sure **CubeCut** is enabled.
4. Open any level in the editor (use a copy of a level for testing).
5. Look for the **CubeCut** button near the top center of the editor and tap it — the Glitch preset panel should appear. Pick a preset, press **Apply**, then playtest: the glitch should switch on at the placed triggers and cleanly off again. The off triggers are placed assuming normal (1x) speed, about 311 units/second.

If the game crashes, grab the log from Geode Launcher → Settings → View Geode logs / View crash dumps and send it to the developer.

## Roadmap

1. v0.1.0 — skeleton: editor button + popup (this build)
2. v0.2.0 — Glitch preset: one-click Glitch + Chromatic Glitch + Shake chain with automatic Group IDs and effect switch-off (this build)
3. Camera zoom, beat pulse, object movement presets
4. Timeline with BPM sync and custom presets
5. Geode Index publication

## Resources

- Geode SDK documentation: https://docs.geode-sdk.org
- Geode mod template: https://github.com/geode-sdk/template-mods
