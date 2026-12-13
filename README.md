# CubeCut

One-click trigger effect presets for Geometry Dash creators — a Geode mod by Sharlai.

**Status:** v0.3.0. The CubeCut editor button opens the Glitch preset panel (Soft / Drop / VHS / Cyberpunk / Chaos plus a saved Custom preset, strength / duration / shake / RGB sliders) with a live animated mini preview at the top showing the current preset/sliders. Apply places a native Glitch + Chromatic Glitch + Shake chain at the camera center with shader-off triggers, a free marker Group ID, and editor-undo registration; "Remove" deletes the chain. The editor button is draggable (position is saved between sessions). "Import" loads an effect from a `.cubecut` file, and "Copy" copies the values of a selected Glitch / Chromatic Glitch / Shake trigger into a persistent Custom preset. v0.3.0 also fixes the v0.2.1 layout bug where the preview strip overlapped the panel title.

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

## Drag the button

The CubeCut button in the editor can be dragged to any position: press it and move your finger more than ~10px, and the button follows. Release to drop it — the position is saved and restored the next time the editor opens. A quick tap (no drag) still opens the panel. The button stays draggable during playtest too; touches that start on the button are consumed by it (as before, tapping it opens the panel), touches elsewhere work normally.

## Import an effect from a file (.cubecut)

Geode 6.1.0 has no file-picker API, so the import reads a fixed path. To import an effect:

1. Save the effect file on the phone as:
   `/storage/emulated/0/Download/cubecut-effect.cubecut`
   (fallback filename in the same folder: `cubecut-effect.json`)
2. Open any level in the editor, tap the CubeCut button, press **Import**.
3. Check the preview, then press **Apply** — the chain is placed exactly like a built-in preset.

The file is small JSON:

```json
{
  "effect": "glitch",
  "name": "Cyberpunk (example)",
  "strength": 1.2,
  "duration": 0.6,
  "shake": 0.25,
  "rgb": 10,
  "lineStrength": 0.4
}
```

- `effect` must be `"glitch"` (the only effect type in v0.3.0).
- All numbers are optional; missing values fall back to the Drop preset (strength 1.0, duration 0.45, shake 0.35, RGB 4, lineStrength 0.3).
- Ranges are clamped: strength 0–2, duration 0.1–2.0 s, shake 0–1, RGB 0–20, lineStrength 0–1.
- `name` is optional and is shown in the confirmation popup.

An example file is included next to this project as `cubecut-import-example.cubecut` — rename it to `cubecut-effect.cubecut` and copy it into Downloads to try the import.

## Copy a trigger's values (pipette)

In any level (including someone else's), select a **Glitch**, **Chromatic Glitch** or **Shake** trigger in the editor, open the CubeCut panel and press **Copy**. The mod reads the trigger's values from the selected object and loads them into the sliders and preview, and saves them as a persistent **Custom** preset. Press **Apply** to place the copied effect in your own level, or press the **Custom** preset button later to load the saved values again. Only the three glitch triggers are copied in v0.3.0 — other trigger types are ignored, and if nothing suitable is selected the panel explains what to select.

## Roadmap

1. v0.1.0 — skeleton: editor button + popup (this build)
2. v0.2.0 — Glitch preset: one-click Glitch + Chromatic Glitch + Shake chain with automatic Group IDs and effect switch-off (this build)
3. v0.2.1 — panel layout fix + live mini preview
4. v0.3.0 — draggable button, .cubecut effect import, copy trigger values into a Custom preset (this build)
5. Camera zoom, beat pulse, object movement presets
6. Timeline with BPM sync and custom presets
7. Geode Index publication

## Resources

- Geode SDK documentation: https://docs.geode-sdk.org
- Geode mod template: https://github.com/geode-sdk/template-mods
