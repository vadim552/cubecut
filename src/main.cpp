// CubeCut v0.1.0 - skeleton build.
//
// This first version only adds a CubeCut button to the level editor and
// opens an informational popup. It intentionally does NOT place triggers
// or modify the level in any way yet. The first real preset (Glitch)
// comes after this skeleton is verified on device.

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class $modify(CubeCutEditorUI, EditorUI) {
    void onCubeCut(CCObject* sender) {
        FLAlertLayer::create(
            "CubeCut",
            "One-click trigger presets are coming.\n"
            "First preset: <cg>Glitch</c>.\n"
            "This skeleton build does not modify your level yet.",
            "OK"
        )->show();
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

        auto label = CCLabelBMFont::create("CubeCut", "bigFont.fnt");
        label->setScale(0.35f);
        label->setPosition({ sprite->getContentSize().width / 2.f, -8.f });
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

        // Floating placement near the top center of the editor.
        // NOTE: exact placement must be verified on device (Galaxy A16)
        // and adjusted if it overlaps vanilla editor controls.
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({ winSize.width / 2.f, winSize.height - 45.f });
        this->addChild(menu, 100);

        return true;
    }
};
