#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cctype>
#include <string>
#include <fmt/format.h>

using namespace geode::prelude;

namespace ai_decorator {
struct Palette { int baseChannel; int detailChannel; };

static std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

// Channel IDs are intentionally kept internal: users choose a visual preset,
// while the code maps STYLE + FEATURE to coordinated GD color channels.
static Palette paletteFor(const std::string& styleRaw, const std::string& featureRaw) {
    const auto style = lower(styleRaw);
    const auto feature = lower(featureRaw);

    if (style.find("ice") != std::string::npos)
        return feature.find("glow") != std::string::npos ? Palette{2, 3} : Palette{3, 4};
    if (style.find("fantasy") != std::string::npos || style.find("ornate") != std::string::npos)
        return feature.find("crystal") != std::string::npos ? Palette{3, 4} : Palette{4, 2};
    if (style.find("anime") != std::string::npos || style.find("fate") != std::string::npos)
        return feature.find("tech") != std::string::npos ? Palette{1, 4} : Palette{2, 3};
    if (style.find("fire") != std::string::npos)
        return feature.find("minimal") != std::string::npos ? Palette{1, 2} : Palette{3, 4};
    if (style.find("minecraft") != std::string::npos || style.find("voxel") != std::string::npos)
        return Palette{4, 2};
    // Default AI Neon: cyan/blue base with magenta accent channel.
    if (feature.find("crystal") != std::string::npos) return {2, 4};
    if (feature.find("ornate") != std::string::npos) return {3, 2};
    if (feature.find("minimal") != std::string::npos) return {1, 1};
    if (feature.find("tech") != std::string::npos) return {1, 4};
    return {1, 3};
}

static bool recolorObject(GameObject* object, const Palette& palette) {
    if (!object) return false;
    bool changed = false;
    if (object->m_baseColor) {
        object->m_baseColor->m_colorID = palette.baseChannel;
        changed = true;
    }
    if (object->m_detailColor) {
        object->m_detailColor->m_colorID = palette.detailChannel;
        changed = true;
    }
    if (changed) object->updateObjectEditorColor();
    return changed;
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
        sprite->setScale(0.78f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AIAD_EditorUI::onAIAutoDecorate));
        button->setID("ai-auto-decorator-button"_spr);
        menu->addChild(button);
        m_uiItems->addObject(button);

        auto settingsSprite = ButtonSprite::create("SETTINGS");
        settingsSprite->setScale(0.78f);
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
        auto feature = Mod::get()->getSettingValue<std::string>("feature-preset");
        auto autoColor = Mod::get()->getSettingValue<bool>("auto-colorize");
        auto maxBlocks = Mod::get()->getSettingValue<int>("max-blocks-per-run");
        auto message = fmt::format(
            "STYLE: {}\\nFEATURE: {}\\nAUTO COLOR: {}\\nMAX BLOCKS: {}\\n\\nChange STYLE and FEATURE in Geode > Mods > AI AUTO DECORATOR > Settings.\\n\\nThe selected presets are mapped to coordinated color channels internally.",
            style, feature, autoColor ? "ON" : "OFF", maxBlocks);
        FLAlertLayer::create("AI AUTO DECORATOR SETTINGS", message, "OK")->show();
    }

    void onAIAutoDecorate(CCObject*) {
        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("AI AUTO DECORATOR", "NO OBJECTS FOUND", "OK")->show();
            return;
        }

        const auto style = Mod::get()->getSettingValue<std::string>("style-prompt");
        const auto feature = Mod::get()->getSettingValue<std::string>("feature-preset");
        const bool autoColorize = Mod::get()->getSettingValue<bool>("auto-colorize");
        const int maxBlocks = std::clamp(
            Mod::get()->getSettingValue<int>("max-blocks-per-run"), 1, 5000);
        const auto palette = ai_decorator::paletteFor(style, feature);

        int changed = 0;
        int scanned = 0;
        for (auto object : CCArrayExt<GameObject*>(selected)) {
            if (!object || object->m_objectType != GameObjectType::Solid) continue;
            if (scanned >= maxBlocks) break;
            ++scanned;
            if (autoColorize && ai_decorator::recolorObject(object, palette)) ++changed;
        }

        if (scanned == 0) {
            FLAlertLayer::create("AI AUTO DECORATOR",
                "NO SUPPORTED BLOCKS FOUND\\n\\nSelect solid blocks and try again.", "OK")->show();
            return;
        }

        auto message = fmt::format(
            "STYLE APPLIED\\n\\nSelected blocks processed: {}\\nBlocks recolored: {}\\nStyle: {}\\nFeature: {}\\n\\nNo extra objects were created. This version applies the selected palette to each block's existing base/detail color channels.",
            scanned, changed, style, feature);
        FLAlertLayer::create("AI AUTO DECORATOR", message, "OK")->show();
    }
};
