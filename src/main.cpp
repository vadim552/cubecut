// CubeCut v0.2.1 - Glitch preset + live mini preview.
//
// v0.2.1 changes (no new presets, trigger chain unchanged):
//   * Layout fix: the slider-values row overlapped the RGB slider on
//     phone screens (values label at y=78, RGB row at y=71). The popup
//     keeps its 440x300 size (enlarging it risks overflowing the
//     Galaxy A16 editor), but rows are re-spaced and the values label
//     now sits clearly below all four sliders.
//   * Live mini preview: a small animated preview strip at the top of
//     the panel shows a cube on a level-like background. It animates
//     with sprite offsets only (no real shaders, no level changes):
//     glitch slicing and RGB colour split scale with Strength/RGB,
//     shake motion scales with Shake. It loops while the panel is open
//     and follows presets/sliders live via update().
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
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/binding/UndoObject.hpp>

#include <algorithm>
#include <cmath>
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

// Last chain placed by CubeCut in this editor session, for "Remove last".
// The group ID is allocated fresh (free) at apply time, so scanning for
// it can only match objects CubeCut itself placed.
int g_lastGroupID = 0;
LevelEditorLayer* g_lastEditor = nullptr;

std::string fmt(float value) {
    return fmt::format("{:.3f}", value);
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
    CCPoint m_previewBasePos = {20.f, 238.f};
    std::vector<CCLayerColor*> m_previewSlices;
    std::vector<CCLayerColor*> m_previewGhostsCyan;
    std::vector<CCLayerColor*> m_previewGhostsMagenta;
    float m_previewTime = 0.f;

    bool init(LevelEditorLayer* editor) {
        if (!Popup::init(440.f, 300.f)) return false;
        m_editor = editor;
        this->setTitle("CubeCut - Glitch");

        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        // --- Live mini preview strip (top, y 238..278, 40 high) ---
        // Title sits above ~285, so the strip clears it. The scene is
        // a dark sky band, a green ground strip and a cube built from
        // three slices, so glitch offsets read as screen slicing.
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

        // --- Preset buttons in one row (y 212) ---
        float presetStep = (size.width - 40.f) / kPresetCount;
        for (int i = 0; i < kPresetCount; i++) {
            auto spr = ButtonSprite::create(
                kPresets[i].name, 72, true, "bigFont.fnt",
                "GJ_button_04.png", 26.f, 0.5f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(GlitchPopup::onPreset)
            );
            btn->setTag(i);
            btn->setPosition({20.f + presetStep * (i + 0.5f), 212.f});
            menu->addChild(btn);
            m_presetSprites.push_back(spr);
        }

        // --- Sliders (y 178 / 150 / 122 / 94, 28 apart) ---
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
        float rowY = 178.f;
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
            rowY -= 28.f;
        }

        // --- Values row (y 66): clearly below the RGB slider (y 94) ---
        // RGB slider thumb spans roughly y 85..103; the label spans
        // roughly y 60..72, leaving a ~13-unit clear gap. This is the
        // v0.2.0 bug fix: previously the label sat at y 78, on top of
        // the RGB row at y 71.
        m_valueLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_valueLabel->setScale(0.85f);
        m_valueLabel->setPosition({size.width / 2.f, 66.f});
        m_mainLayer->addChild(m_valueLabel);

        // --- Buttons (y 32, clear of the values row) ---
        auto applyBtn = textButton(
            "Apply", 110, "GJ_button_01.png", 0.7f,
            this, menu_selector(GlitchPopup::onApply)
        );
        applyBtn->setPosition({size.width / 2.f - 125.f, 32.f});
        menu->addChild(applyBtn);

        auto removeBtn = textButton(
            "Remove last", 110, "GJ_button_04.png", 0.55f,
            this, menu_selector(GlitchPopup::onRemoveLast)
        );
        removeBtn->setPosition({size.width / 2.f, 32.f});
        menu->addChild(removeBtn);

        auto cancelBtn = textButton(
            "Cancel", 110, "GJ_button_04.png", 0.7f,
            this, menu_selector(GlitchPopup::onCancel)
        );
        cancelBtn->setPosition({size.width / 2.f + 125.f, 32.f});
        menu->addChild(cancelBtn);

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
        for (int i = 0; i < kPresetCount; i++) {
            m_presetSprites[i]->setColor(
                i == m_presetIndex ? ccColor3B{120, 255, 120} : ccColor3B{255, 255, 255}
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
                    "Undo removes it, or use <cy>Remove last</c> in the panel.",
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

    void onCancel(CCObject*) {
        this->onClose(nullptr);
    }

public:
    static GlitchPopup* create(LevelEditorLayer* editor) {
        auto ret = new GlitchPopup();
        if (ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

} // namespace

class $modify(CubeCutEditorUI, EditorUI) {
    void onCubeCut(CCObject* sender) {
        if (auto popup = GlitchPopup::create(m_editorLayer)) {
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

        // Top center, but lower than v0.1.0 so the button clears the
        // editor's top slider (verified overlapping on Galaxy A16).
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width / 2.f, winSize.height - 78.f});
        this->addChild(menu, 100);

        return true;
    }
};
