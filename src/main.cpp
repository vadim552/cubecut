// CubeCut v0.4.1 - Layout fix + dark neon redesign of the v0.4.0
// tabbed panel (no new features, no trigger changes).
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
// Zoom trigger data (see README for the verification notes):
//   Object ID 1913 - NOT independently verified against a second
//     authoritative source (see the v0.4.0 report); it comes from the
//     dashcode object-ID table, whose other entries (checkpoint 2063,
//     rotate 1346, alpha 1007, toggle 1049, end 3600) are all known
//     correct, and it fits the 2.2 ID range (1912 = Reverse, 1913 =
//     Zoom, both added in the 2.2 SubZero leak). MUST be play-tested
//     on the phone: if Apply places a wrong object, this ID is wrong.
//   Property keys (verified, gd-info-explorer /props):
//     CameraZoomTrigger inherits Trigger: time = 10, zoom = 371,
//     easing = 30, easing rate = 85. We set only 10 and 371 (default
//     easing); the reset trigger sets zoom back to 1.0.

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
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

constexpr int kShakeTriggerID = 1520;
constexpr int kGlitchTriggerID = 2909;
constexpr int kChromaticGlitchTriggerID = 2911;
// See the header comment: 1913 is the best-supported Zoom trigger ID
// found, but it is NOT yet confirmed by a phone play-test.
constexpr int kZoomTriggerID = 1913;
constexpr int kZoomKeyTime = 10;  // CameraZoomTrigger "time"
constexpr int kZoomKeyValue = 371; // CameraZoomTrigger "zoom"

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
// Only "glitch" is supported in v0.4.1.
bool parseEffectJson(
    matjson::Value const& json, GlitchSettings& out, std::string& name,
    std::string& error
) {
    auto effect = json["effect"].as<std::string>().unwrapOr("glitch");
    if (effect != "glitch") {
        error = "This file is not a glitch effect.\n"
                "v0.4.1 only supports \"effect\": \"glitch\".";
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
// default (keys 30/85 not set). If the Zoom object ID (1913) is wrong,
// this will place a wrong object - see the header comment.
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
//     longer sit on the preset rows). Button 52x24, scale 0.42.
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
enum Tab { kTabGlitch = 0, kTabCamera = 1, kTabFile = 2 };

class CubeCutPopup : public Popup {
protected:
    LevelEditorLayer* m_editor = nullptr;
    EditorUI* m_editorUI = nullptr;
    int m_tab = kTabGlitch;

    GlitchSettings m_settings = kPresets[1].settings; // Drop
    int m_presetIndex = 1;
    CameraSettings m_camSettings = kCamPresets[0].settings; // Smooth
    int m_camPresetIndex = 0;

    CCNode* m_glitchContent = nullptr;
    CCNode* m_cameraContent = nullptr;
    CCNode* m_fileContent = nullptr;
    std::vector<ButtonSprite*> m_tabSprites;

    Slider* m_strengthSlider = nullptr;
    Slider* m_durationSlider = nullptr;
    Slider* m_shakeSlider = nullptr;
    Slider* m_rgbSlider = nullptr;
    CCLabelBMFont* m_valueLabel = nullptr;
    std::vector<ButtonSprite*> m_presetSprites;

    Slider* m_zoomSlider = nullptr;
    Slider* m_camDurationSlider = nullptr;
    Slider* m_returnSlider = nullptr;
    CCLabelBMFont* m_camValueLabel = nullptr;
    std::vector<ButtonSprite*> m_camPresetSprites;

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
        m_mainLayer->addChild(m_glitchContent, 5);
        m_mainLayer->addChild(m_cameraContent, 5);
        m_mainLayer->addChild(m_fileContent, 5);

        this->scheduleUpdate();
        switchTab(kTabGlitch);
        refreshFromSettings();
        refreshCamFromSettings();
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
        char const* names[] = {"Glitch", "Camera", "File"};
        for (int i = 0; i < 3; i++) {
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
    CCNode* buildCameraContent() {
        CCMenu* menu = nullptr;
        auto node = newContentNode(menu);

        for (int i = 0; i < kCamPresetCount; i++) {
            auto spr = ButtonSprite::create(
                kCamPresets[i].name, 52, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.38f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(CubeCutPopup::onCamPreset)
            );
            btn->setTag(i);
            btn->setPosition({172.f + i * 55.f, 245.f});
            menu->addChild(btn);
            m_camPresetSprites.push_back(spr);
        }

        struct Row {
            char const* label;
            Slider** slot;
            SEL_MenuHandler selector;
        };
        Row rows[] = {
            {"ZOOM",     &m_zoomSlider,       menu_selector(CubeCutPopup::onZoom)},
            {"DUR",      &m_camDurationSlider, menu_selector(CubeCutPopup::onCamDuration)},
            {"RETURN",   &m_returnSlider,     menu_selector(CubeCutPopup::onReturn)},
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

        m_camValueLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_camValueLabel->setScale(0.85f);
        m_camValueLabel->setColor(kThemeLightCyan);
        m_camValueLabel->setPosition({262.f, 108.f});
        node->addChild(m_camValueLabel);

        auto note = CCLabelBMFont::create(
            "Zoom resets to 1.0x after the effect.", "chatFont.fnt"
        );
        note->setScale(0.65f);
        note->setPosition({262.f, 82.f});
        node->addChild(note);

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
        char const* titles[] = {
            "CubeCut - Glitch", "CubeCut - Camera", "CubeCut - File"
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
        if (tab >= 0 && tab <= 2) switchTab(tab);
    }

    // Animates the square preview. Glitch mode: slice offsets / RGB
    // ghost separation scale with Strength/RGB, shake with Shake
    // (same math as v0.3.0, rescaled to the 120x120 square). Camera
    // mode: the white frame cycles through zoom-in -> hold -> return,
    // so the user sees the zoom timing before applying.
    void update(float dt) override {
        Popup::update(dt);
        if (!m_previewNode || m_previewSlices.size() < 3) return;
        m_previewTime += dt;
        float t = m_previewTime;

        bool camMode = m_tab == kTabCamera;
        for (int i = 0; i < 4; i++) {
            if (m_frameBars[i]) m_frameBars[i]->setVisible(camMode);
        }
        if (m_zoomLabel) m_zoomLabel->setVisible(camMode);

        if (camMode) {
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

    void refreshCamFromSettings() {
        if (!m_zoomSlider) return;
        m_zoomSlider->setValue(std::clamp((m_camSettings.zoom - 0.5f) / 1.5f, 0.f, 1.f));
        m_camDurationSlider->setValue(std::clamp((m_camSettings.duration - 0.1f) / 1.4f, 0.f, 1.f));
        m_returnSlider->setValue(std::clamp((m_camSettings.returnSpeed - 0.1f) / 1.4f, 0.f, 1.f));
        for (size_t i = 0; i < m_camPresetSprites.size(); i++) {
            m_camPresetSprites[i]->setColor(
                static_cast<int>(i) == m_camPresetIndex
                    ? ccColor3B{120, 255, 120}
                    : ccColor3B{255, 255, 255}
            );
        }
        refreshCamValueLabel();
    }

    void refreshCamValueLabel() {
        if (!m_camValueLabel) return;
        m_camValueLabel->setString(fmt::format(
            "Zoom {:.2f}x   Duration {:.2f}s   Return {:.2f}s",
            m_camSettings.zoom, m_camSettings.duration, m_camSettings.returnSpeed
        ).c_str());
        if (m_zoomLabel) {
            m_zoomLabel->setString(fmt::format("x{:.2f}", m_camSettings.zoom).c_str());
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

    void onCamPreset(CCObject* sender) {
        int index = sender->getTag();
        if (index < 0 || index >= kCamPresetCount) return;
        m_camPresetIndex = index;
        m_camSettings = kCamPresets[index].settings;
        refreshCamFromSettings();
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

    void onZoom(CCObject* sender) {
        m_camSettings.zoom = 0.5f + static_cast<SliderThumb*>(sender)->getValue() * 1.5f;
        m_camPresetIndex = -1;
        refreshCamFromSettings();
    }
    void onCamDuration(CCObject* sender) {
        m_camSettings.duration = 0.1f + static_cast<SliderThumb*>(sender)->getValue() * 1.4f;
        m_camPresetIndex = -1;
        refreshCamFromSettings();
    }
    void onReturn(CCObject* sender) {
        m_camSettings.returnSpeed = 0.1f + static_cast<SliderThumb*>(sender)->getValue() * 1.4f;
        m_camPresetIndex = -1;
        refreshCamFromSettings();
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
        int groupID = applyCamera(m_editor, m_camSettings);
        this->onClose(nullptr);
        if (groupID > 0) {
            FLAlertLayer::create(
                "CubeCut",
                fmt::format(
                    "Zoom chain placed at the camera center.\n"
                    "Zoom {:.2f}x, back to 1.0x after.\n"
                    "Marker group: <cg>{}</c>",
                    m_camSettings.zoom, groupID
                ).c_str(),
                "OK"
            )->show();
        } else {
            FLAlertLayer::create(
                "CubeCut",
                "Could not place the zoom chain.\n"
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

    // File tab: tap a listed file to load it into the Glitch tab.
    void onFileSelect(CCObject* sender) {
        int index = sender->getTag();
        if (index < 0 || index >= static_cast<int>(m_filePaths.size())) return;
        GlitchSettings loaded = m_settings;
        std::string name, error;
        if (!parseEffectFileFromPath(m_filePaths[index], loaded, name, error)) {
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
    void onImportFixed(CCObject*) {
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
