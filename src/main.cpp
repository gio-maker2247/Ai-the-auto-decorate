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
struct Palette { int mainColor; int detailColor; int accentColor; };

static std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

static Palette paletteForStyle(const std::string& rawStyle) {
    auto style = lower(rawStyle);
    if (style.find("anime") != std::string::npos || style.find("fate") != std::string::npos)
        return {2, 3, 4};
    if (style.find("fantasy") != std::string::npos || style.find("legend") != std::string::npos)
        return {3, 4, 2};
    if (style.find("minecraft") != std::string::npos)
        return {3, 4, 1};
    if (style.find("fire") != std::string::npos)
        return {1, 2, 3};
    if (style.find("ice") != std::string::npos)
        return {2, 3, 4};
    return {1, 2, 3};
}

static Palette paletteForVariation(int variation) {
    switch (variation % 5) {
        case 0: return {1, 2, 3}; // neon cyan
        case 1: return {2, 3, 4}; // anime / ice
        case 2: return {3, 4, 2}; // fantasy
        case 3: return {1, 3, 4}; // fire
        default: return {3, 4, 1}; // voxel
    }
}

static void number(std::ostringstream& out, float value) {
    out << std::fixed << std::setprecision(2) << value;
}

static void appendObject(std::ostringstream& out, int objectID, float x, float y,
    float scaleX, float scaleY, float rotation, int color, int detailColor, int zOrder) {
    out << "1," << objectID << ",2,";
    number(out, x);
    out << ",3,";
    number(out, y);
    out << ",6,";
    number(out, rotation);
    out << ",21," << color << ",22," << detailColor << ",24,1,25," << zOrder << ",128,";
    number(out, scaleX);
    out << ",129,";
    number(out, scaleY);
    out << ";";
}

static void appendBlockDecoration(std::ostringstream& out, GameObject* source,
    const Palette& palette, bool lowDetail, int variation) {
    const auto pos = source->getPosition();
    const float sx = std::max(0.1f, source->m_scaleX);
    const float sy = std::max(0.1f, source->m_scaleY);

    appendObject(out, 467, pos.x, pos.y, sx, sy, source->getRotation(),
        palette.mainColor, palette.detailColor, 2);
    appendObject(out, variation % 2 == 0 ? 485 : 486, pos.x, pos.y,
        sx * 0.52f, sy * 0.52f, source->getRotation(),
        palette.detailColor, palette.accentColor, 3);

    if (lowDetail) return;

    appendObject(out, 1020, pos.x, pos.y, sx * 0.34f, sy * 0.34f,
        -source->getRotation(), palette.accentColor, palette.detailColor, 4);
    const float side = (variation % 2 == 0) ? 1.f : -1.f;
    appendObject(out, 86, pos.x + side * 9.f * sx, pos.y + 9.f * sy,
        sx * 0.20f, sy * 0.20f, 0.f, palette.accentColor, palette.mainColor, 4);
    appendObject(out, 496, pos.x, pos.y, sx * 0.76f, sy * 0.76f,
        source->getRotation(), palette.detailColor, palette.accentColor, 3);
}
} // namespace ai_decorator

class $modify(AIAD_EditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto menu = this->getChildByID("playback-menu");
        if (!menu) {
            log::warn("[AI AUTO DECORATOR] playback-menu not found");
            return true;
        }
        auto sprite = ButtonSprite::create("AUTO DECORATE");
        sprite->setScale(0.88f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AIAD_EditorUI::onAIAutoDecorate));
        button->setID("ai-auto-decorator-button"_spr);
        menu->addChild(button);
        m_uiItems->addObject(button);

        auto settingsSprite = ButtonSprite::create("SETTINGS");
        settingsSprite->setScale(0.88f);
        auto settingsButton = CCMenuItemSpriteExtra::create(
            settingsSprite, this, menu_selector(AIAD_EditorUI::onAIDecoratorSettings));
        settingsButton->setID("ai-auto-decorator-settings-button"_spr);
        menu->addChild(settingsButton);
        m_uiItems->addObject(settingsButton);
        menu->updateLayout();
        return true;
    }

    void onAIDecoratorSettings(CCObject*) {
        auto style = Mod::get()->getSettingValue<std::string>("style-prompt");
        auto autoStyle = Mod::get()->getSettingValue<bool>("auto-style");
        auto lowDetail = Mod::get()->getSettingValue<bool>("low-detail");
        auto autoColor = Mod::get()->getSettingValue<bool>("auto-colorize");
        auto maxBlocks = Mod::get()->getSettingValue<int>("max-blocks-per-run");
        auto message = fmt::format(
            "CURRENT SETTINGS\\n\\nStyle: {}\\nAutomatic style: {}\\nAutomatic block colors: {}\\nDetail: {}\\nMaximum blocks per run: {}\\n\\nTo change these options, open Geode, go to Mods, select AI AUTO DECORATOR, then open its Settings.",
            style, autoStyle ? "ON" : "OFF", autoColor ? "ON" : "OFF", lowDetail ? "LOW" : "HIGH", maxBlocks);
        FLAlertLayer::create("AI AUTO DECORATOR SETTINGS", message, "OK")->show();
    }

    void onAIAutoDecorate(CCObject*) {
        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("AI AUTO DECORATOR", "NO OBJECTS FOUND", "OK")->show();
            return;
        }

        auto style = Mod::get()->getSettingValue<std::string>("style-prompt");
        auto lowDetail = Mod::get()->getSettingValue<bool>("low-detail");
        const bool autoStyle = Mod::get()->getSettingValue<bool>("auto-style");
        const bool autoColorize = Mod::get()->getSettingValue<bool>("auto-colorize");
        const int maxBlocks = std::clamp(
            Mod::get()->getSettingValue<int>("max-blocks-per-run"), 1, 5000);
        std::ostringstream objectData;
        int supportedBlocks = 0;

        for (auto object : CCArrayExt<GameObject*>(selected)) {
            if (!object || object->m_objectType != GameObjectType::Solid) continue;
            if (supportedBlocks >= maxBlocks) break;
            auto palette = autoStyle
                ? ai_decorator::paletteForVariation(supportedBlocks)
                : ai_decorator::paletteForStyle(style);
            if (autoColorize) {
                if (object->m_baseColor) object->m_baseColor->m_colorID = palette.mainColor;
                if (object->m_detailColor) object->m_detailColor->m_colorID = palette.detailColor;
                object->updateObjectEditorColor();
            }
            ai_decorator::appendBlockDecoration(objectData, object, palette, lowDetail, supportedBlocks);
            ++supportedBlocks;
        }

        if (supportedBlocks == 0) {
            FLAlertLayer::create("AI AUTO DECORATOR",
                "NO SUPPORTED BLOCKS FOUND\\n\\nSelect solid blocks and try again.", "OK")->show();
            return;
        }

        auto generated = m_editorLayer->createObjectsFromString(objectData.str(), false, false);
        if (!generated || generated->count() == 0) {
            FLAlertLayer::create("AI AUTO DECORATOR",
                "DECORATION FAILED\\n\\nGeometry Dash could not create the decoration objects.", "OK")->show();
            return;
        }

        for (auto object : CCArrayExt<GameObject*>(generated)) {
            if (!object) continue;
            object->m_isDecoration = true;
            object->m_isDecoration2 = true;
            object->m_isNoTouch = true;
        }

        auto message = fmt::format(
            "DECORATION COMPLETE\\n\\nBlocks decorated: {}\\nDecoration pieces: {}\\nStyle preset: {}\\nDetail mode: {}\\n\\nProcedural alpha: advanced styles and very large selections are still in development.",
            supportedBlocks, generated->count(), style, lowDetail ? "LOW" : "HIGH");
        FLAlertLayer::create("AI AUTO DECORATOR", message, "OK")->show();
    }
};
