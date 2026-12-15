# CubeCut

One-click trigger effect presets for Geometry Dash creators — a Geode mod by Sharlai.

**Status:** v0.4.1. The CubeCut editor button opens a compact tabbed panel (Glitch / Camera / File tabs on the right, square live preview on the left, always visible). The **Glitch** tab has the presets Soft / Drop / VHS / Cyberpunk / Chaos plus a saved Custom preset, strength / duration / shake / RGB sliders; Apply places a native Glitch + Chromatic Glitch + Shake chain at the camera center with shader-off triggers, a free marker Group ID, and editor-undo registration; "Remove" deletes the last chain. The **Camera** tab adds the first camera preset — Zoom (Smooth / Sharp / Pulse / ZoomOut) with zoom / duration / return sliders; Apply places a Zoom trigger chain that zooms in and resets to 1.0x, with the same Group ID / undo handling. The **File** tab lists every `.cubecut` / `.json` file in Downloads — tap one to load it — plus the fixed-path Import fallback and Copy. "Copy" copies the values of a selected Glitch / Chromatic Glitch / Shake trigger into a persistent Custom preset. The editor button is draggable (position is saved between sessions).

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

Geode 6.1.0 has no file-picker API, so CubeCut has its own in-mod file browser on the **File** tab:

1. Save one or more effect files on the phone in:
   `/storage/emulated/0/Download/` (any name, ending in `.cubecut` or `.json`)
2. Open any level in the editor, tap the CubeCut button, go to the **File** tab — the list shows every effect file in Downloads (first 5, sorted by name). Tap one to load it.
3. The panel switches to the Glitch tab: check the preview, then press **Apply** — the chain is placed exactly like a built-in preset.

Fallback: if the folder scan finds nothing, the **Import** button on the File tab reads the old fixed path `/storage/emulated/0/Download/cubecut-effect.cubecut` (fallback filename in the same folder: `cubecut-effect.json`).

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

## Camera zoom preset

The **Camera** tab places a Zoom trigger chain at the camera center:

- Presets: **Smooth** (1.25x, 0.8 s in, 0.8 s back), **Sharp** (1.6x, 0.25 s in, 0.6 s back), **Pulse** (1.35x, 0.45 s / 0.45 s — in and out on the beat), **ZoomOut** (0.7x, 0.6 s in, 0.8 s back).
- Sliders: zoom 0.5–2.0x, duration 0.1–1.5 s (time to reach the target zoom), return 0.1–1.5 s (time back to 1.0x).
- The chain is two Zoom triggers: one zooms to the target, the second (placed `duration + 0.5 s` later at 1x speed, so the zoom holds half a second at its peak) resets to 1.0x. Same free Group ID and undo handling as the glitch chain; **Remove** deletes whichever chain (glitch or camera) was placed last.
- The square preview shows the zoom as a white frame (the visible area) cycling in → hold → back, with the current zoom factor label.

**Verification status (important):** the Zoom trigger property keys are verified (gd-info-explorer: `CameraZoomTrigger` — time key 10, zoom key 371, easing keys 30/85 inherited from Trigger; we set only 10 and 371). The Zoom trigger **object ID 1913 is not yet confirmed** — it comes from the dashcode object-ID table (whose other entries, e.g. checkpoint 2063, rotate 1346, alpha 1007, are known correct) and fits the 2.2 ID range (1912 = Reverse, 1913 = Zoom). **Play-test the Camera tab first on a copy of a level**: if Apply places a wrong object (or nothing), the ID is wrong and the fix is a one-line change to `kZoomTriggerID` in `src/main.cpp`.

## Copy a trigger's values (pipette)

In any level (including someone else's), select a **Glitch**, **Chromatic Glitch** or **Shake** trigger in the editor, open the CubeCut panel, go to the **File** tab and press **Copy**. The mod reads the trigger's values from the selected object and loads them into the sliders and preview, and saves them as a persistent **Custom** preset. Press **Apply** (Glitch tab) to place the copied effect in your own level, or press the **Custom** preset button later to load the saved values again. Only the three glitch triggers are copied in v0.4.0 — other trigger types are ignored, and if nothing suitable is selected the panel explains what to select.

## Roadmap

1. v0.1.0 — skeleton: editor button + popup (this build)
2. v0.2.0 — Glitch preset: one-click Glitch + Chromatic Glitch + Shake chain with automatic Group IDs and effect switch-off (this build)
3. v0.2.1 — panel layout fix + live mini preview
4. v0.3.0 — draggable button, .cubecut effect import, copy trigger values into a Custom preset (this build)
5. v0.4.0 — tabbed panel (Glitch / Camera / File), square live preview, Camera zoom preset, in-mod file browser (this build)
6. v0.4.1 — tabbed panel layout fix (tabs staggered between rows, short slider labels, sliders moved right) + dark neon redesign (this build)
6. Beat pulse, object movement presets
7. Timeline with BPM sync and custom presets
8. Geode Index publication

## Resources

- Geode SDK documentation: https://docs.geode-sdk.org
- Geode mod template: https://github.com/geode-sdk/template-mods
