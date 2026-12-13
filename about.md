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

Target: Geometry Dash 2.2091 on Android (arm64), Geode 6.1.0.
