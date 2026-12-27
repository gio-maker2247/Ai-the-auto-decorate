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
    int accentColor;
};

static std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

static Palette paletteFor(const std::string& rawStyle) {
    const auto style = lower(rawStyle);
    if (style.find("ice") != std::string::npos) return {2, 3, 4};
    if (style.find("fantasy") != std::string::npos) return {3, 4, 2};
    if (style.find("anime") != std::string::npos) return {2, 3, 1};
    if (style.find("minecraft") != std::string::npos) return {3, 4, 1};
    if (style.find("fire") != std::string::npos) return {1, 2, 3};
    if (style.find("cyberpunk") != std::string::npos) return {3, 1, 4};
    return {1, 2, 3}; // AI Neon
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

// Build a complete visual treatment from editor objects. The source gameplay
// block is left untouched; generated pieces are marked decoration/no-touch.
static void appendDecoratedBlock(std::ostringstream& out, GameObject* source,
    const Palette& palette, const std::string& rawFeature, bool lowDetail, int variation) {
    const auto feature = lower(rawFeature);
    const auto pos = source->getPosition();
    const float sx = std::max(0.1f, source->m_scaleX);
    const float sy = std::max(0.1f, source->m_scaleY);
    const float rotation = source->getRotation();

    // Outer silhouette and inset frame form the block's decorated body.
    appendObject(out, 467, pos.x, pos.y, sx, sy, rotation,
        palette.mainColor, palette.detailColor, 2);

    if (feature.find("minimal") != std::string::npos) {
        appendObject(out, 485, pos.x, pos.y, sx * 0.48f, sy * 0.48f,
            rotation, palette.detailColor, palette.accentColor, 3);
        return;
    }

    appendObject(out, 496, pos.x, pos.y, sx * 0.82f, sy * 0.82f,
        rotation, palette.detailColor, palette.accentColor, 3);

    if (feature.find("crystal") != std::string::npos) {
        appendObject(out, variation % 2 == 0 ? 485 : 486, pos.x, pos.y,
            sx * 0.64f, sy * 0.64f, rotation, palette.accentColor,
            palette.mainColor, 4);
        if (!lowDetail) {
            appendObject(out, 1020, pos.x, pos.y, sx * 0.28f, sy * 0.28f,
                -rotation, palette.detailColor, palette.accentColor, 5);
        }
        return;
    }

    if (feature.find("ornate") != std::string::npos) {
        appendObject(out, variation % 2 == 0 ? 485 : 486, pos.x, pos.y,
            sx * 0.56f, sy * 0.56f, rotation, palette.accentColor,
            palette.detailColor, 4);
        if (!lowDetail) {
            const float side = variation % 2 == 0 ? 1.f : -1.f;
            appendObject(out, 86, pos.x + side * 8.f * sx, pos.y + 8.f * sy,
                sx * 0.18f, sy * 0.18f, 0.f, palette.accentColor,
                palette.mainColor, 5);
            appendObject(out, 86, pos.x - side * 8.f * sx, pos.y - 8.f * sy,
                sx * 0.18f, sy * 0.18f, 0.f, palette.accentColor,
                palette.mainColor, 5);
        }
        return;
    }

    if (feature.find("tech") != std::string::npos) {
        appendObject(out, 485, pos.x, pos.y, sx * 0.44f, sy * 0.44f,
            rotation, palette.detailColor, palette.accentColor, 4);
        if (!lowDetail) {
            const float side = variation % 2 == 0 ? 1.f : -1.f;
            appendObject(out, 86, pos.x + side * 10.f * sx, pos.y + 10.f * sy,
                sx * 0.20f, sy * 0.20f, 0.f, palette.accentColor,
                palette.detailColor, 5);
        }
        return;
    }

    // Glow/default treatment.
    appendObject(out, variation % 2 == 0 ? 485 : 486, pos.x, pos.y,
        sx * 0.52f, sy * 0.52f, rotation,
        palette.detailColor, palette.accentColor, 4);
    if (!lowDetail) {
        appendObject(out, 1020, pos.x, pos.y, sx * 0.34f, sy * 0.34f,
            -rotation, palette.accentColor, palette.detailColor, 5);
    }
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
        const auto style = Mod::get()->getSettingValue<std::string>("style-prompt");
        const auto feature = Mod::get()->getSettingValue<std::string>("feature-preset");
        const bool lowDetail = Mod::get()->getSettingValue<bool>("low-detail");
        const int maxBlocks = Mod::get()->getSettingValue<int>("max-blocks-per-run");
        auto message = fmt::format(
            "STYLE: {}\\nFEATURE: {}\\nDETAIL: {}\\nBLOCK LIMIT: {}\\n\\nThese presets control the generated decoration pieces. Change them in Geode > Mods > AI AUTO DECORATOR > Settings.",
            style, feature, lowDetail ? "LOW" : "HIGH", maxBlocks);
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
        const bool lowDetail = Mod::get()->getSettingValue<bool>("low-detail");
        const int maxBlocks = std::clamp(
            Mod::get()->getSettingValue<int>("max-blocks-per-run"), 1, 500);
        const auto palette = ai_decorator::paletteFor(style);
        std::ostringstream objectData;

        int supportedBlocks = 0;
        for (auto object : CCArrayExt<GameObject*>(selected)) {
            if (!object || object->m_objectType != GameObjectType::Solid) continue;
            if (supportedBlocks >= maxBlocks) break;
            ai_decorator::appendDecoratedBlock(
                objectData, object, palette, feature, lowDetail, supportedBlocks);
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
                "DECORATION FAILED\\n\\nGeometry Dash could not create the decoration pieces.", "OK")->show();
            return;
        }

        for (auto object : CCArrayExt<GameObject*>(generated)) {
            if (!object) continue;
            object->m_isDecoration = true;
            object->m_isDecoration2 = true;
            object->m_isNoTouch = true;
        }

        auto message = fmt::format(
            "DECORATION GENERATED\\n\\nBlocks processed: {}\\nDecoration pieces created: {}\\nSTYLE: {}\\nFEATURE: {}\\nDETAIL: {}\\n\\nOriginal gameplay blocks were not recolored or changed.",
            supportedBlocks, generated->count(), style, feature, lowDetail ? "LOW" : "HIGH");
        FLAlertLayer::create("AI AUTO DECORATOR", message, "OK")->show();
    }
};
