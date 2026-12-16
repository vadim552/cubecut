# CubeCut

One-click trigger effect presets for Geometry Dash creators — a Geode mod by Sharlai.

**Status:** v0.6.0. The CubeCut editor button opens a compact tabbed panel (Glitch / Camera / File / Spawn tabs on the right, square live preview on the left, always visible). The **Glitch** tab has the presets Soft / Drop / VHS / Cyberpunk / Chaos plus a saved Custom preset, strength / duration / shake / RGB sliders; Apply places a native Glitch + Chromatic Glitch + Shake chain at the camera center with shader-off triggers, a free marker Group ID, and editor-undo registration; "Remove" deletes the last chain. The **Camera** tab has three modes — Zoom, Rotate and Offset — each with its own presets, sliders and preview animation; Apply places a trigger chain that runs the effect and resets it afterwards, with the same Group ID / undo handling. The **Spawn** tab places a single Spawn trigger for a chosen group and delay. The **File** tab lists every `.cubecut` / `.json` file in Downloads — tap a glitch file to load it into the sliders, tap a **scene** file to place a whole timed trigger sequence at the camera center (after a confirmation popup) — plus the fixed-path Import fallback and Copy. "Copy" copies the values of a selected Glitch / Chromatic Glitch / Shake trigger into a persistent Custom preset. The editor button is draggable (position is saved between sessions).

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

- `effect` must be `"glitch"` (the only single-effect type) or `"scene"` (see below).
- All numbers are optional; missing values fall back to the Drop preset (strength 1.0, duration 0.45, shake 0.35, RGB 4, lineStrength 0.3).
- Ranges are clamped: strength 0–2, duration 0.1–2.0 s, shake 0–1, RGB 0–20, lineStrength 0–1.
- `name` is optional and is shown in the confirmation popup.

An example file is included next to this project as `cubecut-import-example.cubecut` — rename it to `cubecut-effect.cubecut` and copy it into Downloads to try the import.

## Scenes — a whole effect sequence from one file (v0.6.0)

A scene file is a `.cubecut` / `.json` file with `"effect": "scene"` and a `"steps"` array. Tap it on the **File** tab (or use the fixed-path Import with a scene file named `cubecut-effect.cubecut`), confirm the popup, and CubeCut places the **entire trigger sequence** at the camera center — one step after another, timed in seconds from the scene start. All scene triggers share one fresh free marker Group ID, so **Remove** deletes the whole scene at once, and the placement is registered in editor undo like every other chain.

```json
{
  "effect": "scene",
  "name": "Chase Drop",
  "steps": [
    {"at": 0.0, "type": "zoom",   "zoom": 1.4, "duration": 0.5},
    {"at": 0.0, "type": "rotate", "degrees": 15, "duration": 0.5},
    {"at": 0.5, "type": "glitch", "strength": 1.2, "duration": 0.4, "shake": 0.3, "rgb": 8},
    {"at": 0.5, "type": "move",   "group": 5, "x": 120, "y": 0, "duration": 0.8, "easing": 1},
    {"at": 0.5, "type": "pulse",  "target": 5, "targetType": "group", "r": 255, "g": 60, "b": 60, "fadeIn": 0.1, "hold": 0.3, "fadeOut": 0.4},
    {"at": 0.5, "type": "color",  "channel": "bg", "r": 255, "g": 180, "b": 80, "duration": 0.5},
    {"at": 1.0, "type": "timewarp", "scale": 0.5, "duration": 0.5},
    {"at": 1.0, "type": "spawn",  "group": 5, "delay": 0.0},
    {"at": 1.3, "type": "move",   "group": 5, "x": -120, "y": 0, "duration": 0.8, "easing": 1},
    {"at": 1.5, "type": "reset",  "camera": true}
  ]
}
```

An example scene is included next to this project as `cubecut-scene-chase.cubecut` (the "Chase Drop" above) — copy it into Downloads and tap it on the File tab to try it.

### Step types

| Step | What it places | Fields |
|---|---|---|
| `zoom` | Zoom trigger (1913) to `zoom`, then auto-reset to 1.0x after `duration` + 0.5 s | `zoom` 0.5–2.0, `duration` 0.1–3 s |
| `rotate` | Camera Rotate trigger (2015) to `degrees` (absolute), then auto-reset to 0° | `degrees` -180–180, `duration` 0.1–3 s |
| `offset` | Camera Offset trigger (1916) by `x`/`y`, then auto-reset to 0, 0 | `x`/`y` -1000–1000 units (10 = 1 block), `duration` 0.1–3 s |
| `glitch` | The glitch on-chain (Glitch + Chromatic Glitch + Shake) plus the auto off-chain | `strength` 0–2, `duration` 0.1–3 s, `shake` 0–1, `rgb` 0–20, `lineStrength` 0–1 |
| `move` | Move trigger (901) moving `group` by `x`/`y` over `duration` | `group` 1–999, `x`/`y` in units (10 = 1 block, so 120 = 12 blocks), `duration` 0.1–3 s, `easing` 0–17 (0 = None, 1 = EaseInOut, 2 = EaseIn, 3 = EaseOut, 4–6 = Elastic, 7–9 = Bounce, 10–12 = Exponential, 13–15 = Sine, 16–17 = Back) |
| `color` | Color trigger (899) fading a color channel to RGB over `duration` | `channel` as a name (`"bg"`, `"ground"`, `"line"`, `"object"`, `"player1"`, `"player2"`, `"mg"`) or a channel ID (BG 1000, Ground 1001, Line 1002, Object 1004, Player1 1005, Player2 1006, MG 1013), `r`/`g`/`b` 0–255, optional `opacity` 0–255 |
| `pulse` | Pulse trigger (1006): fades `target` to RGB and back on its own | `target` (group or channel ID), `targetType` `"group"` (default) or `"channel"`, `r`/`g`/`b` 0–255, `fadeIn` / `hold` / `fadeOut` 0–3 s |
| `spawn` | Spawn trigger (1268) spawning `group` after `delay` | `group` 1–999, `delay` 0–3 s |
| `timewarp` | TimeWarp trigger (1935) setting game speed to `scale`, then auto-reset to 1.0x after `duration` | `scale` 0.10–2.00 (0.5 = half speed, 1.0 = normal, 2.0 = double speed), `duration` 0.1–3 s |
| `reset` | Zoom 1.0x + rotate 0° + offset 0, 0 + TimeWarp 1.0x, all at `at` | — |

### Rules and honest limits

- `at` is seconds from the scene start; a step's X position is `anchor.x + at × 311` units (normal 1x speed, about 311 units/second), snapped to the 30-unit grid. Steps sharing one `at` stack vertically, like the glitch chain. Steps may be listed out of order — they are sorted by `at` before placement.
- **Auto-reset:** zoom / rotate / offset / glitch / TimeWarp steps reset themselves; Pulse returns to its original color on its own. **No auto-reset:** Move and Color steps stay until an explicit reverse step in the file (a reverse Move with negative `x`/`y`, a second Color with the original RGB). The `reset` step only resets the camera and TimeWarp, never Move/Color.
- **The file creates no objects.** Move and Pulse `group` steps need objects already in the level in those groups (e.g. put a platform in group 5 first, then a `move` step for group 5 slides it). Color steps work on color channels (BG, ground, ...) without any objects.
- **Scene timing assumes speed 1x.** A speed portal in the level shifts the timing, because triggers fire by X position, not by clock time.
- At most 200 steps per scene. Unknown step types, a missing/empty `steps` list or an unknown channel name are friendly errors — nothing is placed, the level is untouched.
- Trigger IDs/keys are verified against gd-info-explorer and gmdbuilder tables and the official Geometry Dash Editor Guide 2.2: Move 901, Color 899, Pulse 1006, TimeWarp 1935 (note: 1932 is Player Control, not TimeWarp), Zoom 1913, Rotate 2015, Offset 1916, Spawn 1268, Glitch 2909, Chromatic Glitch 2911, Shake 1520. **Still play-test a scene first on a copy of a level** — especially Move / Color / Pulse / TimeWarp, which are new in v0.6.0: if a step places a wrong object (or nothing), the ID is wrong and the fix is a one-line change to the `k*TriggerID` constant in `src/main.cpp`.

## Camera presets (Zoom / Rotate / Offset)

The **Camera** tab has a mode selector at the top — **Zoom**, **Rotate**, **Offset** — each with its own presets, sliders and preview animation. Switching modes keeps each mode's settings, so nothing is lost. Every mode places its chain at the camera center with the same free Group ID and undo handling as the glitch chain; **Remove** deletes whichever chain (glitch, camera or spawn) was placed last.

### Zoom

- Presets: **Smooth** (1.25x, 0.8 s in, 0.8 s back), **Sharp** (1.6x, 0.25 s in, 0.6 s back), **Pulse** (1.35x, 0.45 s / 0.45 s — in and out on the beat), **ZoomOut** (0.7x, 0.6 s in, 0.8 s back).
- Sliders: zoom 0.5–2.0x, duration 0.1–1.5 s (time to reach the target zoom), return 0.1–1.5 s (time back to 1.0x).
- The chain is two Zoom triggers: one zooms to the target, the second (placed `duration + 0.5 s` later at 1x speed, so the zoom holds half a second at its peak) resets to 1.0x.
- The square preview shows the zoom as a white frame (the visible area) cycling in → hold → back, with the current zoom factor label.

### Rotate (v0.5.0)

- Presets: **Tilt 15** (15°, 0.5 s), **Spin 45** (45°, 0.8 s), **Tilt -20** (-20°, 0.5 s).
- Sliders: angle -180–180° (absolute camera angle), duration 0.1–1.5 s (time to reach the angle), return 0.1–1.5 s (time back to 0°).
- The chain is two Camera Rotate triggers: one rotates to the target angle, the second (placed `duration + 0.5 s` later at 1x speed) resets to 0°. The preview rotates the whole preview square to the angle and back.

### Offset (v0.5.0)

- Presets: **Shift Left** (-60 X, 0.5 s), **Shift Up** (60 Y, 0.5 s), **Shake** (30 X, 0.3 s). Offsets are in GD units (10 units = 1 block).
- Sliders: X -300–300, Y -300–300, duration 0.1–1.5 s. There is no return slider: the reset trigger returns to 0, 0 over a fixed 0.5 s.
- The chain is two Camera Offset triggers: one shifts the camera by X/Y, the second (placed `duration + 0.5 s` later at 1x speed) resets to 0, 0.
- The preview shifts the white frame by the offset (scaled down 10x to fit the preview) and back.

**Verification status:** the Zoom trigger (object ID 1913, keys 10 time / 371 zoom), Rotate trigger (object ID 2015, keys 10 time / 68 degrees / 70 add / 394 snap360) and Offset trigger (object ID 1916, keys 10 time / 28 offset X / 29 offset Y) are verified against gd-info-explorer and gmdbuilder tables. **Still play-test the Camera tab first on a copy of a level** — especially Rotate and Offset, which are new in v0.5.0: if Apply places a wrong object (or nothing), the ID is wrong and the fix is a one-line change to `kRotateTriggerID` / `kOffsetTriggerID` in `src/main.cpp`.

## Spawn trigger (v0.5.0)

The **Spawn** tab places a single Spawn trigger (object ID 1268, keys 51 target group / 63 delay, verified against gd-info-explorer and gmdbuilder tables) at the camera center:

- Sliders: group 1–999 (the group whose objects should appear), delay 0–3 s (how long after the trigger before they spawn).
- The trigger is one-shot, so there is no reset trigger. Same free marker Group ID and undo handling as every other chain; **Remove** deletes it again.
- Tip: put the objects you want to appear in a group first (e.g. a hidden platform or decoration in group 5), then Spawn group 5 with a delay of 0 s at the point where they should pop in.

## Copy a trigger's values (pipette)

In any level (including someone else's), select a **Glitch**, **Chromatic Glitch** or **Shake** trigger in the editor, open the CubeCut panel, go to the **File** tab and press **Copy**. The mod reads the trigger's values from the selected object and loads them into the sliders and preview, and saves them as a persistent **Custom** preset. Press **Apply** (Glitch tab) to place the copied effect in your own level, or press the **Custom** preset button later to load the saved values again. Only the three glitch triggers are copied in v0.5.0 — other trigger types are ignored, and if nothing suitable is selected the panel explains what to select.

## Roadmap

1. v0.1.0 — skeleton: editor button + popup (this build)
2. v0.2.0 — Glitch preset: one-click Glitch + Chromatic Glitch + Shake chain with automatic Group IDs and effect switch-off (this build)
3. v0.2.1 — panel layout fix + live mini preview
4. v0.3.0 — draggable button, .cubecut effect import, copy trigger values into a Custom preset (this build)
5. v0.4.0 — tabbed panel (Glitch / Camera / File), square live preview, Camera zoom preset, in-mod file browser (this build)
6. v0.4.1 — tabbed panel layout fix (tabs staggered between rows, short slider labels, sliders moved right) + dark neon redesign (this build)
7. v0.5.0 — Camera tab modes Rotate + Offset, Spawn tab (this build)
8. v0.6.0 — Scenes: whole timed trigger sequences from one `.cubecut` file (zoom / rotate / offset / glitch / move / color / pulse / spawn / timewarp / reset), placed at once from the File tab (this build)
9. Beat pulse, object movement presets
10. Timeline with BPM sync and custom presets
11. Geode Index publication

## Resources

- Geode SDK documentation: https://docs.geode-sdk.org
- Geode mod template: https://github.com/geode-sdk/template-mods
