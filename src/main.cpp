#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>
#include <fmt/format.h>

using namespace geode::prelude;

namespace ai_decorator {

struct Palette {
    int mainColor;
    int detailColor;
};

static Palette paletteForStyle(std::string style) {
    std::transform(style.begin(), style.end(), style.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (style.find("fantasy") != std::string::npos) return {4, 1};
    if (style.find("anime") != std::string::npos) return {2, 3};
    if (style.find("minecraft") != std::string::npos) return {3, 4};
    return {1, 2};
}

static void appendNumber(std::ostringstream& out, float value) {
    out << std::fixed << std::setprecision(2) << value;
}

static void appendOutline(std::ostringstream& out, GameObject* source, Palette palette) {
    auto pos = source->getPosition();

    out << "1,467,2,";
    appendNumber(out, pos.x);
    out << ",3,";
    appendNumber(out, pos.y);
    out << ",6,";
    appendNumber(out, source->getRotation());
    out << ",21," << palette.mainColor
        << ",22," << palette.detailColor
        << ",24,1,25,1,128,";
    appendNumber(out, source->m_scaleX);
    out << ",129,";
    appendNumber(out, source->m_scaleY);
    out << ";";
}

static void appendDetail(std::ostringstream& out, GameObject* source, Palette palette) {
    auto pos = source->getPosition();

    out << "1,1021,2,";
    appendNumber(out, pos.x + 5.f * source->m_scaleX);
    out << ",3,";
    appendNumber(out, pos.y + 5.f * source->m_scaleY);
    out << ",21," << palette.detailColor
        << ",24,1,25,2,32,0.55;";
}

} // namespace ai_decorator

class $modify(AIAD_EditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) {
            return false;
        }

        // Attach directly to Geometry Dash's playback toolbar. This is the
        // same toolbar used by Layout Generator, so the button sits beside it
        // instead of floating over the editor at a device-dependent position.
        auto menu = this->getChildByID("playback-menu");
        if (!menu) {
            log::warn("[AI AUTO DECORATOR] playback-menu not found");
            return true;
        }

        auto sprite = ButtonSprite::create(
            "AUTO DECORATE",
            150,
            0,
            0.65f,
            false,
            "bigFont.fnt",
            "GJ_button_04.png",
            30.f
        );
        sprite->setScale(0.90f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(AIAD_EditorUI::onAIAutoDecorate)
        );

        button->setID("ai-auto-decorator-button"_spr);
        menu->addChild(button);
        m_uiItems->addObject(button);
        menu->updateLayout();

        return true;
    }

    void onAIAutoDecorate(CCObject*) {
        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("AI AUTO DECORATOR", "NO OBJECTS FOUND", "OK")->show();
            return;
        }

        auto style = Mod::get()->getSettingValue<std::string>("style-prompt");
        auto lowDetail = Mod::get()->getSettingValue<bool>("low-detail");
        auto palette = ai_decorator::paletteForStyle(style);

        std::ostringstream objectData;
        int supportedBlocks = 0;
        constexpr int MAX_BLOCKS_PER_RUN = 80;

        for (auto object : CCArrayExt<GameObject*>(selected)) {
            if (!object || object->m_objectType != GameObjectType::Solid) {
                continue;
            }

            if (supportedBlocks >= MAX_BLOCKS_PER_RUN) break;

            ai_decorator::appendOutline(objectData, object, palette);
            if (!lowDetail) {
                ai_decorator::appendDetail(objectData, object, palette);
            }
            ++supportedBlocks;
        }

        if (supportedBlocks == 0) {
            FLAlertLayer::create(
                "AI AUTO DECORATOR",
                "NO SUPPORTED BLOCKS FOUND\n\nSelect solid blocks and try again.",
                "OK"
            )->show();
            return;
        }

        auto generated = m_editorLayer->createObjectsFromString(
            objectData.str(), false, false
        );

        if (!generated || generated->count() == 0) {
            FLAlertLayer::create(
                "AI AUTO DECORATOR",
                "DECORATION FAILED\n\nGeometry Dash could not create the decoration objects.",
                "OK"
            )->show();
            return;
        }

        for (auto object : CCArrayExt<GameObject*>(generated)) {
            if (!object) continue;
            object->m_isDecoration = true;
            object->m_isDecoration2 = true;
            object->m_isNoTouch = true;
        }

        auto message = fmt::format(
            "DECORATION COMPLETE\n\nBlocks decorated: {}\nNew decoration objects: {}\nStyle palette: {}\nDetail mode: {}",
            supportedBlocks,
            generated->count(),
            style,
            lowDetail ? "LOW" : "HIGH"
        );

        FLAlertLayer::create("AI AUTO DECORATOR", message, "OK")->show();
    }
};
