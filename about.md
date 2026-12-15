# CubeCut

**One-click trigger effect presets for Geometry Dash creators.**

CubeCut is a Geode mod that turns complex trigger chains into simple presets, like filters in a video editor. Pick an effect, adjust a few sliders, press Apply — and CubeCut places the native GD triggers for you, picks free Group IDs and sets up switching the effect on and off.

Planned preset categories:

- **Screen FX** — glitch, pixelate, blur and other shaders
- **Camera** — zoom, shake, rotation
- **Objects** — movement, doors, platforms, appearance effects
- **Colors** — pulses and flashes synced to the beat
- **Gameplay** — bosses, lasers and more
- **Text & Timeline** — animations and music sync

> **v0.2.0 adds the first real preset: Glitch.** Press the CubeCut button in the editor, pick a preset (Soft, Drop, VHS, Cyberpunk, Chaos), adjust strength / duration / shake / RGB, and press Apply. CubeCut places a Glitch + Chromatic Glitch + Shake chain at the camera center with matching shader-off triggers, marks it with a free Group ID, and registers it in editor undo. **Remove last** deletes the chain again. Test on a copy of your level first.
>
> **v0.2.1 fixes the panel layout** (the values row no longer overlaps the RGB slider) and adds a **live mini preview** at the top of the Glitch panel: an animated cube on a level-like background that shows the current preset/sliders — glitch slicing and RGB split scale with Strength/RGB, shake motion scales with Shake. No new presets; the trigger chain is unchanged.
>
> **v0.3.0 adds three things, trigger chain unchanged.** (1) The preview strip no longer overlaps the panel title. (2) The CubeCut editor button is **draggable** — drag it anywhere in the editor, its position is saved and restored next session; a tap still opens the panel. (3) **Import** an effect from a `.cubecut` file (put `cubecut-effect.cubecut` in Downloads, press Import, then Apply) and **Copy** values from a selected Glitch / Chromatic Glitch / Shake trigger in any level — the copied values are saved as a persistent **Custom** preset.
>
> **v0.4.0 rebuilds the panel.** Three tabs on the right side — **Glitch / Camera / File** — and a square live preview on the left, always visible. The **Camera** tab adds the first camera preset: Zoom (Smooth, Sharp, Pulse, ZoomOut) with zoom / duration / return sliders; Apply places a Zoom trigger chain that zooms in and resets to 1.0x. The **File** tab has an in-mod file browser: it lists every `.cubecut` / `.json` file in Downloads, tap one to load it (the old fixed-path Import stays as a fallback), plus Copy and Remove. The Glitch tab, draggable button and Custom preset work as before.
>
> **v0.4.1 fixes the tabbed panel layout and redesigns it.** The tab buttons are smaller and sit between the preset/slider rows, so Glitch no longer looks like a fourth preset button, and the slider labels are shortened (STR / DUR / SHAKE / RGB) with the sliders moved right, so the labels are fully readable. The panel also gets a dark neon look: dark-blue background, cyan frame and neon slider labels in CubeCube's logo colours. No new presets; the trigger chains are unchanged.
>
> **v0.5.0 grows the Camera tab and adds a Spawn tab.** The Camera tab now has a mode selector — **Zoom** (as before), **Rotate** and **Offset** — each with its own presets, sliders and live preview animation. Rotate places a Camera Rotate trigger chain (tilts the camera to an angle, then back to 0°); Offset places a Camera Offset trigger chain (shifts the camera by X/Y, then back to 0, 0). The new **Spawn** tab places a single Spawn trigger: pick a group (1–999) and a delay (0–3 s), press Apply, and the objects in that group appear after the delay. All new chains use the same free Group ID marker, undo registration and Remove as the glitch and zoom chains. First test the new chains on a copy of a level.

Target: Geometry Dash 2.2091 on Android (arm64), Geode 6.1.0.
