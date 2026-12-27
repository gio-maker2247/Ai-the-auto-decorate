#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class $modify(AIAD_EditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) {
            return false;
        }

        auto menu = CCMenu::create();
        menu->setID("ai-auto-decorator-menu"_spr);

        auto sprite = ButtonSprite::create("AUTO DECORATE");

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(AIAD_EditorUI::onAIAutoDecorate)
        );

        button->setID("ai-auto-decorator-button"_spr);
        menu->addChild(button);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width - 100.f, 55.f});

        this->addChild(menu, 999);

        return true;
    }

    void onAIAutoDecorate(CCObject*) {
        auto alert = FLAlertLayer::create(
            "AI AUTO DECORATOR",
            "ALFA SETTINGS\n\n"
            "Decoration target: Selected Objects\n"
            "Available styles: Custom Style\n"
            "Low Detail Mode: Configurable\n\n"
            "Decoration engine is not implemented yet.",
            "OK"
        );
        alert->show();
    }
};
