// CubeCut v0.6.0 - "Scenes": one .cubecut file can now hold a whole
// sequence of effect steps (zoom, camera rotate/offset, glitch,
// move, color, pulse, spawn, timewarp, reset) and the File tab
// places the entire trigger chain at the camera center in one tap
// (after a confirm popup). Scene steps are timed in seconds from
// the scene start; each step's X is anchor.x + at * 311 units/s
// (speed 1x), steps sharing one `at` stack vertically like the
// glitch chain. All scene triggers share one fresh free Group ID
// marker, so Remove deletes the whole scene. Zoom/Rotate/Offset
// steps auto-reset like the Camera tab; glitch steps reuse the
// glitch on/off chain; TimeWarp steps auto-reset to 1.0x. Move and
// Color steps do NOT auto-reset (explicit reverse steps needed);
// Pulse auto-returns on its own. Trigger data for Move (901),
// Color (899), Pulse (1006) and TimeWarp (1935, NOT 1932) is
// verified from gd-info-explorer + gmdbuilder + the official
// Editor Guide 2.2; see the trigger-data comment below and the
// README. The file creates no objects: Move/Pulse group steps
// need objects already in the level in those groups; Color steps
// work on color channels without objects. Scene timing assumes
// speed 1x. Everything from v0.5.0 is unchanged.
//
// CubeCut v0.5.0 - Camera tab grows Rotate + Offset modes, plus a
// new Spawn tab (v0.4.1 panel, glitch chain, file browser, drag
// button and copy are unchanged).
//
// v0.5.0 changes:
//   * Camera tab: a mode selector (Zoom / Rotate / Offset) above the
//     sliders. Zoom mode is exactly the v0.4.0 behaviour. Rotate mode
//     places a Camera Rotate trigger (2015) + a reset to 0 deg; Offset
//     mode places a Camera Offset trigger (1916) + a reset to 0, 0.
//     Each mode has its own presets and slider labels, and the square
//     preview animates the mode (frame zoom / node rotation / frame
//     shift). All modes share the free Group ID marker + Paste undo
//     and the shared Remove of the glitch/camera chains.
//   * New Spawn tab: GROUP (1..999) and DELAY (0..3 s) sliders; Apply
//     places one Spawn trigger (1268) that spawns the chosen group
//     after the delay, with the same marker Group ID + Paste undo.
//     Spawn is one-shot, so there is no reset trigger.
//   * Tabs are now four (Glitch / Camera / File / Spawn), buttons at
//     y 228/188/148/108.
//   * Trigger IDs/keys for Rotate (2015), Offset (1916) and Spawn
//     (1268) are verified from gd-info-explorer + gmdbuilder tables
//     (see the trigger-data comment below and the README); first test
//     of the new chains should still be on a copy of a level.
//
// v0.4.1 changes (from Sharlai's v0.4.0 phone screenshot):
//   * Tab buttons no longer sit on the preset/slider rows: they are
//     smaller (52x24, scale 0.42) and staggered between the rows at
//     y 228/188/148, so Glitch no longer reads as a 4th preset button
//     and File no longer crowds the slider tracks.
//   * Slider labels no longer run under the slider track: labels are
//     shortened ("STR", "DUR", "SHAKE", "RGB" / "ZOOM", "DUR",
//     "RETURN") and sliders moved right to x 295 at scale 0.7, so the
//     track starts clear of the label text. Full words still show in
//     the values row under the sliders.
//   * Dark neon redesign (approved by Sharlai, 2026-12-15, from the
//     mockup): the brown GD popup is covered by a dark navy backing
//     (logo colors) with a thin cyan border and a magenta accent line
//     under the title; slider labels are neon cyan, value rows light
//     cyan, the preview sky is deepened and framed in cyan. The
//     Popup-owned title and close button are lifted above the backing
//     (m_title / m_closeBtn z-order). Selected preset/tab highlight
//     stays green, as in the mockup. See buildTheme() for the
//     implementation notes and the one z-order assumption.
// v0.4.0 changes (glitch chain, drag button, copy, undo unchanged):
//   * Compact tabbed panel (440x300, same size as v0.3.0): three tabs
//     on the RIGHT side of the panel - Glitch / Camera / File - so the
//     user asked for the tab switchers to sit where they pointed in
//     the editor screenshot. Each tab is its own content node; only
//     the active tab is visible. Apply/Remove live on the Glitch and
//     Camera tabs; Import/Copy/Remove live on the File tab.
//   * Square live preview on the LEFT (120x120, x 18..138, y 158..278),
//     always visible on every tab. Glitch mode: the same animated cube
//     (slices + RGB ghosts + shake) as v0.3.0, rescaled to the square.
//     Camera mode: a white frame inside the square shrinks/grows with
//     the zoom factor (frame = visible area), plus a "x1.25" label.
//   * NEW Camera tab: 4 zoom presets (Smooth, Sharp, Pulse, ZoomOut)
//     and sliders for zoom strength / duration / return speed. Apply
//     places a Zoom trigger chain at the editor camera center: a Zoom
//     trigger (zoom in over `duration`) and a reset Zoom trigger
//     (back to 1.0x over `returnSpeed`) placed duration+0.5s later at
//     1x speed, both marked with a fresh free Group ID and registered
//     in undo, exactly like the glitch chain. "Remove" deletes the
//     last chain placed by either tab (one shared marker group).
//   * File tab: in-mod file browser. Import lists every *.cubecut /
//     *.json file in /storage/emulated/0/Download (scanned with
//     std::filesystem, first 5 shown, sorted by name); tapping a file
//     loads it into the glitch sliders/preview and switches to the
//     Glitch tab. The old fixed-path import (cubecut-effect.cubecut,
//     fallback .json) stays as the "Import" button on the File tab for
//     when the folder scan finds nothing. Friendly alert if no files.
//
// Zoom trigger data (verified, gd-info-explorer + gmdbuilder):
//   Object ID 1913 - Camera Zoom trigger. Property keys:
//     CameraZoomTrigger inherits Trigger: time = 10, zoom = 371,
//     easing = 30, easing rate = 85. We set only 10 and 371 (default
//     easing); the reset trigger sets zoom back to 1.0.
//
// Rotate trigger data (verified, gd-info-explorer + gmdbuilder):
//   Object ID 2015 - Camera Rotate trigger. Property keys:
//     time = 10 (float, seconds), degrees = 68 (float),
//     add = 70 (bool; false = absolute angle, true = add to current),
//     snap360 = 394 (bool; false). We always set add = false and
//     snap360 = false, so the angle is absolute. The reset trigger
//     sets degrees back to 0 with add = false.
//
// Offset trigger data (verified, gd-info-explorer + gmdbuilder):
//   Object ID 1916 - Camera Offset trigger. Property keys:
//     time = 10 (float, seconds), offset X = 28 (int, units;
//     10 units = 1 block), offset Y = 29 (int). The reset trigger
//     sets X = 0, Y = 0 over a fixed 0.5 s (no return slider in
//     Offset mode).
//
// Spawn trigger data (verified, gd-info-explorer + gmdbuilder):
//   Object ID 1268 - Spawn trigger. Property keys:
//     target group = 51 (int), delay = 63 (float, seconds).
//   One-shot: no reset trigger.
//
// Move trigger data (verified, gd-info-explorer + gmdbuilder +
// official Editor Guide 2.2, p. 63):
//   Object ID 901 - Move trigger. Property keys:
//     time = 10 (float, seconds), target group = 51 (int),
//     move X = 28 (int, units; 10 units = 1 block),
//     move Y = 29 (int), easing = 30, easing rate = 85.
//   Visible objects move as-is, no Spawn needed. Objects stay
//   moved: the way back is an explicit reverse Move step (or a
//   Stop trigger, 1616). No auto-reset.
//
// Color trigger data (verified, gd-info-explorer + gmdbuilder +
// official Editor Guide 2.2, p. 62):
//   Object ID 899 - Color trigger. Property keys:
//     fade time = 10 (float, seconds), target color channel = 23
//     (int, NOT a group), R = 7, G = 8, B = 9 (0-255 int),
//     opacity = 35 (float, 0-1; only written when < 1, so the
//     default stays fully opaque).
//   Targets a color channel: BG 1000, Ground 1001, Line 1002,
//   Object 1004, Player1 1005, Player2 1006, MG 1013. Permanent
//   until another Color trigger restores the channel: no
//   auto-reset. To recolor a group of objects use Pulse, not Color.
//
// Pulse trigger data (verified, gd-info-explorer + gmdbuilder +
// official Editor Guide 2.2, p. 67):
//   Object ID 1006 - Pulse trigger. Property keys:
//     target = 51 (int: group or channel), target type = 52
//     (int: 0 = color channel, 1 = group), fade in = 45,
//     hold = 46, fade out = 47 (float, seconds), R = 7, G = 8,
//     B = 9 (0-255 int).
//   Auto-returns to the original color after fade out: no reset
//   needed.
//
// TimeWarp trigger data (verified, gd-info-explorer + gmdbuilder):
//   Object ID 1935 - TimeWarp trigger. Property keys:
//     time_mod = 120 (float). 1.0 = normal speed, < 1 slows the
//     game down (0.5 = half speed), > 1 speeds it up. There is NO
//     duration key and NO easing: the warp lasts until another
//     TimeWarp trigger sets it back, so scene steps auto-place a
//     reset TimeWarp (120 = 1.0) at at + duration.
//   WARNING: 1932 is Player Control, NOT TimeWarp. Do not use it.
//
// NOT added in v0.5.0 (deliberately): Camera Guide is editor-only
// (no gameplay effect), Camera Edge key 164 encoding is unknown,
// Camera Mode ranges are unknown, Reverse is out of scope.

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

constexpr int kShakeTriggerID = 1520;
constexpr int kGlitchTriggerID = 2909;
constexpr int kChromaticGlitchTriggerID = 2911;
// See the header comment: 1913 is the Zoom trigger ID.
constexpr int kZoomTriggerID = 1913;
constexpr int kZoomKeyTime = 10;  // CameraZoomTrigger "time"
constexpr int kZoomKeyValue = 371; // CameraZoomTrigger "zoom"

// Camera Rotate trigger (2015): time = 10, degrees = 68,
// add = 70 (bool, false = absolute), snap360 = 394 (bool, false).
constexpr int kRotateTriggerID = 2015;
constexpr int kRotateKeyTime = 10;
constexpr int kRotateKeyDegrees = 68;
constexpr int kRotateKeyAdd = 70;
constexpr int kRotateKeySnap360 = 394;

// Camera Offset trigger (1916): time = 10, offset X = 28 (int,
// 10 units = 1 block), offset Y = 29 (int).
constexpr int kOffsetTriggerID = 1916;
constexpr int kOffsetKeyTime = 10;
constexpr int kOffsetKeyX = 28;
constexpr int kOffsetKeyY = 29;

// Spawn trigger (1268): target group = 51 (int), delay = 63 (s).
constexpr int kSpawnTriggerID = 1268;
constexpr int kSpawnKeyTarget = 51;
constexpr int kSpawnKeyDelay = 63;

// Move trigger (901): time = 10, target group = 51,
// move X = 28 (int, 10 units = 1 block), move Y = 29 (int),
// easing = 30, easing rate = 85.
constexpr int kMoveTriggerID = 901;
constexpr int kMoveKeyTime = 10;
constexpr int kMoveKeyTarget = 51;
constexpr int kMoveKeyX = 28;
constexpr int kMoveKeyY = 29;
constexpr int kMoveKeyEasing = 30;
constexpr int kMoveKeyRate = 85;

// Color trigger (899): fade time = 10, target color channel = 23,
// R = 7, G = 8, B = 9 (0-255), opacity = 35 (0-1).
constexpr int kColorTriggerID = 899;
constexpr int kColorKeyTime = 10;
constexpr int kColorKeyChannel = 23;

// Pulse trigger (1006): target = 51, target type = 52
// (0 = color channel, 1 = group), fade in = 45, hold = 46,
// fade out = 47, R = 7, G = 8, B = 9.
constexpr int kPulseTriggerID = 1006;
constexpr int kPulseKeyTarget = 51;
constexpr int kPulseKeyTargetType = 52;
constexpr int kPulseKeyFadeIn = 45;
constexpr int kPulseKeyHold = 46;
constexpr int kPulseKeyFadeOut = 47;

// TimeWarp trigger (1935, NOT 1932): time_mod = 120 (float).
// 1.0 = normal, < 1 slows down, > 1 speeds up. No duration key.
constexpr int kTimeWarpTriggerID = 1935;
constexpr int kTimeWarpKeyScale = 120;

// Scene files: hard cap on steps per file, so a broken or huge
// file cannot paste hundreds of triggers at once.
constexpr int kSceneMaxSteps = 200;

// GD grid: one block is 30 units. Normal (1x) cube speed is about
// 311 units/second, so off/reset triggers are placed duration * 311
// units after the start triggers. At other speeds the effect simply
// lasts a bit shorter or longer.
constexpr float kBlockSize = 30.f;
constexpr float kNormalSpeedUnitsPerSecond = 311.f;

// File browser: the folder scanned for *.cubecut / *.json files.
constexpr char const* kDownloadDir = "/storage/emulated/0/Download";
// Fixed-path import fallback (v0.3.0 behaviour).
constexpr char const* kImportPathCubecut =
    "/storage/emulated/0/Download/cubecut-effect.cubecut";
constexpr char const* kImportPathJson =
    "/storage/emulated/0/Download/cubecut-effect.json";

// Drag: tap vs drag threshold, and the button hit radius.
constexpr float kDragTapThreshold = 10.f;
constexpr float kButtonHitRadius = 44.f;

// Dark neon theme (CubeCut logo colors: dark navy background, neon
// cyan / magenta / yellow accents). Used by the v0.4.1 panel redesign.
constexpr ccColor3B kThemeCyan = {0, 220, 255};
constexpr ccColor3B kThemeLightCyan = {170, 230, 255};
constexpr ccColor4B kThemePanelBg = {13, 20, 48, 255};

// True while a CubeCut popup is open; the drag node ignores touches
// then, because the popup is modal and owns the screen.
bool g_popupOpen = false;

struct GlitchSettings {
    float strength = 1.f;   // 0..2, Glitch/Chromatic strength
    float duration = 0.45f; // seconds the effect stays on
    float shake = 0.35f;    // 0..1, Shake trigger strength
    float rgb = 4.f;        // 0..20, Chromatic Glitch RGBOff
    float lineStrength = 0.3f;
};

struct Preset {
    char const* name;
    GlitchSettings settings;
};

constexpr Preset kPresets[] = {
    {"Soft",      {0.5f, 0.35f, 0.15f, 2.f,  0.2f}},
    {"Drop",      {1.0f, 0.45f, 0.35f, 4.f,  0.3f}},
    {"VHS",       {0.7f, 0.80f, 0.10f, 6.f,  0.6f}},
    {"Cyberpunk", {1.2f, 0.60f, 0.25f, 10.f, 0.4f}},
    {"Chaos",     {2.0f, 0.90f, 0.60f, 14.f, 0.5f}},
};
constexpr int kPresetCount = sizeof(kPresets) / sizeof(kPresets[0]);
constexpr int kCustomPresetIndex = kPresetCount;

struct CameraSettings {
    float zoom = 1.25f;       // 0.5..2.0, target camera zoom (1.0 = normal)
    float duration = 0.8f;    // 0.1..1.5 s, time to reach the target zoom
    float returnSpeed = 0.8f; // 0.1..1.5 s, time to return to 1.0x
};

struct CamPreset {
    char const* name;
    CameraSettings settings;
};

constexpr CamPreset kCamPresets[] = {
    {"Smooth",  {1.25f, 0.80f, 0.80f}},
    {"Sharp",   {1.60f, 0.25f, 0.60f}},
    {"Pulse",   {1.35f, 0.45f, 0.45f}},
    {"ZoomOut", {0.70f, 0.60f, 0.80f}},
};
constexpr int kCamPresetCount = sizeof(kCamPresets) / sizeof(kCamPresets[0]);

// Camera Rotate mode (v0.5.0): angle -180..180 deg, duration and
// return 0.1..1.5 s. The reset trigger returns to 0 deg.
struct RotateSettings {
    float angle = 15.f;       // -180..180, absolute camera angle
    float duration = 0.5f;    // 0.1..1.5 s, time to reach the angle
    float returnSpeed = 0.5f; // 0.1..1.5 s, time to return to 0 deg
};

struct RotatePreset {
    char const* name;
    RotateSettings settings;
};

constexpr RotatePreset kRotatePresets[] = {
    {"Tilt 15",  {15.f,  0.50f, 0.50f}},
    {"Spin 45",  {45.f,  0.80f, 0.80f}},
    {"Tilt -20", {-20.f, 0.50f, 0.50f}},
};
constexpr int kRotatePresetCount =
    sizeof(kRotatePresets) / sizeof(kRotatePresets[0]);

// Camera Offset mode (v0.5.0): X/Y -300..300 units (10 units =
// 1 block), duration 0.1..1.5 s. No return slider: the reset trigger
// returns to 0, 0 over a fixed 0.5 s.
struct OffsetSettings {
    float offsetX = -60.f; // -300..300 units
    float offsetY = 0.f;   // -300..300 units
    float duration = 0.5f; // 0.1..1.5 s, time to reach the offset
};

struct OffsetPreset {
    char const* name;
    OffsetSettings settings;
};

constexpr OffsetPreset kOffsetPresets[] = {
    {"Shift Left", {-60.f, 0.f,  0.50f}},
    {"Shift Up",   {0.f,   60.f, 0.50f}},
    {"Shake",      {30.f,  0.f,  0.30f}},
};
constexpr int kOffsetPresetCount =
    sizeof(kOffsetPresets) / sizeof(kOffsetPresets[0]);

// Spawn tab (v0.5.0): one Spawn trigger (1268) that spawns the
// objects in the chosen group after the delay.
struct SpawnSettings {
    int group = 1;      // 1..999, target group to spawn
    float delay = 0.f;  // 0..3 s before the spawn fires
};

// Last chain placed by CubeCut in this editor session, for "Remove".
// The group ID is allocated fresh (free) at apply time, so scanning
// for it can only match objects CubeCut itself placed. Shared by the
// Glitch and Camera tabs: Remove deletes whichever chain was last.
int g_lastGroupID = 0;
LevelEditorLayer* g_lastEditor = nullptr;

std::string fmt(float value) {
    return fmt::format("{:.3f}", value);
}

// --- Mod saved values (Geode 6.1.0) ---

void saveCustomPreset(GlitchSettings const& s) {
    auto mod = Mod::get();
    mod->setSavedValue("cubecut-custom-exists", true);
    mod->setSavedValue("cubecut-custom-strength", s.strength);
    mod->setSavedValue("cubecut-custom-duration", s.duration);
    mod->setSavedValue("cubecut-custom-shake", s.shake);
    mod->setSavedValue("cubecut-custom-rgb", s.rgb);
    mod->setSavedValue("cubecut-custom-linestrength", s.lineStrength);
}

bool loadCustomPreset(GlitchSettings& out) {
    auto mod = Mod::get();
    if (!mod->getSavedValue<bool>("cubecut-custom-exists", false)) {
        return false;
    }
    out.strength = mod->getSavedValue<float>("cubecut-custom-strength", 1.f);
    out.duration = mod->getSavedValue<float>("cubecut-custom-duration", 0.45f);
    out.shake = mod->getSavedValue<float>("cubecut-custom-shake", 0.35f);
    out.rgb = mod->getSavedValue<float>("cubecut-custom-rgb", 4.f);
    out.lineStrength =
        mod->getSavedValue<float>("cubecut-custom-linestrength", 0.3f);
    return true;
}

CCPoint loadButtonPosition(CCPoint def) {
    auto mod = Mod::get();
    if (!mod->hasSavedValue("cubecut-btn-x") ||
        !mod->hasSavedValue("cubecut-btn-y")) {
        return def;
    }
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    float x = std::clamp(
        mod->getSavedValue<float>("cubecut-btn-x", def.x),
        40.f, winSize.width - 40.f
    );
    float y = std::clamp(
        mod->getSavedValue<float>("cubecut-btn-y", def.y),
        40.f, winSize.height - 40.f
    );
    return {x, y};
}

void saveButtonPosition(CCPoint pos) {
    Mod::get()->setSavedValue("cubecut-btn-x", pos.x);
    Mod::get()->setSavedValue("cubecut-btn-y", pos.y);
}

// --- Effect-file import (.cubecut JSON) ---
//
// Format (all numbers optional, defaults = Drop preset):
//   {
//     "effect": "glitch",
//     "name": "My effect",
//     "strength": 1.2,      // 0..2
//     "duration": 0.6,      // seconds, 0.1..2.0
//     "shake": 0.25,        // 0..1
//     "rgb": 10,            // 0..20
//     "lineStrength": 0.4   // 0..1
//   }
// Only "glitch" is supported here in v0.6.0. Scene files
// ("effect": "scene") are handled by parseSceneJson below.
bool parseEffectJson(
    matjson::Value const& json, GlitchSettings& out, std::string& name,
    std::string& error
) {
    auto effect = json["effect"].as<std::string>().unwrapOr("glitch");
    if (effect != "glitch") {
        error = "This file is not a glitch effect.\n"
                "v0.6.0 only supports \"effect\": \"glitch\"\n"
                "or \"effect\": \"scene\".";
        return false;
    }
    name = json["name"].as<std::string>().unwrapOr("");
    out.strength = std::clamp(
        static_cast<float>(json["strength"].as<double>().unwrapOr(1.0)),
        0.f, 2.f
    );
    out.duration = std::clamp(
        static_cast<float>(json["duration"].as<double>().unwrapOr(0.45)),
        0.1f, 2.f
    );
    out.shake = std::clamp(
        static_cast<float>(json["shake"].as<double>().unwrapOr(0.35)),
        0.f, 1.f
    );
    out.rgb = std::clamp(
        static_cast<float>(json["rgb"].as<double>().unwrapOr(4.0)),
        0.f, 20.f
    );
    out.lineStrength = std::clamp(
        static_cast<float>(
            json["lineStrength"].as<double>().unwrapOr(0.3)
        ),
        0.f, 1.f
    );
    return true;
}

bool parseEffectFileFromPath(
    std::string const& path, GlitchSettings& out, std::string& name,
    std::string& error
) {
    auto res = geode::utils::file::readJson(path);
    if (!res) {
        error = "Could not read this file.";
        return false;
    }
    auto json = std::move(res).unwrap();
    return parseEffectJson(json, out, name, error);
}

// Fixed-path import (v0.3.0 behaviour, kept as fallback): tries
// cubecut-effect.cubecut, then cubecut-effect.json in Downloads.
bool parseEffectFile(
    GlitchSettings& out, std::string& name, std::string& error
) {
    char const* paths[] = {kImportPathCubecut, kImportPathJson};
    for (auto path : paths) {
        auto res = geode::utils::file::readJson(path);
        if (!res) continue; // file missing or unreadable: try fallback
        auto json = std::move(res).unwrap();
        return parseEffectJson(json, out, name, error);
    }
    error = "File not found. Put the effect file here:\n"
            "/storage/emulated/0/Download/\n"
            "cubecut-effect.cubecut";
    return false;
}

// --- Scene files (.cubecut JSON, v0.6.0) ---
//
// Format:
//   {
//     "effect": "scene",
//     "name": "Chase Drop",
//     "steps": [
//       {"at": 0.0, "type": "zoom",   "zoom": 1.4, "duration": 0.5},
//       {"at": 0.0, "type": "rotate", "degrees": 15, "duration": 0.5},
//       {"at": 0.5, "type": "glitch", "strength": 1.2, "duration": 0.4,
//        "shake": 0.3, "rgb": 8},
//       {"at": 0.5, "type": "move",   "group": 5, "x": 120, "y": 0,
//        "duration": 0.8, "easing": 1},
//       {"at": 0.5, "type": "pulse",  "target": 5, "targetType": "group",
//        "r": 255, "g": 60, "b": 60,
//        "fadeIn": 0.1, "hold": 0.3, "fadeOut": 0.4},
//       {"at": 0.5, "type": "color",  "channel": "bg",
//        "r": 255, "g": 180, "b": 80, "duration": 0.5},
//       {"at": 1.0, "type": "timewarp", "scale": 0.5, "duration": 0.5},
//       {"at": 1.0, "type": "spawn",  "group": 5, "delay": 0.0},
//       {"at": 1.3, "type": "move",   "group": 5, "x": -120, "y": 0,
//        "duration": 0.8, "easing": 1},
//       {"at": 1.5, "type": "reset",  "camera": true}
//     ]
//   }
// "at" is seconds from the scene start. Step types: zoom, rotate,
// offset, glitch, move, color, pulse, spawn, timewarp, reset.
// Unknown types, missing/empty "steps" or a bad channel name are
// friendly errors and nothing is placed. All steps are validated
// here, before applyScene places anything, so a bad file can never
// leave a half-placed scene in the level.
struct SceneStep {
    float at = 0.f;
    std::string type;
    float duration = 0.5f; // zoom/rotate/offset/move/color/timewarp
    float zoom = 1.25f;
    float degrees = 0.f;
    float x = 0.f;
    float y = 0.f;
    int group = 1;       // move / spawn target group
    int target = 1;      // pulse target (group or channel)
    int targetType = 1;  // pulse: 0 = color channel, 1 = group
    int channel = 1000;  // color: color channel ID
    int r = 255, g = 255, b = 255;
    float fadeIn = 0.1f, hold = 0.3f, fadeOut = 0.4f; // pulse
    float opacity = 255.f; // color: 0..255, only written if < 255
    float scale = 1.f;     // timewarp: 0.10..2.00
    float strength = 1.f, shake = 0.35f, rgb = 4.f; // glitch
    float lineStrength = 0.3f; // glitch
    int easing = 0;      // move: 0 = None (see README for the list)
    float delay = 0.f;   // spawn
};

struct Scene {
    std::string name;
    std::vector<SceneStep> steps;
};

float jsonDouble(matjson::Value const& v, char const* key, double def) {
    return static_cast<float>(v[key].as<double>().unwrapOr(def));
}

int jsonInt(matjson::Value const& v, char const* key, int def) {
    return static_cast<int>(
        v[key].as<double>().unwrapOr(static_cast<double>(def))
    );
}

std::string jsonString(matjson::Value const& v, char const* key) {
    return v[key].as<std::string>().unwrapOr("");
}

// Color "channel" may be an int (1000 = BG, ...) or a name
// ("bg" / "ground" / "line" / "object" / "player1" / "player2" /
// "mg"). A missing channel defaults to BG (1000).
bool channelFromJson(matjson::Value const& v, int& out, std::string& error) {
    std::string str = jsonString(v, "channel");
    if (!str.empty()) {
        std::string lower = str;
        for (auto& c : lower) c = static_cast<char>(std::tolower(c));
        if (lower == "bg") out = 1000;
        else if (lower == "ground") out = 1001;
        else if (lower == "line") out = 1002;
        else if (lower == "object") out = 1004;
        else if (lower == "player1") out = 1005;
        else if (lower == "player2") out = 1006;
        else if (lower == "mg") out = 1013;
        else {
            error = "Unknown color channel \"" + str + "\" in this scene file.";
            return false;
        }
        return true;
    }
    out = std::clamp(jsonInt(v, "channel", 1000), 0, 9999);
    return true;
}

// Pulse "targetType" may be "group" / "channel" or 1 / 0.
int targetTypeFromJson(matjson::Value const& v) {
    std::string str = jsonString(v, "targetType");
    if (str == "group") return 1;
    if (str == "channel") return 0;
    return jsonInt(v, "targetType", 1) != 0 ? 1 : 0;
}

bool parseSceneJson(
    matjson::Value const& json, Scene& out, std::string& error
) {
    out.name = jsonString(json, "name");
    auto stepsRes = json["steps"].asArray();
    if (!stepsRes) {
        error = "This scene file has no \"steps\" list.";
        return false;
    }
    auto stepsJson = std::move(stepsRes).unwrap();
    if (stepsJson.empty()) {
        error = "This scene file has no steps.";
        return false;
    }
    if (static_cast<int>(stepsJson.size()) > kSceneMaxSteps) {
        error = fmt::format(
            "Too many steps ({}). Scenes hold at most {} steps.",
            static_cast<int>(stepsJson.size()), kSceneMaxSteps
        );
        return false;
    }
    for (auto const& sj : stepsJson) {
        SceneStep step;
        step.type = jsonString(sj, "type");
        if (step.type.empty()) {
            error = "A step in this scene has no \"type\".";
            return false;
        }
        step.at = std::max(0.f, jsonDouble(sj, "at", 0.0));
        step.duration = std::clamp(jsonDouble(sj, "duration", 0.5), 0.1f, 3.f);
        if (step.type == "zoom") {
            step.zoom = std::clamp(jsonDouble(sj, "zoom", 1.25), 0.5f, 2.f);
        } else if (step.type == "rotate") {
            step.degrees =
                std::clamp(jsonDouble(sj, "degrees", 0.0), -180.f, 180.f);
        } else if (step.type == "offset") {
            step.x = std::clamp(jsonDouble(sj, "x", 0.0), -1000.f, 1000.f);
            step.y = std::clamp(jsonDouble(sj, "y", 0.0), -1000.f, 1000.f);
        } else if (step.type == "glitch") {
            step.strength =
                std::clamp(jsonDouble(sj, "strength", 1.0), 0.f, 2.f);
            step.shake = std::clamp(jsonDouble(sj, "shake", 0.35), 0.f, 1.f);
            step.rgb = std::clamp(jsonDouble(sj, "rgb", 4.0), 0.f, 20.f);
            step.lineStrength =
                std::clamp(jsonDouble(sj, "lineStrength", 0.3), 0.f, 1.f);
        } else if (step.type == "move") {
            step.group = std::clamp(jsonInt(sj, "group", 1), 1, 999);
            step.x = std::clamp(jsonDouble(sj, "x", 0.0), -10000.f, 10000.f);
            step.y = std::clamp(jsonDouble(sj, "y", 0.0), -10000.f, 10000.f);
            step.easing = std::clamp(jsonInt(sj, "easing", 0), 0, 17);
        } else if (step.type == "color") {
            if (!channelFromJson(sj, step.channel, error)) return false;
            step.r = std::clamp(jsonInt(sj, "r", 255), 0, 255);
            step.g = std::clamp(jsonInt(sj, "g", 255), 0, 255);
            step.b = std::clamp(jsonInt(sj, "b", 255), 0, 255);
            step.opacity =
                std::clamp(jsonDouble(sj, "opacity", 255.0), 0.f, 255.f);
        } else if (step.type == "pulse") {
            step.target = std::clamp(jsonInt(sj, "target", 1), 1, 9999);
            step.targetType = targetTypeFromJson(sj);
            step.r = std::clamp(jsonInt(sj, "r", 255), 0, 255);
            step.g = std::clamp(jsonInt(sj, "g", 255), 0, 255);
            step.b = std::clamp(jsonInt(sj, "b", 255), 0, 255);
            step.fadeIn = std::clamp(jsonDouble(sj, "fadeIn", 0.1), 0.f, 3.f);
            step.hold = std::clamp(jsonDouble(sj, "hold", 0.3), 0.f, 3.f);
            step.fadeOut =
                std::clamp(jsonDouble(sj, "fadeOut", 0.4), 0.f, 3.f);
        } else if (step.type == "spawn") {
            step.group = std::clamp(jsonInt(sj, "group", 1), 1, 999);
            step.delay = std::clamp(jsonDouble(sj, "delay", 0.0), 0.f, 3.f);
        } else if (step.type == "timewarp") {
            step.scale =
                std::clamp(jsonDouble(sj, "scale", 1.0), 0.10f, 2.f);
        } else if (step.type == "reset") {
            // No fields: places camera + timewarp resets at `at`.
        } else {
            error = "Unknown step type \"" + step.type +
                    "\" in this scene file.";
            return false;
        }
        out.steps.push_back(step);
    }
    // Steps may be listed out of order; placement follows time.
    std::stable_sort(
        out.steps.begin(), out.steps.end(),
        [](SceneStep const& a, SceneStep const& b) { return a.at < b.at; }
    );
    return true;
}

bool parseSceneFileFromPath(
    std::string const& path, Scene& out, std::string& error
) {
    auto res = geode::utils::file::readJson(path);
    if (!res) {
        error = "Could not read this file.";
        return false;
    }
    auto json = std::move(res).unwrap();
    return parseSceneJson(json, out, error);
}

// Returns the "effect" field of a JSON file, or "" if the file
// cannot be read or is not JSON. Used to tell scene files apart
// from glitch files before parsing them.
std::string effectTypeOfFile(std::string const& path) {
    auto res = geode::utils::file::readJson(path);
    if (!res) return "";
    auto json = std::move(res).unwrap();
    return json["effect"].as<std::string>().unwrapOr("glitch");
}

// Scans Downloads for *.cubecut / *.json files (the in-mod file
// browser). Returns full paths, sorted by file name. A scan failure
// (e.g. folder unreadable) returns an empty list, never throws.
std::vector<std::string> scanDownloadFiles() {
    std::vector<std::string> out;
    try {
        namespace fs = std::filesystem;
        std::error_code ec;
        fs::directory_iterator it(kDownloadDir, ec);
        if (ec) return out;
        for (auto const& entry : it) {
            if (ec) break;
            if (!entry.is_regular_file(ec)) continue;
            std::string ext = entry.path().extension().string();
            for (auto& c : ext) c = static_cast<char>(std::tolower(c));
            if (ext != ".cubecut" && ext != ".json") continue;
            out.push_back(entry.path().string());
        }
    } catch (...) {
        return out;
    }
    std::sort(out.begin(), out.end());
    return out;
}

// --- Copy selected triggers ("pipette", glitch only) ---

bool getSaveProp(std::string const& save, int key, float& out) {
    std::string want = std::to_string(key);
    size_t start = 0;
    std::vector<std::string> parts;
    while (true) {
        size_t pos = save.find(',', start);
        if (pos == std::string::npos) {
            parts.push_back(save.substr(start));
            break;
        }
        parts.push_back(save.substr(start, pos - start));
        start = pos + 1;
    }
    for (size_t i = 0; i + 1 < parts.size(); i += 2) {
        if (parts[i] == want) {
            out = std::atof(parts[i + 1].c_str());
            return true;
        }
    }
    return false;
}

struct CopyResult {
    bool ok = false;
    GlitchSettings settings;
    std::string found;
};

CopyResult copyFromSelected(
    EditorUI* ui, LevelEditorLayer* editor, GlitchSettings current
) {
    CopyResult result;
    result.settings = current;
    if (!ui || !editor) return result;

    std::vector<GameObject*> selected;
    if (ui->m_selectedObjects && ui->m_selectedObjects->count() > 0) {
        for (auto obj : CCArrayExt<GameObject*, false>(ui->m_selectedObjects)) {
            if (obj) selected.push_back(obj);
        }
    } else if (ui->m_selectedObject) {
        selected.push_back(ui->m_selectedObject);
    }
    
    std::vector<std::string> found;
    for (auto obj : selected) {
        int id = obj->m_objectID;
        if (id != kGlitchTriggerID && id != kChromaticGlitchTriggerID &&
            id != kShakeTriggerID) {
            continue;
        }
        std::string save = obj->getSaveString(editor);
        float v = 0.f;
        if (id == kGlitchTriggerID) {
            if (getSaveProp(save, 176, v)) {
                result.settings.strength = std::clamp(v, 0.f, 2.f);
            }
            found.push_back("Glitch");
        } else if (id == kChromaticGlitchTriggerID) {
            if (getSaveProp(save, 176, v)) {
                result.settings.strength =
                    std::clamp(v / 0.8f, 0.f, 2.f);
            }
            if (getSaveProp(save, 180, v)) {
                result.settings.rgb = std::clamp(v, 0.f, 20.f);
            }
            if (getSaveProp(save, 191, v)) {
                result.settings.lineStrength = std::clamp(v, 0.f, 1.f);
            }
            found.push_back("Chromatic Glitch");
        } else { // Shake
            if (getSaveProp(save, 10, v)) {
                result.settings.duration = std::clamp(v, 0.1f, 2.f);
            }
            if (getSaveProp(save, 75, v)) {
                result.settings.shake = std::clamp(v, 0.f, 1.f);
            }
            found.push_back("Shake");
        }
    }
    if (found.empty()) return result;

    result.ok = true;
    for (size_t i = 0; i < found.size(); i++) {
        if (i > 0) result.found += " + ";
        result.found += found[i];
    }
    return result;
}

// One object in level-string format: "1,<id>,2,<x>,3,<y>,57,<group>,..."
std::string objectString(
    int objectID, float x, float y, int groupID,
    std::vector<std::pair<int, float>> const& props
) {
    std::string out = fmt::format(
        "1,{},2,{},3,{},57,{}", objectID, fmt(x), fmt(y), groupID
    );
    for (auto const& [key, value] : props) {
        out += fmt::format(",{},{}", key, fmt(value));
    }
    out += ";";
    return out;
}

float snapToGrid(float value) {
    return std::floor(value / kBlockSize) * kBlockSize + kBlockSize / 2.f;
}

// World position of the editor camera center, snapped to the grid.
CCPoint anchorPosition(LevelEditorLayer* editor) {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    CCPoint center = winSize / 2.f;
    if (auto layer = editor->m_objectLayer) {
        float scale = layer->getScale();
        if (scale > 0.01f) {
            center = (center - layer->getPosition()) / scale;
        }
    }
    return {snapToGrid(center.x), snapToGrid(center.y) + 4.f * kBlockSize};
}

// Places the glitch chain. Returns the marker group ID, or 0 on failure.
int applyGlitch(LevelEditorLayer* editor, GlitchSettings const& s) {
    if (!editor) return 0;

    int groupID = editor->getNextFreeGroupID({});
    if (groupID <= 0) return 0;

    auto anchor = anchorPosition(editor);
    float startX = anchor.x;
    float y = anchor.y;
    float offX = snapToGrid(startX + s.duration * kNormalSpeedUnitsPerSecond);
    if (offX <= startX) offX = startX + kBlockSize;

    float chromaStrength = s.strength * 0.8f;
    float speed = 1.f + s.strength * 0.5f;

    std::string objects;
    objects += objectString(kGlitchTriggerID, startX, y, groupID, {
        {10, 0.04f},
        {175, speed},
        {176, s.strength},
    });
    objects += objectString(kChromaticGlitchTriggerID, startX, y + kBlockSize, groupID, {
        {10, 0.04f},
        {175, speed},
        {176, chromaStrength},
        {180, s.rgb},
        {191, s.lineStrength},
    });
    objects += objectString(kShakeTriggerID, startX, y + 2.f * kBlockSize, groupID, {
        {10, s.duration},
        {75, s.shake},
    });
    objects += objectString(kGlitchTriggerID, offX, y, groupID, {
        {10, 0.05f},
        {176, 0.f},
    });
    objects += objectString(kChromaticGlitchTriggerID, offX, y + kBlockSize, groupID, {
        {10, 0.05f},
        {176, 0.f},
        {180, 0.f},
        {192, 1.f},
    });

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    editor->addToUndoList(
        UndoObject::createWithArray(created, UndoCommand::Paste), false
    );

    g_lastGroupID = groupID;
    g_lastEditor = editor;
    log::info(
        "CubeCut: placed glitch chain ({} objects, group {}, x {} -> {})",
        created->count(), groupID, startX, offX
    );
    return groupID;
}

// Places the camera zoom chain. Returns the marker group ID, or 0.
// Chain: one Zoom trigger at the camera center (zooms to `zoom` over
// `duration`), then a reset Zoom trigger (back to 1.0x over
// `returnSpeed`) placed duration + 0.5s later at 1x speed, so the zoom
// holds for half a second at its peak. Easing is left at the trigger
// default (keys 30/85 not set).
int applyCamera(LevelEditorLayer* editor, CameraSettings const& s) {
    if (!editor) return 0;

    int groupID = editor->getNextFreeGroupID({});
    if (groupID <= 0) return 0;

    auto anchor = anchorPosition(editor);
    float startX = anchor.x;
    float y = anchor.y;
    constexpr float kZoomHoldSeconds = 0.5f;
    float offX = snapToGrid(
        startX + (s.duration + kZoomHoldSeconds) * kNormalSpeedUnitsPerSecond
    );
    if (offX <= startX) offX = startX + kBlockSize;

    std::string objects;
    objects += objectString(kZoomTriggerID, startX, y, groupID, {
        {kZoomKeyTime, s.duration},
        {kZoomKeyValue, s.zoom},
    });
    objects += objectString(kZoomTriggerID, offX, y + kBlockSize, groupID, {
        {kZoomKeyTime, s.returnSpeed},
        {kZoomKeyValue, 1.f},
    });

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    editor->addToUndoList(
        UndoObject::createWithArray(created, UndoCommand::Paste), false
    );

    g_lastGroupID = groupID;
    g_lastEditor = editor;
    log::info(
        "CubeCut: placed zoom chain ({} objects, group {}, zoom {}, x {} -> {})",
        created->count(), groupID, s.zoom, startX, offX
    );
    return groupID;
}

// Places the camera rotate chain (v0.5.0). Returns the marker group
// ID, or 0. Chain: one Rotate trigger (2015) at the camera center
// (rotates to `angle` over `duration`, absolute angle: add = false,
// snap360 = false), then a reset Rotate trigger (back to 0 deg over
// `returnSpeed`) placed duration + 0.5s later at 1x speed, so the
// rotation holds for half a second at its peak.
int applyRotate(LevelEditorLayer* editor, RotateSettings const& s) {
    if (!editor) return 0;

    int groupID = editor->getNextFreeGroupID({});
    if (groupID <= 0) return 0;

    auto anchor = anchorPosition(editor);
    float startX = anchor.x;
    float y = anchor.y;
    constexpr float kRotateHoldSeconds = 0.5f;
    float offX = snapToGrid(
        startX + (s.duration + kRotateHoldSeconds) * kNormalSpeedUnitsPerSecond
    );
    if (offX <= startX) offX = startX + kBlockSize;

    std::string objects;
    objects += objectString(kRotateTriggerID, startX, y, groupID, {
        {kRotateKeyTime, s.duration},
        {kRotateKeyDegrees, s.angle},
        {kRotateKeyAdd, 0.f},
        {kRotateKeySnap360, 0.f},
    });
    objects += objectString(kRotateTriggerID, offX, y + kBlockSize, groupID, {
        {kRotateKeyTime, s.returnSpeed},
        {kRotateKeyDegrees, 0.f},
        {kRotateKeyAdd, 0.f},
        {kRotateKeySnap360, 0.f},
    });

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    editor->addToUndoList(
        UndoObject::createWithArray(created, UndoCommand::Paste), false
    );

    g_lastGroupID = groupID;
    g_lastEditor = editor;
    log::info(
        "CubeCut: placed rotate chain ({} objects, group {}, angle {}, x {} -> {})",
        created->count(), groupID, s.angle, startX, offX
    );
    return groupID;
}

// Places the camera offset chain (v0.5.0). Returns the marker group
// ID, or 0. Chain: one Offset trigger (1916) at the camera center
// (shifts the camera by offsetX/offsetY over `duration`), then a
// reset Offset trigger (back to 0, 0 over a fixed 0.5 s) placed
// duration + 0.5s later at 1x speed, so the offset holds for half a
// second at its peak. There is no return slider in Offset mode.
int applyOffset(LevelEditorLayer* editor, OffsetSettings const& s) {
    if (!editor) return 0;

    int groupID = editor->getNextFreeGroupID({});
    if (groupID <= 0) return 0;

    auto anchor = anchorPosition(editor);
    float startX = anchor.x;
    float y = anchor.y;
    constexpr float kOffsetHoldSeconds = 0.5f;
    constexpr float kOffsetResetSeconds = 0.5f;
    float offX = snapToGrid(
        startX + (s.duration + kOffsetHoldSeconds) * kNormalSpeedUnitsPerSecond
    );
    if (offX <= startX) offX = startX + kBlockSize;

    std::string objects;
    objects += objectString(kOffsetTriggerID, startX, y, groupID, {
        {kOffsetKeyTime, s.duration},
        {kOffsetKeyX, s.offsetX},
        {kOffsetKeyY, s.offsetY},
    });
    objects += objectString(kOffsetTriggerID, offX, y + kBlockSize, groupID, {
        {kOffsetKeyTime, kOffsetResetSeconds},
        {kOffsetKeyX, 0.f},
        {kOffsetKeyY, 0.f},
    });

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    editor->addToUndoList(
        UndoObject::createWithArray(created, UndoCommand::Paste), false
    );

    g_lastGroupID = groupID;
    g_lastEditor = editor;
    log::info(
        "CubeCut: placed offset chain ({} objects, group {}, x {} y {}, x {} -> {})",
        created->count(), groupID, s.offsetX, s.offsetY, startX, offX
    );
    return groupID;
}

// Places one Spawn trigger (v0.5.0). Returns the marker group ID, or
// 0. The trigger spawns the objects in `group` after `delay` seconds.
// One-shot: there is no reset trigger. The marker group is a fresh
// free Group ID, like every other chain, so Remove and undo work the
// same way; the spawned target group is the user-chosen one.
int applySpawn(LevelEditorLayer* editor, SpawnSettings const& s) {
    if (!editor) return 0;

    int groupID = editor->getNextFreeGroupID({});
    if (groupID <= 0) return 0;

    auto anchor = anchorPosition(editor);

    std::string objects;
    objects += objectString(kSpawnTriggerID, anchor.x, anchor.y, groupID, {
        {kSpawnKeyTarget, static_cast<float>(s.group)},
        {kSpawnKeyDelay, s.delay},
    });

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    editor->addToUndoList(
        UndoObject::createWithArray(created, UndoCommand::Paste), false
    );

    g_lastGroupID = groupID;
    g_lastEditor = editor;
    log::info(
        "CubeCut: placed spawn trigger (group {}, target group {}, delay {})",
        groupID, s.group, s.delay
    );
    return groupID;
}

// Places a whole scene (v0.6.0). Returns the marker group ID, or 0.
// Every step becomes one or more native triggers at
// X = anchor.x + at * 311 (speed 1x), snapped to the grid; steps
// sharing one `at` stack vertically (one 30-unit lane per trigger
// at that X), like the glitch chain. Auto-resets: zoom back to
// 1.0x, rotate back to 0 deg, offset back to 0, 0 (all 0.5 s after
// duration + 0.5 s hold, like the Camera tab), glitch off-chain
// (strength 0 + disable), TimeWarp back to 1.0x at at + duration.
// Move and Color steps do NOT auto-reset: the way back is an
// explicit reverse step in the file. Pulse auto-returns on its own.
// All scene triggers share one fresh free marker Group ID, so
// Remove deletes the whole scene at once.
int applyScene(LevelEditorLayer* editor, Scene const& scene) {
    if (!editor || scene.steps.empty()) return 0;

    int groupID = editor->getNextFreeGroupID({});
    if (groupID <= 0) return 0;

    auto anchor = anchorPosition(editor);
    float baseY = anchor.y;

    // Lanes: how many triggers already sit at a given snapped X.
    std::map<float, int> lanes;
    std::string objects;

    auto placeAt = [&](int objectID, float at,
                       std::vector<std::pair<int, float>> const& props) {
        float x = snapToGrid(anchor.x + at * kNormalSpeedUnitsPerSecond);
        int lane = lanes[x]++;
        objects += objectString(
            objectID, x, baseY + lane * kBlockSize, groupID, props
        );
    };

    constexpr float kSceneHoldSeconds = 0.5f;
    constexpr float kSceneResetSeconds = 0.5f;
    for (auto const& step : scene.steps) {
        if (step.type == "zoom") {
            placeAt(kZoomTriggerID, step.at, {
                {kZoomKeyTime, step.duration},
                {kZoomKeyValue, step.zoom},
            });
            placeAt(kZoomTriggerID,
                    step.at + step.duration + kSceneHoldSeconds, {
                {kZoomKeyTime, kSceneResetSeconds},
                {kZoomKeyValue, 1.f},
            });
        } else if (step.type == "rotate") {
            placeAt(kRotateTriggerID, step.at, {
                {kRotateKeyTime, step.duration},
                {kRotateKeyDegrees, step.degrees},
                {kRotateKeyAdd, 0.f},
                {kRotateKeySnap360, 0.f},
            });
            placeAt(kRotateTriggerID,
                    step.at + step.duration + kSceneHoldSeconds, {
                {kRotateKeyTime, kSceneResetSeconds},
                {kRotateKeyDegrees, 0.f},
                {kRotateKeyAdd, 0.f},
                {kRotateKeySnap360, 0.f},
            });
        } else if (step.type == "offset") {
            placeAt(kOffsetTriggerID, step.at, {
                {kOffsetKeyTime, step.duration},
                {kOffsetKeyX, std::round(step.x)},
                {kOffsetKeyY, std::round(step.y)},
            });
            placeAt(kOffsetTriggerID,
                    step.at + step.duration + kSceneHoldSeconds, {
                {kOffsetKeyTime, kSceneResetSeconds},
                {kOffsetKeyX, 0.f},
                {kOffsetKeyY, 0.f},
            });
        } else if (step.type == "glitch") {
            float chromaStrength = step.strength * 0.8f;
            float speed = 1.f + step.strength * 0.5f;
            float offAt = step.at + step.duration;
            placeAt(kGlitchTriggerID, step.at, {
                {10, 0.04f},
                {175, speed},
                {176, step.strength},
            });
            placeAt(kChromaticGlitchTriggerID, step.at, {
                {10, 0.04f},
                {175, speed},
                {176, chromaStrength},
                {180, step.rgb},
                {191, step.lineStrength},
            });
            placeAt(kShakeTriggerID, step.at, {
                {10, step.duration},
                {75, step.shake},
            });
            placeAt(kGlitchTriggerID, offAt, {
                {10, 0.05f},
                {176, 0.f},
            });
            placeAt(kChromaticGlitchTriggerID, offAt, {
                {10, 0.05f},
                {176, 0.f},
                {180, 0.f},
                {192, 1.f},
            });
        } else if (step.type == "move") {
            placeAt(kMoveTriggerID, step.at, {
                {kMoveKeyTime, step.duration},
                {kMoveKeyTarget, static_cast<float>(step.group)},
                {kMoveKeyX, std::round(step.x)},
                {kMoveKeyY, std::round(step.y)},
                {kMoveKeyEasing, static_cast<float>(step.easing)},
                {kMoveKeyRate, 1.f},
            });
        } else if (step.type == "color") {
            // Opacity (key 35, 0-1) is only written when the file
            // asks for less than full opacity; otherwise the
            // trigger default (fully opaque) applies.
            std::vector<std::pair<int, float>> props = {
                {kColorKeyTime, step.duration},
                {kColorKeyChannel, static_cast<float>(step.channel)},
                {7, static_cast<float>(step.r)},
                {8, static_cast<float>(step.g)},
                {9, static_cast<float>(step.b)},
            };
            if (step.opacity < 255.f) {
                props.push_back({35, step.opacity / 255.f});
            }
            placeAt(kColorTriggerID, step.at, props);
        } else if (step.type == "pulse") {
            placeAt(kPulseTriggerID, step.at, {
                {kPulseKeyTarget, static_cast<float>(step.target)},
                {kPulseKeyTargetType, static_cast<float>(step.targetType)},
                {kPulseKeyFadeIn, step.fadeIn},
                {kPulseKeyHold, step.hold},
                {kPulseKeyFadeOut, step.fadeOut},
                {7, static_cast<float>(step.r)},
                {8, static_cast<float>(step.g)},
                {9, static_cast<float>(step.b)},
            });
        } else if (step.type == "spawn") {
            placeAt(kSpawnTriggerID, step.at, {
                {kSpawnKeyTarget, static_cast<float>(step.group)},
                {kSpawnKeyDelay, step.delay},
            });
        } else if (step.type == "timewarp") {
            placeAt(kTimeWarpTriggerID, step.at, {
                {kTimeWarpKeyScale, step.scale},
            });
            placeAt(kTimeWarpTriggerID, step.at + step.duration, {
                {kTimeWarpKeyScale, 1.f},
            });
        } else if (step.type == "reset") {
            // Camera + TimeWarp back to normal at `at`. Move and
            // Color are NOT reset here: their way back is an
            // explicit reverse step in the file.
            placeAt(kZoomTriggerID, step.at, {
                {kZoomKeyTime, kSceneResetSeconds},
                {kZoomKeyValue, 1.f},
            });
            placeAt(kRotateTriggerID, step.at, {
                {kRotateKeyTime, kSceneResetSeconds},
                {kRotateKeyDegrees, 0.f},
                {kRotateKeyAdd, 0.f},
                {kRotateKeySnap360, 0.f},
            });
            placeAt(kOffsetTriggerID, step.at, {
                {kOffsetKeyTime, kSceneResetSeconds},
                {kOffsetKeyX, 0.f},
                {kOffsetKeyY, 0.f},
            });
            placeAt(kTimeWarpTriggerID, step.at, {
                {kTimeWarpKeyScale, 1.f},
            });
        }
    }

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    editor->addToUndoList(
        UndoObject::createWithArray(created, UndoCommand::Paste), false
    );

    g_lastGroupID = groupID;
    g_lastEditor = editor;
    log::info(
        "CubeCut: placed scene '{}' ({} objects, {} steps, group {})",
        scene.name, created->count(),
        static_cast<int>(scene.steps.size()), groupID
    );
    return groupID;
}

// Deletes exactly the objects carrying the last CubeCut marker group
// (glitch or camera chain, whichever was placed last).
// Returns how many objects were removed.
int removeLastChain(LevelEditorLayer* editor) {
    if (!editor || g_lastGroupID <= 0 || g_lastEditor != editor) return 0;

    auto all = editor->getAllObjects();
    if (!all) return 0;

    auto toRemove = CCArray::create();
    for (auto obj : CCArrayExt<GameObject*, false>(all)) {
        if (!obj) continue;
        for (int i = 0; i < 10; i++) {
            if (obj->getGroupID(i) == g_lastGroupID) {
                toRemove->addObject(obj);
                break;
            }
        }
    }
    if (toRemove->count() == 0) {
        g_lastGroupID = 0;
        return 0;
    }

    editor->addToUndoList(
        UndoObject::createWithArray(toRemove, UndoCommand::DeleteMulti), false
    );
    int removed = static_cast<int>(toRemove->count());
    for (auto obj : CCArrayExt<GameObject*, false>(toRemove)) {
        editor->removeObject(obj, true);
    }
    g_lastGroupID = 0;
    log::info("CubeCut: removed last chain ({} objects)", removed);
    return removed;
}

CCMenuItemSpriteExtra* textButton(
    char const* text, int width, char const* bg, float scale,
    CCObject* target, SEL_MenuHandler selector
) {
    auto spr = ButtonSprite::create(text, width, true, "bigFont.fnt", bg, 28.f, scale);
    return CCMenuItemSpriteExtra::create(spr, target, selector);
}

// --- Tabbed panel ---
//
// Layout (Popup 440x300, local coords, origin bottom-left):
//   * Square preview: left, 120x120 at (18, 158), top clears title.
//   * Tabs: smaller column on the right edge, x ~410, y 228/188/148
//     (v0.4.1: staggered between the preset/slider rows, so they no
//     longer sit on the preset rows) and y 108 for the v0.5.0 Spawn
//     tab. Button 52x24, scale 0.42.
//   * Content area: x 150..380. Sliders centered x 295, scale 0.7
//     (v0.4.1: moved right so the track clears the short labels
//     "STR"/"DUR"/"SHAKE"/"RGB" at x 152). Each tab is a CCNode with
//     CCMenu; only the active tab's node is visible, so switching tabs
//     is a visibility flip, no rebuilding (except the file list, which
//     rescans Downloads every time the File tab opens).
//   * Bottom buttons: y 32 on every tab.
//   * Theme (v0.4.1): dark navy backing over the whole popup at z 1
//     (see buildTheme()), cyan border + magenta line under the title;
//     title and close button lifted to z 10; content nodes are z 5,
//     menus z 10, so nothing else needs a z-order change.
enum Tab { kTabGlitch = 0, kTabCamera = 1, kTabFile = 2, kTabSpawn = 3 };

// Camera tab effect mode (v0.5.0): Zoom (v0.4.0), Rotate, Offset.
enum CamMode { kCamModeZoom = 0, kCamModeRotate = 1, kCamModeOffset = 2 };

class CubeCutPopup : public Popup {
protected:
    LevelEditorLayer* m_editor = nullptr;
    EditorUI* m_editorUI = nullptr;
    int m_tab = kTabGlitch;

    GlitchSettings m_settings = kPresets[1].settings; // Drop
    int m_presetIndex = 1;
    // Camera tab: one settings struct + preset index per mode; the
    // mode keeps its own values when switching between Zoom/Rotate/
    // Offset, so nothing is lost.
    int m_camMode = kCamModeZoom;
    CameraSettings m_camSettings = kCamPresets[0].settings; // Smooth
    int m_camPresetIndex = 0;
    RotateSettings m_rotateSettings = kRotatePresets[0].settings; // Tilt 15
    int m_rotatePresetIndex = 0;
    OffsetSettings m_offsetSettings = kOffsetPresets[0].settings; // Shift Left
    int m_offsetPresetIndex = 0;

    // Spawn tab settings.
    SpawnSettings m_spawnSettings{1, 0.f};

    CCNode* m_glitchContent = nullptr;
    CCNode* m_cameraContent = nullptr;
    CCNode* m_fileContent = nullptr;
    CCNode* m_spawnContent = nullptr;
    std::vector<ButtonSprite*> m_tabSprites;

    Slider* m_strengthSlider = nullptr;
    Slider* m_durationSlider = nullptr;
    Slider* m_shakeSlider = nullptr;
    Slider* m_rgbSlider = nullptr;
    CCLabelBMFont* m_valueLabel = nullptr;
    std::vector<ButtonSprite*> m_presetSprites;

    // The three camera sliders are shared slots: slider 1 is ZOOM /
    // ANGLE / X, slider 2 is DUR / DUR / Y, slider 3 is RETURN /
    // RETURN / DUR, depending on the active camera mode. The labels
    // are updated by refreshCamMode().
    Slider* m_zoomSlider = nullptr;
    Slider* m_camDurationSlider = nullptr;
    Slider* m_returnSlider = nullptr;
    CCLabelBMFont* m_camLabel1 = nullptr;
    CCLabelBMFont* m_camLabel2 = nullptr;
    CCLabelBMFont* m_camLabel3 = nullptr;
    CCLabelBMFont* m_camValueLabel = nullptr;
    CCLabelBMFont* m_camNoteLabel = nullptr;
    std::vector<ButtonSprite*> m_camModeSprites;
    std::vector<CCMenuItemSpriteExtra*> m_zoomPresetBtns;
    std::vector<CCMenuItemSpriteExtra*> m_rotatePresetBtns;
    std::vector<CCMenuItemSpriteExtra*> m_offsetPresetBtns;

    // Spawn tab controls.
    Slider* m_groupSlider = nullptr;
    Slider* m_delaySlider = nullptr;
    CCLabelBMFont* m_spawnValueLabel = nullptr;

    // File tab: scanned *.cubecut / *.json paths in Downloads.
    CCNode* m_fileListNode = nullptr;
    CCLabelBMFont* m_fileStatusLabel = nullptr;
    std::vector<std::string> m_filePaths;

    // Square live preview (left side, always visible).
    CCNode* m_previewNode = nullptr;
    CCPoint m_previewBasePos = {18.f, 158.f};
    std::vector<CCLayerColor*> m_previewSlices;
    std::vector<CCLayerColor*> m_previewGhostsCyan;
    std::vector<CCLayerColor*> m_previewGhostsMagenta;
    // Camera-mode zoom frame: 4 thin bars forming a rectangle whose
    // size is 110 / zoomFactor, i.e. the visible area at that zoom.
    CCLayerColor* m_frameBars[4] = {nullptr, nullptr, nullptr, nullptr};
    CCLabelBMFont* m_zoomLabel = nullptr;
    float m_previewTime = 0.f;

    ~CubeCutPopup() override {
        g_popupOpen = false;
    }

    bool init(LevelEditorLayer* editor, EditorUI* editorUI) {
        if (!Popup::init(440.f, 300.f)) return false;
        m_editor = editor;
        m_editorUI = editorUI;
        g_popupOpen = true;
        this->setTitle("CubeCut - Glitch");

        buildTheme();
        buildPreview();
        buildTabs();

        m_glitchContent = buildGlitchContent();
        m_cameraContent = buildCameraContent();
        m_fileContent = buildFileContent();
        m_spawnContent = buildSpawnContent();
        m_mainLayer->addChild(m_glitchContent, 5);
        m_mainLayer->addChild(m_cameraContent, 5);
        m_mainLayer->addChild(m_fileContent, 5);
        m_mainLayer->addChild(m_spawnContent, 5);

        this->scheduleUpdate();
        switchTab(kTabGlitch);
        refreshFromSettings();
        refreshCamMode();
        refreshSpawnFromSettings();
        return true;
    }

    // --- Dark neon theme (v0.4.1 redesign) ---
    //
    // The brown GD popup background (Popup::m_bgSprite, a NineSlice)
    // has no public recolor API in Geode 6.1.0, so the theme is a dark
    // navy CCLayerColor covering the whole 440x300 popup, drawn above
    // the brown background but below all mod content (z 1; content
    // nodes are z 5, menus z 10). A thin cyan border frames the panel
    // and a magenta line sits under the title. The Popup-owned title
    // and close button live at z 0 (Popup::setTitle / init add them to
    // m_mainLayer at the default z-order), so they are lifted to
    // z 10 here - and again in switchTab(), in case setTitle ever
    // recreates the title label. This uses only CCLayerColor and
    // CCNode::setZOrder, both already used elsewhere in this file;
    // the only assumption is that m_title / m_closeBtn are direct
    // children of m_mainLayer (per the Geode 6.1.0 Popup docs), which
    // the phone test will confirm visually: if the title or the X
    // button ever hides behind the dark panel, the z-order lift is
    // what needs revisiting - nothing else in the theme depends on it.
    void buildTheme() {
        auto bg = CCLayerColor::create(kThemePanelBg, 440.f, 300.f);
        bg->setAnchorPoint({0.f, 0.f});
        bg->setPosition({0.f, 0.f});
        m_mainLayer->addChild(bg, 1);

        // Cyan border frame (2px strips around the panel edges).
        auto top = CCLayerColor::create(ccc4(0, 220, 255, 255), 440.f, 2.f);
        top->setAnchorPoint({0.f, 0.f});
        top->setPosition({0.f, 298.f});
        m_mainLayer->addChild(top, 2);
        auto bottom = CCLayerColor::create(ccc4(0, 220, 255, 255), 440.f, 2.f);
        bottom->setAnchorPoint({0.f, 0.f});
        bottom->setPosition({0.f, 0.f});
        m_mainLayer->addChild(bottom, 2);
        auto left = CCLayerColor::create(ccc4(0, 220, 255, 255), 2.f, 300.f);
        left->setAnchorPoint({0.f, 0.f});
        left->setPosition({0.f, 0.f});
        m_mainLayer->addChild(left, 2);
        auto right = CCLayerColor::create(ccc4(0, 220, 255, 255), 2.f, 300.f);
        right->setAnchorPoint({0.f, 0.f});
        right->setPosition({438.f, 0.f});
        m_mainLayer->addChild(right, 2);

        // Magenta accent line under the title, right of the preview
        // (preview ends at x 138; preset rows start below y 258).
        auto accent = CCLayerColor::create(ccc4(255, 0, 200, 255), 280.f, 2.f);
        accent->setAnchorPoint({0.f, 0.f});
        accent->setPosition({150.f, 272.f});
        m_mainLayer->addChild(accent, 2);

        // Keep the Popup-owned title and close button above the backing.
        if (m_title) m_title->setZOrder(10);
        if (m_closeBtn) m_closeBtn->setZOrder(10);
    }

    // --- Square preview (120x120, left side) ---
    void buildPreview() {
        m_previewNode = CCNode::create();
        m_previewNode->setPosition(m_previewBasePos);
        m_mainLayer->addChild(m_previewNode, 5);

        // Cyan frame around the preview (2px rim): added first, so the
        // sky covers its center and only the rim shows.
        auto frame = CCLayerColor::create(ccc4(0, 220, 255, 255), 124.f, 124.f);
        frame->setAnchorPoint({0.f, 0.f});
        frame->setPosition({-2.f, -2.f});
        m_previewNode->addChild(frame, 0);

        // All preview layers use anchor (0,0), so setPosition is the
        // bottom-left corner (same convention as the v0.3.0 strip).
        // Sky deepened to logo dark navy for the v0.4.1 theme.
        auto sky = CCLayerColor::create(ccc4(18, 28, 72, 255), 120.f, 120.f);
        sky->setAnchorPoint({0.f, 0.f});
        sky->setPosition({0.f, 0.f});
        m_previewNode->addChild(sky, 0);

        auto ground = CCLayerColor::create(ccc4(64, 168, 84, 255), 120.f, 10.f);
        ground->setAnchorPoint({0.f, 0.f});
        ground->setPosition({0.f, 0.f});
        m_previewNode->addChild(ground, 1);

        auto block1 = CCLayerColor::create(ccc4(90, 110, 190, 255), 18.f, 14.f);
        block1->setAnchorPoint({0.f, 0.f});
        block1->setPosition({12.f, 10.f});
        m_previewNode->addChild(block1, 1);
        auto block2 = CCLayerColor::create(ccc4(90, 110, 190, 255), 18.f, 10.f);
        block2->setAnchorPoint({0.f, 0.f});
        block2->setPosition({88.f, 10.f});
        m_previewNode->addChild(block2, 1);

        // Cube: 26x24, three 8-high slices at y 45/53/61, x 47.
        constexpr float kCubeX = 47.f;
        for (int i = 0; i < 3; i++) {
            float sliceY = 45.f + i * 8.f;
            auto ghostC = CCLayerColor::create(ccc4(0, 220, 255, 255), 26.f, 8.f);
            ghostC->setAnchorPoint({0.f, 0.f});
            ghostC->setOpacity(110);
            ghostC->setPosition({kCubeX, sliceY});
            m_previewNode->addChild(ghostC, 2);
            m_previewGhostsCyan.push_back(ghostC);

            auto ghostM = CCLayerColor::create(ccc4(255, 0, 200, 255), 26.f, 8.f);
            ghostM->setAnchorPoint({0.f, 0.f});
            ghostM->setOpacity(110);
            ghostM->setPosition({kCubeX, sliceY});
            m_previewNode->addChild(ghostM, 2);
            m_previewGhostsMagenta.push_back(ghostM);

            auto slice = CCLayerColor::create(ccc4(255, 205, 0, 255), 26.f, 8.f);
            slice->setAnchorPoint({0.f, 0.f});
            slice->setPosition({kCubeX, sliceY});
            m_previewNode->addChild(slice, 3);
            m_previewSlices.push_back(slice);
        }

        // Zoom frame bars (camera mode): base size 140, scaled per frame.
        // Horizontal bars are 140x2, vertical bars 2x140.
        m_frameBars[0] = CCLayerColor::create(ccc4(255, 255, 255, 255), 140.f, 2.f);
        m_frameBars[1] = CCLayerColor::create(ccc4(255, 255, 255, 255), 140.f, 2.f);
        m_frameBars[2] = CCLayerColor::create(ccc4(255, 255, 255, 255), 2.f, 140.f);
        m_frameBars[3] = CCLayerColor::create(ccc4(255, 255, 255, 255), 2.f, 140.f);
        for (int i = 0; i < 4; i++) {
            m_frameBars[i]->setAnchorPoint({0.f, 0.f});
            m_frameBars[i]->setVisible(false);
            m_previewNode->addChild(m_frameBars[i], 4);
        }

        m_zoomLabel = CCLabelBMFont::create("x1.25", "bigFont.fnt");
        m_zoomLabel->setScale(0.4f);
        m_zoomLabel->setPosition({60.f, 104.f});
        m_zoomLabel->setVisible(false);
        m_previewNode->addChild(m_zoomLabel, 4);
    }

    // --- Tab buttons (vertical column, right edge) ---
    void buildTabs() {
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);
        char const* names[] = {"Glitch", "Camera", "File", "Spawn"};
        for (int i = 0; i < 4; i++) {
            auto spr = ButtonSprite::create(
                names[i], 52, true, "bigFont.fnt",
                "GJ_button_04.png", 24.f, 0.42f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onTab)
            );
            btn->setTag(i);
            btn->setPosition({410.f, 228.f - i * 40.f});
            menu->addChild(btn);
            m_tabSprites.push_back(spr);
        }
    }

    CCNode* newContentNode(CCMenu*& menuOut) {
        auto node = CCNode::create();
        node->setPosition({0.f, 0.f});
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        node->addChild(menu, 10);
        menuOut = menu;
        return node;
    }

    // --- Glitch tab content ---
    CCNode* buildGlitchContent() {
        CCMenu* menu = nullptr;
        auto node = newContentNode(menu);

        // Presets: two rows of three, y 245 / 215, centers 185/260/335.
        constexpr int kPresetButtons = kPresetCount + 1;
        for (int i = 0; i < kPresetButtons; i++) {
            char const* name =
                i < kPresetCount ? kPresets[i].name : "Custom";
            auto spr = ButtonSprite::create(
                name, 62, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.4f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onPreset)
            );
            btn->setTag(i);
            int row = i / 3, col = i % 3;
            btn->setPosition({185.f + col * 75.f, 245.f - row * 30.f});
            menu->addChild(btn);
            m_presetSprites.push_back(spr);
        }

        struct Row {
            char const* label;
            Slider** slot;
            SEL_MenuHandler selector;
        };
        Row rows[] = {
            {"STR",      &m_strengthSlider, menu_selector(CubeCutPopup::onStrength)},
            {"DUR",      &m_durationSlider, menu_selector(CubeCutPopup::onDuration)},
            {"SHAKE",    &m_shakeSlider,    menu_selector(CubeCutPopup::onShake)},
            {"RGB",      &m_rgbSlider,      menu_selector(CubeCutPopup::onRGB)},
        };
        float rowY = 180.f;
        for (auto const& row : rows) {
            auto label = CCLabelBMFont::create(row.label, "bigFont.fnt");
            label->setScale(0.5f);
            label->setColor(kThemeCyan);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({152.f, rowY});
            node->addChild(label);

            auto slider = Slider::create(this, row.selector, 0.7f);
            slider->setPosition({295.f, rowY});
            node->addChild(slider);
            *row.slot = slider;
            rowY -= 25.f;
        }

        m_valueLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_valueLabel->setScale(0.85f);
        m_valueLabel->setColor(kThemeLightCyan);
        m_valueLabel->setPosition({262.f, 78.f});
        node->addChild(m_valueLabel);

        struct Btn {
            char const* label;
            char const* bg;
            SEL_MenuHandler selector;
        };
        Btn btns[] = {
            {"Apply",  "GJ_button_01.png", menu_selector(CubeCutPopup::onApplyGlitch)},
            {"Remove", "GJ_button_04.png", menu_selector(CubeCutPopup::onRemoveLast)},
            {"Cancel", "GJ_button_04.png", menu_selector(CubeCutPopup::onCancel)},
        };
        for (int i = 0; i < 3; i++) {
            auto btn = textButton(
                btns[i].label, 70, btns[i].bg, 0.55f,
                this, btns[i].selector
            );
            btn->setPosition({185.f + i * 77.f, 32.f});
            menu->addChild(btn);
        }
        return node;
    }

    // --- Camera tab content ---
    //
    // Layout (v0.5.0): mode selector row at y 245 (Zoom / Rotate /
    // Offset), preset row at y 215 (one row per mode, only the active
    // mode's row is visible), three shared sliders at y 180/153/126
    // whose labels and meaning follow the mode:
    //   Zoom:   ZOOM 0.5..2.0x / DUR 0.1..1.5 s / RETURN 0.1..1.5 s
    //   Rotate: ANGLE -180..180 deg / DUR / RETURN
    //   Offset: X -300..300 / Y -300..300 / DUR (no return slider;
    //           the reset returns to 0, 0 over a fixed 0.5 s)
    // Value label at y 95, note at y 70, buttons at y 32.
    CCNode* buildCameraContent() {
        CCMenu* menu = nullptr;
        auto node = newContentNode(menu);

        // Mode selector: Zoom / Rotate / Offset, y 245.
        char const* modes[] = {"Zoom", "Rotate", "Offset"};
        for (int i = 0; i < 3; i++) {
            auto spr = ButtonSprite::create(
                modes[i], 62, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.4f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onCamMode)
            );
            btn->setTag(i);
            btn->setPosition({185.f + i * 75.f, 245.f});
            menu->addChild(btn);
            m_camModeSprites.push_back(spr);
        }

        // Zoom presets (v0.4.0 behaviour), y 215.
        for (int i = 0; i < kCamPresetCount; i++) {
            auto spr = ButtonSprite::create(
                kCamPresets[i].name, 52, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.38f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onCamPreset)
            );
            btn->setTag(i);
            btn->setPosition({172.f + i * 55.f, 215.f});
            menu->addChild(btn);
            m_zoomPresetBtns.push_back(btn);
        }

        // Rotate presets, y 215 (same row, hidden unless Rotate mode).
        for (int i = 0; i < kRotatePresetCount; i++) {
            auto spr = ButtonSprite::create(
                kRotatePresets[i].name, 62, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.4f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onCamPreset)
            );
            btn->setTag(i);
            btn->setPosition({185.f + i * 75.f, 215.f});
            menu->addChild(btn);
            m_rotatePresetBtns.push_back(btn);
        }

        // Offset presets, y 215 (same row, hidden unless Offset mode).
        // Slightly smaller text so "Shift Left" fits the 62-wide button.
        for (int i = 0; i < kOffsetPresetCount; i++) {
            auto spr = ButtonSprite::create(
                kOffsetPresets[i].name, 62, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.36f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onCamPreset)
            );
            btn->setTag(i);
            btn->setPosition({185.f + i * 75.f, 215.f});
            menu->addChild(btn);
            m_offsetPresetBtns.push_back(btn);
        }

        struct Row {
            char const* label;
            Slider** slot;
            SEL_MenuHandler selector;
            CCLabelBMFont** labelSlot;
        };
        Row rows[] = {
            {"ZOOM",   &m_zoomSlider,        menu_selector(CubeCutPopup::onCamSlider1), &m_camLabel1},
            {"DUR",    &m_camDurationSlider, menu_selector(CubeCutPopup::onCamSlider2), &m_camLabel2},
            {"RETURN", &m_returnSlider,      menu_selector(CubeCutPopup::onCamSlider3), &m_camLabel3},
        };
        float rowY = 180.f;
        for (auto const& row : rows) {
            auto label = CCLabelBMFont::create(row.label, "bigFont.fnt");
            label->setScale(0.5f);
            label->setColor(kThemeCyan);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({152.f, rowY});
            node->addChild(label);
            *row.labelSlot = label;

            auto slider = Slider::create(this, row.selector, 0.7f);
            slider->setPosition({295.f, rowY});
            node->addChild(slider);
            *row.slot = slider;
            rowY -= 27.f;
        }

        m_camValueLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_camValueLabel->setScale(0.85f);
        m_camValueLabel->setColor(kThemeLightCyan);
        m_camValueLabel->setPosition({262.f, 95.f});
        node->addChild(m_camValueLabel);

        m_camNoteLabel = CCLabelBMFont::create(
            "Zoom resets to 1.0x after the effect.", "chatFont.fnt"
        );
        m_camNoteLabel->setScale(0.65f);
        m_camNoteLabel->setPosition({262.f, 70.f});
        node->addChild(m_camNoteLabel);

        struct Btn {
            char const* label;
            char const* bg;
            SEL_MenuHandler selector;
        };
        Btn btns[] = {
            {"Apply",  "GJ_button_01.png", menu_selector(CubeCutPopup::onApplyCamera)},
            {"Remove", "GJ_button_04.png", menu_selector(CubeCutPopup::onRemoveLast)},
            {"Cancel", "GJ_button_04.png", menu_selector(CubeCutPopup::onCancel)},
        };
        for (int i = 0; i < 3; i++) {
            auto btn = textButton(
                btns[i].label, 70, btns[i].bg, 0.55f,
                this, btns[i].selector
            );
            btn->setPosition({185.f + i * 77.f, 32.f});
            menu->addChild(btn);
        }
        return node;
    }

    // --- File tab content ---
    CCNode* buildFileContent() {
        CCMenu* menu = nullptr;
        auto node = newContentNode(menu);

        auto title = CCLabelBMFont::create(
            "Effect files in Downloads:", "bigFont.fnt"
        );
        title->setScale(0.5f);
        title->setColor(kThemeCyan);
        title->setAnchorPoint({0.f, 0.5f});
        title->setPosition({152.f, 250.f});
        node->addChild(title);

        m_fileListNode = CCNode::create();
        m_fileListNode->setPosition({0.f, 0.f});
        node->addChild(m_fileListNode, 5);

        m_fileStatusLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_fileStatusLabel->setScale(0.75f);
        m_fileStatusLabel->setColor(kThemeLightCyan);
        m_fileStatusLabel->setPosition({262.f, 72.f});
        node->addChild(m_fileStatusLabel);

        struct Btn {
            char const* label;
            char const* bg;
            SEL_MenuHandler selector;
        };
        Btn btns[] = {
            {"Import", "GJ_button_04.png", menu_selector(CubeCutPopup::onImportFixed)},
            {"Copy",   "GJ_button_04.png", menu_selector(CubeCutPopup::onCopy)},
            {"Remove", "GJ_button_04.png", menu_selector(CubeCutPopup::onRemoveLast)},
            {"Cancel", "GJ_button_04.png", menu_selector(CubeCutPopup::onCancel)},
        };
        for (int i = 0; i < 4; i++) {
            auto btn = textButton(
                btns[i].label, 58, btns[i].bg, 0.55f,
                this, btns[i].selector
            );
            btn->setPosition({165.f + i * 67.f, 32.f});
            menu->addChild(btn);
        }
        return node;
    }

    // --- Spawn tab content (v0.5.0) ---
    //
    // Two sliders: GROUP (1..999, integer target group) and DELAY
    // (0..3 s). Apply places one Spawn trigger (1268) at the camera
    // center; it is one-shot, so there is no reset trigger. Same
    // marker Group ID + Paste undo as every other chain, so Remove
    // and undo work the same way.
    CCNode* buildSpawnContent() {
        CCMenu* menu = nullptr;
        auto node = newContentNode(menu);

        struct Row {
            char const* label;
            Slider** slot;
            SEL_MenuHandler selector;
        };
        Row rows[] = {
            {"GROUP", &m_groupSlider, menu_selector(CubeCutPopup::onSpawnGroup)},
            {"DELAY", &m_delaySlider, menu_selector(CubeCutPopup::onSpawnDelay)},
        };
        float rowY = 195.f;
        for (auto const& row : rows) {
            auto label = CCLabelBMFont::create(row.label, "bigFont.fnt");
            label->setScale(0.5f);
            label->setColor(kThemeCyan);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({152.f, rowY});
            node->addChild(label);

            auto slider = Slider::create(this, row.selector, 0.7f);
            slider->setPosition({295.f, rowY});
            node->addChild(slider);
            *row.slot = slider;
            rowY -= 27.f;
        }

        m_spawnValueLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_spawnValueLabel->setScale(0.85f);
        m_spawnValueLabel->setColor(kThemeLightCyan);
        m_spawnValueLabel->setPosition({262.f, 130.f});
        node->addChild(m_spawnValueLabel);

        auto note = CCLabelBMFont::create(
            "Spawns the objects in Group N after the delay.", "chatFont.fnt"
        );
        note->setScale(0.65f);
        note->setPosition({262.f, 104.f});
        node->addChild(note);

        struct Btn {
            char const* label;
            char const* bg;
            SEL_MenuHandler selector;
        };
        Btn btns[] = {
            {"Apply",  "GJ_button_01.png", menu_selector(CubeCutPopup::onApplySpawn)},
            {"Remove", "GJ_button_04.png", menu_selector(CubeCutPopup::onRemoveLast)},
            {"Cancel", "GJ_button_04.png", menu_selector(CubeCutPopup::onCancel)},
        };
        for (int i = 0; i < 3; i++) {
            auto btn = textButton(
                btns[i].label, 70, btns[i].bg, 0.55f,
                this, btns[i].selector
            );
            btn->setPosition({185.f + i * 77.f, 32.f});
            menu->addChild(btn);
        }
        return node;
    }

    // Rebuilds the file list from Downloads (first 5 files, sorted).
    void refreshFileList() {
        if (!m_fileListNode) return;
        m_fileListNode->removeAllChildren();
        m_filePaths = scanDownloadFiles();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_fileListNode->addChild(menu, 10);

        size_t shown = std::min<size_t>(m_filePaths.size(), 5);
        for (size_t i = 0; i < shown; i++) {
            std::string name =
                std::filesystem::path(m_filePaths[i]).filename().string();
            if (name.size() > 26) name = name.substr(0, 23) + "...";
            auto spr = ButtonSprite::create(
                name.c_str(), 220, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.5f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onFileSelect)
            );
            btn->setTag(static_cast<int>(i));
            btn->setPosition({262.f, 220.f - i * 30.f});
            menu->addChild(btn);
        }

        if (m_filePaths.empty()) {
            m_fileStatusLabel->setString(
                "No .cubecut files in Downloads.\n"
                "Import tries cubecut-effect.cubecut."
            );
        } else if (m_filePaths.size() > shown) {
            m_fileStatusLabel->setString(fmt::format(
                "{} files found, showing first 5. Tap one to load it.",
                static_cast<int>(m_filePaths.size())
            ).c_str());
        } else {
            m_fileStatusLabel->setString(fmt::format(
                "{} file(s) found. Tap one to load it.",
                static_cast<int>(m_filePaths.size())
            ).c_str());
        }
    }

    void switchTab(int tab) {
        m_tab = tab;
        if (m_glitchContent) m_glitchContent->setVisible(tab == kTabGlitch);
        if (m_cameraContent) m_cameraContent->setVisible(tab == kTabCamera);
        if (m_fileContent) m_fileContent->setVisible(tab == kTabFile);
        if (m_spawnContent) m_spawnContent->setVisible(tab == kTabSpawn);
        char const* titles[] = {
            "CubeCut - Glitch", "CubeCut - Camera", "CubeCut - File",
            "CubeCut - Spawn"
        };
        this->setTitle(titles[tab]);
        // setTitle may recreate the title label at the default
        // z-order; keep it above the dark theme backing (see
        // buildTheme()).
        if (m_title) m_title->setZOrder(10);
        for (size_t i = 0; i < m_tabSprites.size(); i++) {
            m_tabSprites[i]->setColor(
                static_cast<int>(i) == tab
                    ? ccColor3B{120, 255, 120}
                    : ccColor3B{255, 255, 255}
            );
        }
        if (tab == kTabFile) refreshFileList();
    }

    void onTab(CCObject* sender) {
        int tab = sender->getTag();
        if (tab >= 0 && tab <= 3) switchTab(tab);
    }

    // Animates the square preview. Glitch mode: slice offsets / RGB
    // ghost separation scale with Strength/RGB, shake with Shake
    // (same math as v0.3.0, rescaled to the 120x120 square). Camera
    // mode: the animation follows the active mode - Zoom cycles the
    // white frame in -> hold -> back, Rotate rotates the whole
    // preview node to the angle and back, Offset shifts the white
    // frame by the (scaled down) X/Y offset and back - so the user
    // sees the timing before applying.
    void update(float dt) override {
        Popup::update(dt);
        if (!m_previewNode || m_previewSlices.size() < 3) return;
        m_previewTime += dt;
        float t = m_previewTime;

        bool camMode = m_tab == kTabCamera;
        bool zoomMode = camMode && m_camMode == kCamModeZoom;
        bool offsetMode = camMode && m_camMode == kCamModeOffset;
        // The white frame is the zoom frame in Zoom mode and the
        // shifted camera frame in Offset mode; hidden in Rotate mode,
        // where the whole preview node rotates instead.
        for (int i = 0; i < 4; i++) {
            if (m_frameBars[i]) {
                m_frameBars[i]->setVisible(zoomMode || offsetMode);
            }
        }
        if (m_zoomLabel) m_zoomLabel->setVisible(zoomMode);

        if (camMode) {
            // The glitch shake may have moved the preview node; the
            // camera modes always start from the base position.
            m_previewNode->setPosition(m_previewBasePos);
            if (zoomMode) {
                m_previewNode->setRotation(0.f);
                // Zoom cycle: in (duration) -> hold (0.5s) -> back (return).
                float cycle = m_camSettings.duration + 0.5f
                    + m_camSettings.returnSpeed;
                if (cycle < 0.1f) cycle = 0.1f;
                float phase = std::fmod(t, cycle);
                float zoomFactor = m_camSettings.zoom;
                if (phase < m_camSettings.duration) {
                    float f = phase / std::max(m_camSettings.duration, 0.01f);
                    zoomFactor = 1.f + (m_camSettings.zoom - 1.f) * f;
                } else if (phase < m_camSettings.duration + 0.5f) {
                    zoomFactor = m_camSettings.zoom;
                } else {
                    float f = (phase - m_camSettings.duration - 0.5f)
                        / std::max(m_camSettings.returnSpeed, 0.01f);
                    zoomFactor = m_camSettings.zoom
                        + (1.f - m_camSettings.zoom) * std::clamp(f, 0.f, 1.f);
                }
                float w = std::clamp(110.f / zoomFactor, 40.f, 140.f);
                float h = std::clamp(110.f / zoomFactor, 40.f, 140.f);
                // Bars are 140 long with anchor (0,0); scale them to the
                // frame size and place them by bottom-left corner.
                m_frameBars[0]->setScaleX(w / 140.f); // top
                m_frameBars[0]->setPosition({60.f - w / 2.f, 60.f + h / 2.f - 2.f});
                m_frameBars[1]->setScaleX(w / 140.f); // bottom
                m_frameBars[1]->setPosition({60.f - w / 2.f, 60.f - h / 2.f});
                m_frameBars[2]->setScaleY(h / 140.f); // left
                m_frameBars[2]->setPosition({60.f - w / 2.f, 60.f - h / 2.f});
                m_frameBars[3]->setScaleY(h / 140.f); // right
                m_frameBars[3]->setPosition({60.f + w / 2.f - 2.f, 60.f - h / 2.f});
                return;
            }
            if (m_camMode == kCamModeRotate) {
                // Rotate cycle: to angle (duration) -> hold (0.5s) ->
                // back to 0 (return). The whole preview node rotates,
                // like the camera would.
                float cycle = m_rotateSettings.duration + 0.5f
                    + m_rotateSettings.returnSpeed;
                if (cycle < 0.1f) cycle = 0.1f;
                float phase = std::fmod(t, cycle);
                float angle = m_rotateSettings.angle;
                if (phase < m_rotateSettings.duration) {
                    float f = phase / std::max(m_rotateSettings.duration, 0.01f);
                    angle = m_rotateSettings.angle * f;
                } else if (phase < m_rotateSettings.duration + 0.5f) {
                    angle = m_rotateSettings.angle;
                } else {
                    float f = (phase - m_rotateSettings.duration - 0.5f)
                        / std::max(m_rotateSettings.returnSpeed, 0.01f);
                    angle = m_rotateSettings.angle
                        * (1.f - std::clamp(f, 0.f, 1.f));
                }
                m_previewNode->setRotation(angle);
                return;
            }
            // Offset mode: the fixed 110x110 frame cycles to the
            // offset (duration) -> hold (0.5s) -> back (0.5s).
            // Offsets are scaled down by 10 so +/-300 units fits the
            // 120x120 preview (at most +/-30 px).
            m_previewNode->setRotation(0.f);
            float cycle = m_offsetSettings.duration + 1.0f;
            if (cycle < 0.1f) cycle = 0.1f;
            float phase = std::fmod(t, cycle);
            float fx = 0.f, fy = 0.f;
            if (phase < m_offsetSettings.duration) {
                float f = phase / std::max(m_offsetSettings.duration, 0.01f);
                fx = m_offsetSettings.offsetX * 0.1f * f;
                fy = m_offsetSettings.offsetY * 0.1f * f;
            } else if (phase < m_offsetSettings.duration + 0.5f) {
                fx = m_offsetSettings.offsetX * 0.1f;
                fy = m_offsetSettings.offsetY * 0.1f;
            } else {
                float f = (phase - m_offsetSettings.duration - 0.5f) / 0.5f;
                float k = 1.f - std::clamp(f, 0.f, 1.f);
                fx = m_offsetSettings.offsetX * 0.1f * k;
                fy = m_offsetSettings.offsetY * 0.1f * k;
            }
            float w = 110.f, h = 110.f;
            m_frameBars[0]->setScaleX(w / 140.f); // top
            m_frameBars[0]->setPosition({60.f - w / 2.f + fx, 60.f + h / 2.f - 2.f + fy});
            m_frameBars[1]->setScaleX(w / 140.f); // bottom
            m_frameBars[1]->setPosition({60.f - w / 2.f + fx, 60.f - h / 2.f + fy});
            m_frameBars[2]->setScaleY(h / 140.f); // left
            m_frameBars[2]->setPosition({60.f - w / 2.f + fx, 60.f - h / 2.f + fy});
            m_frameBars[3]->setScaleY(h / 140.f); // right
            m_frameBars[3]->setPosition({60.f + w / 2.f - 2.f + fx, 60.f - h / 2.f + fy});
            return;
        }

        // Glitch mode: make sure the camera modes left no rotation.
        m_previewNode->setRotation(0.f);

        float strengthNorm = std::clamp(m_settings.strength / 2.f, 0.f, 1.f);
        float rgbPx = m_settings.rgb * 0.5f;
        float shakePx = m_settings.shake * 6.f;

        m_previewNode->setPosition({
            m_previewBasePos.x + std::sin(t * 29.f) * shakePx,
            m_previewBasePos.y + std::cos(t * 23.f) * shakePx * 0.4f,
        });

        constexpr float kCubeX = 47.f;
        for (int i = 0; i < 3; i++) {
            float sliceY = 45.f + i * 8.f;
            float offset = std::sin(t * (11.f + i * 5.f) + i * 1.7f)
                * strengthNorm * 8.f;
            if (std::sin(t * 2.3f + i * 2.0f) > 0.9f) {
                offset += 14.f * strengthNorm * (i % 2 ? 1.f : -1.f);
            }
            m_previewSlices[i]->setPosition({kCubeX + offset, sliceY});
            m_previewGhostsCyan[i]->setPosition(
                {kCubeX + offset * 0.6f - rgbPx, sliceY});
            m_previewGhostsMagenta[i]->setPosition(
                {kCubeX + offset * 0.6f + rgbPx, sliceY});
        }
    }

    void refreshFromSettings() {
        if (!m_strengthSlider) return;
        m_strengthSlider->setValue(std::clamp(m_settings.strength / 2.f, 0.f, 1.f));
        m_durationSlider->setValue(std::clamp((m_settings.duration - 0.1f) / 1.9f, 0.f, 1.f));
        m_shakeSlider->setValue(std::clamp(m_settings.shake, 0.f, 1.f));
        m_rgbSlider->setValue(std::clamp(m_settings.rgb / 20.f, 0.f, 1.f));
        for (size_t i = 0; i < m_presetSprites.size(); i++) {
            m_presetSprites[i]->setColor(
                static_cast<int>(i) == m_presetIndex
                    ? ccColor3B{120, 255, 120}
                    : ccColor3B{255, 255, 255}
            );
        }
        refreshValueLabel();
    }

    void refreshValueLabel() {
        if (!m_valueLabel) return;
        m_valueLabel->setString(fmt::format(
            "Strength {:.2f}   Duration {:.2f}s   Shake {:.2f}   RGB {:.1f}",
            m_settings.strength, m_settings.duration, m_settings.shake, m_settings.rgb
        ).c_str());
    }

    // Highlights one preset button row (green = selected).
    void highlightPresetBtns(
        std::vector<CCMenuItemSpriteExtra*> const& btns, int index
    ) {
        for (size_t i = 0; i < btns.size(); i++) {
            auto spr = static_cast<ButtonSprite*>(btns[i]->getNormalImage());
            if (spr) {
                spr->setColor(
                    static_cast<int>(i) == index
                        ? ccColor3B{120, 255, 120}
                        : ccColor3B{255, 255, 255}
                );
            }
        }
    }

    // Applies the active camera mode to the tab UI: mode button
    // highlight, which preset row is visible, slider labels and the
    // note under the value row. Then refreshes slider positions and
    // the value label from the mode's settings.
    void refreshCamMode() {
        for (size_t i = 0; i < m_camModeSprites.size(); i++) {
            m_camModeSprites[i]->setColor(
                static_cast<int>(i) == m_camMode
                    ? ccColor3B{120, 255, 120}
                    : ccColor3B{255, 255, 255}
            );
        }
        for (auto* btn : m_zoomPresetBtns) {
            btn->setVisible(m_camMode == kCamModeZoom);
        }
        for (auto* btn : m_rotatePresetBtns) {
            btn->setVisible(m_camMode == kCamModeRotate);
        }
        for (auto* btn : m_offsetPresetBtns) {
            btn->setVisible(m_camMode == kCamModeOffset);
        }
        if (m_camMode == kCamModeRotate) {
            if (m_camLabel1) m_camLabel1->setString("ANGLE");
            if (m_camLabel2) m_camLabel2->setString("DUR");
            if (m_camLabel3) m_camLabel3->setString("RETURN");
            if (m_camNoteLabel) {
                m_camNoteLabel->setString(
                    "Rotation resets to 0 deg after the effect."
                );
            }
        } else if (m_camMode == kCamModeOffset) {
            if (m_camLabel1) m_camLabel1->setString("X");
            if (m_camLabel2) m_camLabel2->setString("Y");
            if (m_camLabel3) m_camLabel3->setString("DUR");
            if (m_camNoteLabel) {
                m_camNoteLabel->setString(
                    "Offset resets to 0, 0 after the effect."
                );
            }
        } else {
            if (m_camLabel1) m_camLabel1->setString("ZOOM");
            if (m_camLabel2) m_camLabel2->setString("DUR");
            if (m_camLabel3) m_camLabel3->setString("RETURN");
            if (m_camNoteLabel) {
                m_camNoteLabel->setString(
                    "Zoom resets to 1.0x after the effect."
                );
            }
        }
        refreshCamFromSettings();
    }

    void refreshCamFromSettings() {
        if (!m_zoomSlider) return;
        // The three sliders are shared slots; their meaning follows
        // the active camera mode (see buildCameraContent).
        if (m_camMode == kCamModeRotate) {
            m_zoomSlider->setValue(std::clamp((m_rotateSettings.angle + 180.f) / 360.f, 0.f, 1.f));
            m_camDurationSlider->setValue(std::clamp((m_rotateSettings.duration - 0.1f) / 1.4f, 0.f, 1.f));
            m_returnSlider->setValue(std::clamp((m_rotateSettings.returnSpeed - 0.1f) / 1.4f, 0.f, 1.f));
            highlightPresetBtns(m_rotatePresetBtns, m_rotatePresetIndex);
        } else if (m_camMode == kCamModeOffset) {
            m_zoomSlider->setValue(std::clamp((m_offsetSettings.offsetX + 300.f) / 600.f, 0.f, 1.f));
            m_camDurationSlider->setValue(std::clamp((m_offsetSettings.offsetY + 300.f) / 600.f, 0.f, 1.f));
            m_returnSlider->setValue(std::clamp((m_offsetSettings.duration - 0.1f) / 1.4f, 0.f, 1.f));
            highlightPresetBtns(m_offsetPresetBtns, m_offsetPresetIndex);
        } else {
            m_zoomSlider->setValue(std::clamp((m_camSettings.zoom - 0.5f) / 1.5f, 0.f, 1.f));
            m_camDurationSlider->setValue(std::clamp((m_camSettings.duration - 0.1f) / 1.4f, 0.f, 1.f));
            m_returnSlider->setValue(std::clamp((m_camSettings.returnSpeed - 0.1f) / 1.4f, 0.f, 1.f));
            highlightPresetBtns(m_zoomPresetBtns, m_camPresetIndex);
        }
        refreshCamValueLabel();
    }

    void refreshCamValueLabel() {
        if (!m_camValueLabel) return;
        if (m_camMode == kCamModeRotate) {
            m_camValueLabel->setString(fmt::format(
                "Angle {:.0f} deg   Duration {:.2f}s   Return {:.2f}s",
                m_rotateSettings.angle, m_rotateSettings.duration,
                m_rotateSettings.returnSpeed
            ).c_str());
        } else if (m_camMode == kCamModeOffset) {
            m_camValueLabel->setString(fmt::format(
                "X {:.0f}   Y {:.0f}   Duration {:.2f}s",
                m_offsetSettings.offsetX, m_offsetSettings.offsetY,
                m_offsetSettings.duration
            ).c_str());
        } else {
            m_camValueLabel->setString(fmt::format(
                "Zoom {:.2f}x   Duration {:.2f}s   Return {:.2f}s",
                m_camSettings.zoom, m_camSettings.duration, m_camSettings.returnSpeed
            ).c_str());
        }
        if (m_zoomLabel) {
            m_zoomLabel->setString(fmt::format("x{:.2f}", m_camSettings.zoom).c_str());
        }
    }

    void refreshSpawnFromSettings() {
        if (!m_groupSlider) return;
        m_groupSlider->setValue(
            std::clamp((m_spawnSettings.group - 1) / 998.f, 0.f, 1.f));
        m_delaySlider->setValue(
            std::clamp(m_spawnSettings.delay / 3.f, 0.f, 1.f));
        if (m_spawnValueLabel) {
            m_spawnValueLabel->setString(fmt::format(
                "Group {}   Delay {:.2f}s",
                m_spawnSettings.group, m_spawnSettings.delay
            ).c_str());
        }
    }

    void loadGlitchSettings(GlitchSettings const& loaded) {
        m_settings = loaded;
        m_presetIndex = -1;
        refreshFromSettings();
    }

    void onPreset(CCObject* sender) {
        int index = sender->getTag();
        if (index == kCustomPresetIndex) {
            GlitchSettings custom;
            if (loadCustomPreset(custom)) {
                m_presetIndex = kCustomPresetIndex;
                m_settings = custom;
                refreshFromSettings();
            } else {
                FLAlertLayer::create(
                    "CubeCut",
                    "No Custom preset saved yet.\n"
                    "Select a trigger and press Copy,\n"
                    "or import a .cubecut file.",
                    "OK"
                )->show();
            }
            return;
        }
        if (index < 0 || index >= kPresetCount) return;
        m_presetIndex = index;
        m_settings = kPresets[index].settings;
        refreshFromSettings();
    }

    void onCamMode(CCObject* sender) {
        int mode = sender->getTag();
        if (mode < 0 || mode > 2) return;
        m_camMode = mode;
        refreshCamMode();
    }

    void onCamPreset(CCObject* sender) {
        int index = sender->getTag();
        if (m_camMode == kCamModeRotate) {
            if (index < 0 || index >= kRotatePresetCount) return;
            m_rotatePresetIndex = index;
            m_rotateSettings = kRotatePresets[index].settings;
        } else if (m_camMode == kCamModeOffset) {
            if (index < 0 || index >= kOffsetPresetCount) return;
            m_offsetPresetIndex = index;
            m_offsetSettings = kOffsetPresets[index].settings;
        } else {
            if (index < 0 || index >= kCamPresetCount) return;
            m_camPresetIndex = index;
            m_camSettings = kCamPresets[index].settings;
        }
        refreshCamFromSettings();
    }

    void onCamSlider1(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        if (m_camMode == kCamModeRotate) {
            m_rotateSettings.angle = -180.f + v * 360.f;
            m_rotatePresetIndex = -1;
        } else if (m_camMode == kCamModeOffset) {
            m_offsetSettings.offsetX = -300.f + v * 600.f;
            m_offsetPresetIndex = -1;
        } else {
            m_camSettings.zoom = 0.5f + v * 1.5f;
            m_camPresetIndex = -1;
        }
        refreshCamFromSettings();
    }
    void onCamSlider2(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        if (m_camMode == kCamModeRotate) {
            m_rotateSettings.duration = 0.1f + v * 1.4f;
            m_rotatePresetIndex = -1;
        } else if (m_camMode == kCamModeOffset) {
            m_offsetSettings.offsetY = -300.f + v * 600.f;
            m_offsetPresetIndex = -1;
        } else {
            m_camSettings.duration = 0.1f + v * 1.4f;
            m_camPresetIndex = -1;
        }
        refreshCamFromSettings();
    }
    void onCamSlider3(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        if (m_camMode == kCamModeRotate) {
            m_rotateSettings.returnSpeed = 0.1f + v * 1.4f;
            m_rotatePresetIndex = -1;
        } else if (m_camMode == kCamModeOffset) {
            m_offsetSettings.duration = 0.1f + v * 1.4f;
            m_offsetPresetIndex = -1;
        } else {
            m_camSettings.returnSpeed = 0.1f + v * 1.4f;
            m_camPresetIndex = -1;
        }
        refreshCamFromSettings();
    }

    void onSpawnGroup(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        m_spawnSettings.group =
            1 + static_cast<int>(std::round(v * 998.f));
        refreshSpawnFromSettings();
    }
    void onSpawnDelay(CCObject* sender) {
        m_spawnSettings.delay = static_cast<SliderThumb*>(sender)->getValue() * 3.f;
        refreshSpawnFromSettings();
    }

    void onStrength(CCObject* sender) {
        m_settings.strength = static_cast<SliderThumb*>(sender)->getValue() * 2.f;
        refreshValueLabel();
    }
    void onDuration(CCObject* sender) {
        m_settings.duration = 0.1f + static_cast<SliderThumb*>(sender)->getValue() * 1.9f;
        refreshValueLabel();
    }
    void onShake(CCObject* sender) {
        m_settings.shake = static_cast<SliderThumb*>(sender)->getValue();
        refreshValueLabel();
    }
    void onRGB(CCObject* sender) {
        m_settings.rgb = static_cast<SliderThumb*>(sender)->getValue() * 20.f;
        refreshValueLabel();
    }

    void onApplyGlitch(CCObject*) {
        int groupID = applyGlitch(m_editor, m_settings);
        this->onClose(nullptr);
        if (groupID > 0) {
            FLAlertLayer::create(
                "CubeCut",
                fmt::format(
                    "Glitch chain placed at the camera center.\n"
                    "Marker group: <cg>{}</c>\n"
                    "Undo removes it, or use <cy>Remove</c> in the panel.",
                    groupID
                ).c_str(),
                "OK"
            )->show();
        } else {
            FLAlertLayer::create(
                "CubeCut",
                "Could not place the glitch chain.\n"
                "No objects were changed.",
                "OK"
            )->show();
        }
    }

    void onApplyCamera(CCObject*) {
        int groupID = 0;
        std::string what;
        if (m_camMode == kCamModeRotate) {
            groupID = applyRotate(m_editor, m_rotateSettings);
            what = fmt::format(
                "Rotate {:.0f} deg, back to 0 deg after.",
                m_rotateSettings.angle
            );
        } else if (m_camMode == kCamModeOffset) {
            groupID = applyOffset(m_editor, m_offsetSettings);
            what = fmt::format(
                "Offset X {:.0f}, Y {:.0f}, back to 0, 0 after.",
                m_offsetSettings.offsetX, m_offsetSettings.offsetY
            );
        } else {
            groupID = applyCamera(m_editor, m_camSettings);
            what = fmt::format(
                "Zoom {:.2f}x, back to 1.0x after.", m_camSettings.zoom
            );
        }
        this->onClose(nullptr);
        if (groupID > 0) {
            FLAlertLayer::create(
                "CubeCut",
                fmt::format(
                    "Camera chain placed at the camera center.\n"
                    "{}\n"
                    "Marker group: <cg>{}</c>",
                    what, groupID
                ).c_str(),
                "OK"
            )->show();
        } else {
            FLAlertLayer::create(
                "CubeCut",
                "Could not place the camera chain.\n"
                "No objects were changed.",
                "OK"
            )->show();
        }
    }

    void onApplySpawn(CCObject*) {
        int groupID = applySpawn(m_editor, m_spawnSettings);
        this->onClose(nullptr);
        if (groupID > 0) {
            FLAlertLayer::create(
                "CubeCut",
                fmt::format(
                    "Spawn trigger placed at the camera center.\n"
                    "Spawns Group <cg>{}</c> after {:.2f}s.\n"
                    "Marker group: <cg>{}</c>",
                    m_spawnSettings.group, m_spawnSettings.delay, groupID
                ).c_str(),
                "OK"
            )->show();
        } else {
            FLAlertLayer::create(
                "CubeCut",
                "Could not place the spawn trigger.\n"
                "No objects were changed.",
                "OK"
            )->show();
        }
    }

    void onRemoveLast(CCObject*) {
        int removed = removeLastChain(m_editor);
        this->onClose(nullptr);
        std::string message = removed > 0
            ? fmt::format("Removed the last chain ({} triggers).", removed)
            : "Nothing to remove.\nApply an effect first in this editor session.";
        FLAlertLayer::create("CubeCut", message.c_str(), "OK")->show();
    }

    // Scene flow (v0.6.0): asks for confirmation, then places the
    // whole scene. Uses geode::createQuickPopup (Geode docs,
    // tutorials/popup): the recommended two-button confirm, no
    // FLAlertLayerProtocol boilerplate. The callback captures the
    // scene by value; `this` is safe to use because the confirm is
    // modal on top of the panel, so the panel cannot be closed
    // while the confirm is up.
    void confirmScenePlacement(Scene scene) {
        std::string sceneName =
            scene.name.empty() ? "Unnamed" : scene.name;
        std::string message = fmt::format(
            "Scene \"{}\" ({} steps).\n"
            "Place the whole trigger sequence\n"
            "at the camera center?\n"
            "Remove deletes it again.",
            sceneName, static_cast<int>(scene.steps.size())
        );
        geode::createQuickPopup(
            "CubeCut - Scene",
            message,
            "Cancel", "Place",
            [this, scene](FLAlertLayer*, bool btn2) {
                if (!btn2) return;
                int groupID = applyScene(m_editor, scene);
                this->onClose(nullptr);
                if (groupID > 0) {
                    FLAlertLayer::create(
                        "CubeCut",
                        fmt::format(
                            "Scene \"{}\" placed at the camera center.\n"
                            "Marker group: <cg>{}</c>\n"
                            "Undo removes it, or use <cy>Remove</c> in the panel.",
                            scene.name.empty() ? "Unnamed" : scene.name,
                            groupID
                        ).c_str(),
                        "OK"
                    )->show();
                } else {
                    FLAlertLayer::create(
                        "CubeCut",
                        "Could not place the scene.\n"
                        "No objects were changed.",
                        "OK"
                    )->show();
                }
            }
        );
    }

    // File tab: tap a listed file to load it into the Glitch tab.
    // Scene files ("effect": "scene") run the scene flow instead:
    // confirm, then place the whole trigger sequence.
    void onFileSelect(CCObject* sender) {
        int index = sender->getTag();
        if (index < 0 || index >= static_cast<int>(m_filePaths.size())) return;
        std::string path = m_filePaths[index];
        if (effectTypeOfFile(path) == "scene") {
            Scene scene;
            std::string error;
            if (!parseSceneFileFromPath(path, scene, error)) {
                FLAlertLayer::create(
                    "CubeCut",
                    fmt::format("Import failed.\n{}\n", error).c_str(),
                    "OK"
                )->show();
                return;
            }
            confirmScenePlacement(scene);
            return;
        }
        GlitchSettings loaded = m_settings;
        std::string name, error;
        if (!parseEffectFileFromPath(path, loaded, name, error)) {
            FLAlertLayer::create(
                "CubeCut",
                fmt::format("Import failed.\n{}\n", error).c_str(),
                "OK"
            )->show();
            return;
        }
        loadGlitchSettings(loaded);
        switchTab(kTabGlitch);
        std::string message = "Effect loaded";
        if (!name.empty()) message += fmt::format(" ({})", name);
        message += ".\nCheck the preview, then press Apply.";
        FLAlertLayer::create("CubeCut", message.c_str(), "OK")->show();
    }

    // File tab: fixed-path import (v0.3.0 behaviour), used when the
    // folder scan found nothing or the file has the default name.
    // Scene files at the fixed paths run the scene flow too.
    void onImportFixed(CCObject*) {
        for (auto path : {kImportPathCubecut, kImportPathJson}) {
            if (effectTypeOfFile(path) == "scene") {
                Scene scene;
                std::string error;
                if (!parseSceneFileFromPath(path, scene, error)) {
                    FLAlertLayer::create(
                        "CubeCut",
                        fmt::format("Import failed.\n{}\n", error).c_str(),
                        "OK"
                    )->show();
                    return;
                }
                confirmScenePlacement(scene);
                return;
            }
        }
        GlitchSettings loaded = m_settings;
        std::string name, error;
        if (!parseEffectFile(loaded, name, error)) {
            FLAlertLayer::create(
                "CubeCut",
                fmt::format("Import failed.\n{}\n", error).c_str(),
                "OK"
            )->show();
            return;
        }
        loadGlitchSettings(loaded);
        switchTab(kTabGlitch);
        std::string message = "Effect loaded";
        if (!name.empty()) message += fmt::format(" ({})", name);
        message += ".\nCheck the preview, then press Apply.";
        FLAlertLayer::create("CubeCut", message.c_str(), "OK")->show();
    }

    void onCopy(CCObject*) {
        auto result = copyFromSelected(m_editorUI, m_editor, m_settings);
        if (!result.ok) {
            FLAlertLayer::create(
                "CubeCut",
                "Nothing to copy.\n"
                "Select a Glitch, Chromatic Glitch\n"
                "or Shake trigger in the editor first,\n"
                "then press Copy.",
                "OK"
            )->show();
            return;
        }
        m_settings = result.settings;
        m_presetIndex = kCustomPresetIndex;
        saveCustomPreset(m_settings);
        refreshFromSettings();
        FLAlertLayer::create(
            "CubeCut",
            fmt::format(
                "Copied: {}.\nSaved as the Custom preset.\n"
                "Check the preview, then press Apply.",
                result.found
            ).c_str(),
            "OK"
        )->show();
    }

    void onCancel(CCObject*) {
        this->onClose(nullptr);
    }

public:
    static CubeCutPopup* create(LevelEditorLayer* editor, EditorUI* editorUI) {
        auto ret = new CubeCutPopup();
        if (ret->init(editor, editorUI)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// --- Draggable editor button (unchanged from v0.3.0) ---
//
// A plain CCNode implementing CCTargetedTouchDelegate (cocos2d-x 2.x),
// registered with the touch dispatcher at priority -129, i.e. just
// above CCMenu (-128), so touches starting on the CubeCut button reach
// this node before the menu or the editor. Touches that do not start
// on the button return false and flow to the editor untouched.
//   * Touch begins on the button -> claim it, remember start positions.
//   * Moves > 10px -> drag: the button menu follows the finger
//     (clamped to the screen, 40px margin).
//   * Touch ends with <= 10px total movement -> tap: activate the
//     button, which opens the panel (same as before).
//   * Touch ends after a drag -> save the new position in Mod saved
//     values; it is restored next time the editor opens.
// While a CubeCut popup is open (g_popupOpen) the node ignores all
// touches, because the popup is modal. During playtest the button is
// still draggable: a touch starting on it was already consumed by the
// button before (tapping it opens the panel), so gameplay touches
// elsewhere are unaffected.
class CubeCutDragNode : public CCNode, public CCTargetedTouchDelegate {
    CCMenu* m_menu = nullptr;
    CCMenuItemSpriteExtra* m_button = nullptr;
    bool m_active = false;
    bool m_moved = false;
    CCPoint m_touchStart{};
    CCPoint m_menuStart{};

public:
    static CubeCutDragNode* create(
        CCMenu* menu, CCMenuItemSpriteExtra* button
    ) {
        auto ret = new CubeCutDragNode();
        if (ret->init(menu, button)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init(CCMenu* menu, CCMenuItemSpriteExtra* button) {
        if (!CCNode::init()) return false;
        m_menu = menu;
        m_button = button;
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        this->setContentSize(winSize);
        return true;
    }

    void onEnter() override {
        CCNode::onEnter();
        CCDirector::sharedDirector()->getTouchDispatcher()
            ->addTargetedDelegate(this, -129, true);
    }

    void onExit() override {
        CCDirector::sharedDirector()->getTouchDispatcher()
            ->removeDelegate(this);
        CCNode::onExit();
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (g_popupOpen || m_active || !m_menu) return false;
        CCPoint pos = this->convertTouchToNodeSpace(touch);
        CCPoint menuPos = m_menu->getPosition();
        float dx = pos.x - menuPos.x;
        float dy = pos.y - menuPos.y;
        if (dx * dx + dy * dy > kButtonHitRadius * kButtonHitRadius) {
            return false;
        }
        m_active = true;
        m_moved = false;
        m_touchStart = pos;
        m_menuStart = menuPos;
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!m_active) return;
        CCPoint pos = this->convertTouchToNodeSpace(touch);
        if (ccpDistance(pos, m_touchStart) > kDragTapThreshold) {
            m_moved = true;
        }
        if (!m_moved) return;
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        float x = std::clamp(
            m_menuStart.x + (pos.x - m_touchStart.x),
            40.f, winSize.width - 40.f
        );
        float y = std::clamp(
            m_menuStart.y + (pos.y - m_touchStart.y),
            40.f, winSize.height - 40.f
        );
        m_menu->setPosition({x, y});
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (!m_active) return;
        m_active = false;
        if (!m_moved) {
            // Tap: open the panel, exactly like the old button tap.
            if (m_button) m_button->activate();
            return;
        }
        saveButtonPosition(m_menu->getPosition());
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        m_active = false;
    }
};

} // namespace

class $modify(CubeCutEditorUI, EditorUI) {
    void onCubeCut(CCObject* sender) {
        if (auto popup = CubeCutPopup::create(m_editorLayer, this)) {
            popup->show();
        }
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        // Avoid adding the button twice if init runs again.
        if (this->getChildByID("cubecut-menu"_spr)) {
            return true;
        }

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_editModeBtn_001.png");
        if (!sprite) {
            log::warn("CubeCut: editor button sprite not found, skipping button");
            return true;
        }
        sprite->setScale(0.8f);

        auto label = CCLabelBMFont::create("CubeCut", "bigFont.fnt");
        label->setScale(0.35f);
        label->setPosition({sprite->getContentSize().width / 2.f, -8.f});
        sprite->addChild(label);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(CubeCutEditorUI::onCubeCut)
        );
        button->setID("cubecut-button"_spr);

        auto menu = CCMenu::create();
        menu->setID("cubecut-menu"_spr);
        menu->addChild(button);

        // Top center by default (lower than v0.1.0 so the button clears
        // the editor's top slider), or the user's saved dragged
        // position from a previous session.
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        CCPoint defPos = {winSize.width / 2.f, winSize.height - 78.f};
        menu->setPosition(loadButtonPosition(defPos));
        this->addChild(menu, 100);

        // Drag handling: a dedicated touch node (see CubeCutDragNode).
        // The button keeps its normal menu selector as well, so a tap
        // still opens the panel if the drag node ever misses a touch.
        if (auto drag = CubeCutDragNode::create(menu, button)) {
            this->addChild(drag, 99);
        }

        return true;
    }
};
