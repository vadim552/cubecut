// CubeCut v0.3.0 - Glitch preset + live mini preview + import/copy/drag.
//
// v0.3.0 changes (trigger chain unchanged):
//   * Layout fix: the live preview strip overlapped the panel title on
//     phone screens (strip at y 238..278, title at ~285). The strip now
//     sits at y 232..272, clearing the title. Values row still sits
//     below the RGB slider.
//   * Draggable editor button: the CubeCut button can be dragged to any
//     position in the editor; the position is saved in Mod saved values
//     and restored on next launch. A tap (move <= 10px) still opens the
//     panel. Drag is handled by a dedicated targeted-touch node
//     (priority -129, above CCMenu's -128) so the editor's own touch
//     handling is untouched; touches that do not start on the button
//     pass through normally. While a CubeCut popup is open the drag
//     node ignores touches (the popup is modal anyway).
//   * Effect-file import: the "Import" button reads a small JSON file
//     the user downloaded (see README for the format) from
//     /storage/emulated/0/Download/cubecut-effect.cubecut
//     (fallback: cubecut-effect.json in the same folder), validates it
//     and loads its settings into the panel sliders/preview. Apply then
//     places the chain as usual. Geode 6.1.0 has no file-picker API, so
//     the import reads this fixed path; the panel and README say
//     exactly where the file must go.
//   * Copy selected triggers ("pipette", glitch only): the "Copy"
//     button reads Glitch / Chromatic Glitch / Shake triggers selected
//     in the editor via GameObject::getSaveString and the documented
//     level-string keys (10, 75, 176, 180, 191), loads their values
//     into the panel, and saves them as a persistent "Custom" preset
//     (Mod saved values) that can be re-applied later with the Custom
//     preset button. No other trigger types are copied in this version.
//
// Pressing the CubeCut button in the editor opens a preset panel with
// five presets and four sliders. Apply places a native GD trigger chain
// (Glitch + Chromatic Glitch + Shake, plus matching shader-off triggers)
// at the editor camera center. The placed triggers are marked with a
// freshly allocated free Group ID so "Remove last" can delete exactly
// the chain CubeCut created, and the placement is registered in the
// editor undo list as a Paste action.
//
// Trigger placement uses LevelEditorLayer::createObjectsFromString with
// documented level-string property keys instead of writing
// EffectGameObject fields directly: the property keys are stable,
// documented, and the resulting objects save with the level and work
// for players without CubeCut installed.
//
// Object IDs (verified against open-source GD tooling):
//   Shake trigger            = 1520
//   Glitch shader trigger    = 2909
//   Chromatic Glitch trigger = 2911
// Property keys used:
//   1 = object ID, 2 = x, 3 = y, 10 = duration / shader FadeTime,
//   57 = group IDs, 75 = shake strength,
//   175 = shader speed, 176 = shader strength,
//   180 = chromatic glitch RGB offset, 191 = chromatic glitch line strength,
//   192 = chromatic glitch disable flag.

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
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {

constexpr int kShakeTriggerID = 1520;
constexpr int kGlitchTriggerID = 2909;
constexpr int kChromaticGlitchTriggerID = 2911;

// GD grid: one block is 30 units. Normal (1x) cube speed is about
// 311 units/second, so the shader-off triggers are placed
// duration * 311 units after the start triggers. At other speeds the
// effect simply lasts a bit shorter or longer.
constexpr float kBlockSize = 30.f;
constexpr float kNormalSpeedUnitsPerSecond = 311.f;

// Import: Geode 6.1.0 has no file-picker API, so the effect file is
// read from this fixed location (primary .cubecut, fallback .json).
constexpr char const* kImportPathCubecut =
    "/storage/emulated/0/Download/cubecut-effect.cubecut";
constexpr char const* kImportPathJson =
    "/storage/emulated/0/Download/cubecut-effect.json";

// Drag: tap vs drag threshold, and the button hit radius (the button
// sprite is ~48px wide at scale 0.8, plus its label below it).
constexpr float kDragTapThreshold = 10.f;
constexpr float kButtonHitRadius = 44.f;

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
// Preset button index of the user-saved "Custom" preset (see below).
constexpr int kCustomPresetIndex = kPresetCount;

// Last chain placed by CubeCut in this editor session, for "Remove last".
// The group ID is allocated fresh (free) at apply time, so scanning for
// it can only match objects CubeCut itself placed.
int g_lastGroupID = 0;
LevelEditorLayer* g_lastEditor = nullptr;

std::string fmt(float value) {
    return fmt::format("{:.3f}", value);
}

// --- Mod saved values (Geode 6.1.0: Mod::getSavedValue/setSavedValue,
// hasSavedValue; values persist across game sessions) ---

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
// Only "glitch" is supported in v0.3.0. Returns false with a human
// readable error in `error` when the file is missing or invalid.
bool parseEffectFile(
    GlitchSettings& out, std::string& name, std::string& error
) {
    char const* paths[] = {kImportPathCubecut, kImportPathJson};
    for (auto path : paths) {
        auto res = geode::utils::file::readJson(path);
        if (!res) continue; // file missing or unreadable: try the fallback
        auto json = std::move(res).unwrap();

        auto effect = json["effect"].as<std::string>().unwrapOr("glitch");
        if (effect != "glitch") {
            error = "This file is not a glitch effect.\n"
                    "v0.3.0 only supports \"effect\": \"glitch\".";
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
    error = "File not found. Put the effect file here:\n"
            "/storage/emulated/0/Download/\n"
            "cubecut-effect.cubecut";
    return false;
}

// --- Copy selected triggers ("pipette", glitch only) ---
//
// Reads one numeric property (level-string key) from an object's save
// string, e.g. "1,2909,2,100,3,200,176,1.2,..." -> key 176 = 1.2.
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
    std::string found; // e.g. "Glitch + Shake"
};

// Reads the selected Glitch / Chromatic Glitch / Shake triggers and
// fills in the matching panel fields, starting from `current` so any
// field the selection does not provide keeps its current value.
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
            // Glitch: strength (key 176). FadeTime (key 10) is the
            // shader fade, not the effect duration, so it is ignored.
            if (getSaveProp(save, 176, v)) {
                result.settings.strength = std::clamp(v, 0.f, 2.f);
            }
            found.push_back("Glitch");
        } else if (id == kChromaticGlitchTriggerID) {
            // Chromatic Glitch: our chains store strength*0.8 here, so
            // divide back; foreign triggers just use their own value.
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
// Triggers are placed a few blocks above it so they stay visible and
// out of the gameplay; non-touch triggers activate by X position, so
// the Y offset does not change when the effect fires.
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
    // Effect on: Glitch + Chromatic Glitch + Shake in one vertical line.
    objects += objectString(kGlitchTriggerID, startX, y, groupID, {
        {10, 0.04f},          // FadeTime
        {175, speed},         // Speed
        {176, s.strength},    // Strength
    });
    objects += objectString(kChromaticGlitchTriggerID, startX, y + kBlockSize, groupID, {
        {10, 0.04f},              // FadeTime
        {175, speed},             // Speed
        {176, chromaStrength},    // Strength
        {180, s.rgb},             // RGBOff
        {191, s.lineStrength},    // LineStrength
    });
    objects += objectString(kShakeTriggerID, startX, y + 2.f * kBlockSize, groupID, {
        {10, s.duration}, // Duration
        {75, s.shake},    // Strength
    });
    // Effect off: shaders do not stop on their own, so place matching
    // triggers that fade them back to zero / disable them.
    objects += objectString(kGlitchTriggerID, offX, y, groupID, {
        {10, 0.05f},
        {176, 0.f},
    });
    objects += objectString(kChromaticGlitchTriggerID, offX, y + kBlockSize, groupID, {
        {10, 0.05f},
        {176, 0.f},
        {180, 0.f},
        {192, 1.f}, // Disable
    });

    auto created = editor->createObjectsFromString(objects, false, true);
    if (!created || created->count() == 0) return 0;

    // Register in editor undo like a paste, so Ctrl+Z / undo button
    // removes the whole chain in one step.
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

// Deletes exactly the objects carrying the last CubeCut marker group.
// Returns how many objects were removed.
int removeLastGlitch(LevelEditorLayer* editor) {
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
    log::info("CubeCut: removed last glitch chain ({} objects)", removed);
    return removed;
}

CCMenuItemSpriteExtra* textButton(
    char const* text, int width, char const* bg, float scale,
    CCObject* target, SEL_MenuHandler selector
) {
    auto spr = ButtonSprite::create(text, width, true, "bigFont.fnt", bg, 28.f, scale);
    return CCMenuItemSpriteExtra::create(spr, target, selector);
}

class GlitchPopup : public Popup {
protected:
    LevelEditorLayer* m_editor = nullptr;
    EditorUI* m_editorUI = nullptr;
    GlitchSettings m_settings = kPresets[1].settings; // Drop
    int m_presetIndex = 1;

    Slider* m_strengthSlider = nullptr;
    Slider* m_durationSlider = nullptr;
    Slider* m_shakeSlider = nullptr;
    Slider* m_rgbSlider = nullptr;
    CCLabelBMFont* m_valueLabel = nullptr;
    std::vector<ButtonSprite*> m_presetSprites;

    // Live mini preview (sprite offsets only, no shaders, no level
    // changes). The cube is three horizontal strips so the glitch can
    // slice them apart; cyan/magenta ghosts behind each strip show the
    // RGB split. All positions are relative to m_previewNode.
    CCNode* m_previewNode = nullptr;
    CCPoint m_previewBasePos = {20.f, 232.f};
    std::vector<CCLayerColor*> m_previewSlices;
    std::vector<CCLayerColor*> m_previewGhostsCyan;
    std::vector<CCLayerColor*> m_previewGhostsMagenta;
    float m_previewTime = 0.f;

    ~GlitchPopup() override {
        g_popupOpen = false;
    }

    bool init(LevelEditorLayer* editor, EditorUI* editorUI) {
        if (!Popup::init(440.f, 300.f)) return false;
        m_editor = editor;
        m_editorUI = editorUI;
        g_popupOpen = true;
        this->setTitle("CubeCut - Glitch");

        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        // --- Live mini preview strip (top, y 232..272, 40 high) ---
        // v0.3.0 fix: the strip was at y 238..278 and slightly
        // overlapped the title (~285). Lowered to clear it.
        m_previewNode = CCNode::create();
        m_previewNode->setPosition(m_previewBasePos);
        m_mainLayer->addChild(m_previewNode, 5);

        auto sky = CCLayerColor::create(ccc4(38, 58, 118, 255), 400.f, 40.f);
        sky->setPosition({0.f, 0.f});
        m_previewNode->addChild(sky, 0);

        auto ground = CCLayerColor::create(ccc4(64, 168, 84, 255), 400.f, 8.f);
        ground->setPosition({0.f, 0.f});
        m_previewNode->addChild(ground, 1);

        // A couple of static background blocks so the scene reads as a
        // level, not an empty bar.
        auto block1 = CCLayerColor::create(ccc4(90, 110, 190, 255), 22.f, 18.f);
        block1->setPosition({60.f, 8.f});
        m_previewNode->addChild(block1, 1);
        auto block2 = CCLayerColor::create(ccc4(90, 110, 190, 255), 22.f, 12.f);
        block2->setPosition({330.f, 8.f});
        m_previewNode->addChild(block2, 1);

        // Cube: 26x24, made of three 8-high slices at y 10/18/26.
        // Ghosts are added first so the solid slice draws on top.
        constexpr float kCubeX = 187.f;
        for (int i = 0; i < 3; i++) {
            float sliceY = 10.f + i * 8.f;
            auto ghostC = CCLayerColor::create(ccc4(0, 220, 255, 255), 26.f, 8.f);
            ghostC->setOpacity(110);
            ghostC->setPosition({kCubeX, sliceY});
            m_previewNode->addChild(ghostC, 2);
            m_previewGhostsCyan.push_back(ghostC);

            auto ghostM = CCLayerColor::create(ccc4(255, 0, 200, 255), 26.f, 8.f);
            ghostM->setOpacity(110);
            ghostM->setPosition({kCubeX, sliceY});
            m_previewNode->addChild(ghostM, 2);
            m_previewGhostsMagenta.push_back(ghostM);

            auto slice = CCLayerColor::create(ccc4(255, 205, 0, 255), 26.f, 8.f);
            slice->setPosition({kCubeX, sliceY});
            m_previewNode->addChild(slice, 3);
            m_previewSlices.push_back(slice);
        }
        // Loop the preview while the panel is open. update() reads
        // m_settings every frame, so presets/sliders update it live.
        this->scheduleUpdate();

        // --- Preset buttons in one row (y 206): 5 built-ins + Custom ---
        constexpr int kPresetButtons = kPresetCount + 1;
        float presetStep = (size.width - 40.f) / kPresetButtons;
        for (int i = 0; i < kPresetButtons; i++) {
            char const* name =
                i < kPresetCount ? kPresets[i].name : "Custom";
            auto spr = ButtonSprite::create(
                name, 62, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.4f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(GlitchPopup::onPreset)
            );
            btn->setTag(i);
            btn->setPosition({20.f + presetStep * (i + 0.5f), 206.f});
            menu->addChild(btn);
            m_presetSprites.push_back(spr);
        }

        // --- Sliders (y 172 / 146 / 120 / 94, 26 apart) ---
        // Label on the left, native GD slider on the right.
        struct Row {
            char const* label;
            Slider** slot;
            SEL_MenuHandler selector;
        };
        Row rows[] = {
            {"Strength", &m_strengthSlider, menu_selector(GlitchPopup::onStrength)},
            {"Duration", &m_durationSlider, menu_selector(GlitchPopup::onDuration)},
            {"Shake",    &m_shakeSlider,    menu_selector(GlitchPopup::onShake)},
            {"RGB",      &m_rgbSlider,      menu_selector(GlitchPopup::onRGB)},
        };
        float rowY = 172.f;
        for (auto const& row : rows) {
            auto label = CCLabelBMFont::create(row.label, "bigFont.fnt");
            label->setScale(0.5f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({35.f, rowY});
            m_mainLayer->addChild(label);

            auto slider = Slider::create(this, row.selector, 0.8f);
            slider->setPosition({size.width / 2.f + 55.f, rowY});
            m_mainLayer->addChild(slider);
            *row.slot = slider;
            rowY -= 26.f;
        }

        // --- Values row (y 68): clearly below the RGB slider (y 94) ---
        // RGB slider thumb spans roughly y 85..103; the label spans
        // roughly y 62..74, leaving a ~11-unit clear gap.
        m_valueLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_valueLabel->setScale(0.85f);
        m_valueLabel->setPosition({size.width / 2.f, 68.f});
        m_mainLayer->addChild(m_valueLabel);

        // --- Buttons (y 32, clear of the values row) ---
        struct Btn {
            char const* label;
            char const* bg;
            SEL_MenuHandler selector;
        };
        Btn btns[] = {
            {"Apply",  "GJ_button_01.png", menu_selector(GlitchPopup::onApply)},
            {"Remove", "GJ_button_04.png", menu_selector(GlitchPopup::onRemoveLast)},
            {"Import", "GJ_button_04.png", menu_selector(GlitchPopup::onImport)},
            {"Copy",   "GJ_button_04.png", menu_selector(GlitchPopup::onCopy)},
            {"Cancel", "GJ_button_04.png", menu_selector(GlitchPopup::onCancel)},
        };
        for (int i = 0; i < 5; i++) {
            auto btn = textButton(
                btns[i].label, 82, btns[i].bg, 0.55f,
                this, btns[i].selector
            );
            btn->setPosition({size.width / 2.f - 175.f + i * 87.5f, 32.f});
            menu->addChild(btn);
        }

        refreshFromSettings();
        return true;
    }

    // Animates the mini preview. Pure sprite-offset animation: slice
    // offsets and RGB ghost separation scale with Strength/RGB, whole
    // preview shake scales with Shake. Runs every frame while the
    // popup is open; cocos unschedules it when the popup is removed.
    void update(float dt) override {
        Popup::update(dt);
        if (!m_previewNode || m_previewSlices.size() < 3) return;
        m_previewTime += dt;

        float t = m_previewTime;
        float strengthNorm = std::clamp(m_settings.strength / 2.f, 0.f, 1.f);
        float rgbPx = m_settings.rgb * 0.5f; // 0..10 px
        float shakePx = m_settings.shake * 6.f; // 0..6 px

        // Whole-scene shake.
        m_previewNode->setPosition({
            m_previewBasePos.x + std::sin(t * 29.f) * shakePx,
            m_previewBasePos.y + std::cos(t * 23.f) * shakePx * 0.4f,
        });

        constexpr float kCubeX = 187.f;
        for (int i = 0; i < 3; i++) {
            float sliceY = 10.f + i * 8.f;
            // Slice offset: smooth wobble plus an occasional jump,
            // both scaled by Strength so Soft barely slices and
            // Chaos tears the cube apart.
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
        m_valueLabel->setString(fmt::format(
            "Strength {:.2f}   Duration {:.2f}s   Shake {:.2f}   RGB {:.1f}",
            m_settings.strength, m_settings.duration, m_settings.shake, m_settings.rgb
        ).c_str());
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

    void onApply(CCObject*) {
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

    void onRemoveLast(CCObject*) {
        int removed = removeLastGlitch(m_editor);
        this->onClose(nullptr);
        std::string message = removed > 0
            ? fmt::format("Removed the last glitch chain ({} triggers).", removed)
            : "Nothing to remove.\nApply a glitch first in this editor session.";
        FLAlertLayer::create("CubeCut", message.c_str(), "OK")->show();
    }

    void onImport(CCObject*) {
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
        m_settings = loaded;
        m_presetIndex = -1; // no built-in preset matches an import
        refreshFromSettings();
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
    static GlitchPopup* create(LevelEditorLayer* editor, EditorUI* editorUI) {
        auto ret = new GlitchPopup();
        if (ret->init(editor, editorUI)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// --- Draggable editor button ---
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
        if (auto popup = GlitchPopup::create(m_editorLayer, this)) {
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
