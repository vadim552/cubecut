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
> **v0.4.1 fixes the tabbed panel layout and redesigns it.** The tab buttons are smaller and sit between the preset/slider rows, so Glitch no longer looks like a fourth preset button, and the slider labels are shortened (STR / DUR / SHAKE / RGB) with the sliders moved right, so the labels are fully readable. The panel also gets a dark neon look: dark-blue background, cyan frame and neon slider labels in CubeCut's logo colours. No new presets; the trigger chains are unchanged.
>
> **v0.6.0 adds "Scenes" — whole effect sequences from one file.** A scene file (`.cubecut` with `"effect": "scene"`) holds a list of timed steps — camera zoom / rotate / offset, glitch, object move, color change, pulse, spawn, slow-mo / speed-up (TimeWarp) and a camera reset — and the File tab places the entire trigger chain at the camera center in one tap, after a confirmation popup. Steps are timed in seconds from the scene start; zoom / rotate / offset / glitch / TimeWarp steps reset themselves automatically, Pulse returns on its own, while Move and Color steps stay until an explicit reverse step in the file. All scene triggers share one free marker Group ID, so Remove deletes the whole scene at once. The file creates no objects: Move / Pulse group steps need objects already in the level in those groups, Color steps work on color channels without objects, and scene timing assumes speed 1x. Glitch files, the tabs, Copy and the draggable button work as before.

Target: Geometry Dash 2.2091 on Android (arm64), Geode 6.1.0.
