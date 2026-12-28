#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <fmt/format.h>

using namespace geode::prelude;

namespace ai_decorator {
struct Palette { float mainHue; float detailHue; float accentHue; };

static std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}
static Palette paletteFor(const std::string& rawStyle) {
    const auto style = lower(rawStyle);
    if (style.find("ice") != std::string::npos) return {190.f, 210.f, 165.f};
    if (style.find("void") != std::string::npos) return {265.f, 285.f, 225.f};
    if (style.find("fantasy") != std::string::npos) return {285.f, 45.f, 165.f};
    if (style.find("anime") != std::string::npos) return {325.f, 195.f, 45.f};
    if (style.find("minecraft") != std::string::npos) return {105.f, 35.f, 165.f};
    if (style.find("fire") != std::string::npos) return {12.f, 35.f, 52.f};
    if (style.find("cyberpunk") != std::string::npos) return {285.f, 185.f, 325.f};
    if (style.find("neon") != std::string::npos) return {185.f, 285.f, 45.f};
    return {205.f, 255.f, 45.f};
}
static void number(std::ostringstream& out, float value) {
    out << std::fixed << std::setprecision(2) << value;
}
static void appendObject(std::ostringstream& out, int id, float x, float y,
    float sx, float sy, float rotation, float mainHue, float detailHue, int z) {
    // White base channel with per-object HSV embedded in the level object string.
    out << "1," << id << ",2,"; number(out,x); out << ",3,"; number(out,y);
    out << ",6,"; number(out,rotation);
    out << ",21,1011,22,1011,24,1,25," << z << ",128,";
    number(out,sx); out << ",129,"; number(out,sy);
    out << ",41,1,42,1,43,"; number(out,mainHue);
    out << "a100a100a1a1,44,"; number(out,detailHue);
    out << "a100a100a1a1;";
}
static void appendDecoratedBlock(std::ostringstream& out, GameObject* source,
    const Palette& palette, const std::string& rawStyle, const std::string& rawFeature, bool lowDetail, int variation) {
    const auto style = lower(rawStyle);
    const auto feature = lower(rawFeature);
    const auto pos = source->getPosition();
    const float sx = std::max(0.1f, source->m_scaleX);
    const float sy = std::max(0.1f, source->m_scaleY);
    const float rotation = source->getRotation();

    // Whitelist contains only decorative block panels/corners: never hazards or portals.
    constexpr int basePanel = 76;       // Mechanical Square
    constexpr int bevelPanel = 70;      // Beveled Top Square
    constexpr int innerPanel = 73;      // Beveled Inner Square
    constexpr int topPanel = 77;        // Mechanical Top Square
    constexpr int innerMechanical = 80; // Mechanical Inner Square
    constexpr int cornerOuter = 71;     // Beveled Outer Corner
    constexpr int cornerInner = 72;     // Beveled Inner Corner
    constexpr int mechanicalOuter = 78; // Mechanical Outer Corner

    const bool minimal = feature.find("minimal") != std::string::npos;
    const bool ornate = feature.find("ornate") != std::string::npos;
    const bool crystal = feature.find("crystal") != std::string::npos;
    const bool tech = feature.find("tech") != std::string::npos;
    const int phase = variation % 4;
    const float baseHue = palette.mainHue + phase * 3.f;
    const float detailHue = palette.detailHue;
    const float accentHue = palette.accentHue;
    const float tileX = 15.f * sx;
    const float tileY = 15.f * sy;

    // Each STYLE category gets its own recognizable vanilla-object recipe.
    // Feature presets still refine that recipe; they do not replace the style.
    int outerId = bevelPanel;
    int middleId = innerPanel;
    int coreId = topPanel;
    int frameId = innerMechanical;
    int motifId = cornerInner;
    float outerScale = 0.92f, middleScale = 0.74f, coreScale = 0.48f;
    float motifRotation = rotation;
    if (style.find("anime") != std::string::npos) {
        outerId = 70; middleId = 73; coreId = 77; frameId = 72; motifId = 71;
        middleScale = 0.80f; coreScale = 0.56f; motifRotation += 45.f;
    } else if (style.find("fantasy") != std::string::npos) {
        outerId = 71; middleId = 72; coreId = 73; frameId = 78; motifId = 72;
        outerScale = 0.88f; middleScale = 0.68f; coreScale = 0.42f;
        motifRotation += 45.f;
    } else if (style.find("cyberpunk") != std::string::npos) {
        outerId = 76; middleId = 80; coreId = 77; frameId = 78; motifId = 71;
        middleScale = 0.76f; coreScale = 0.52f;
    } else if (style.find("minecraft") != std::string::npos) {
        outerId = 76; middleId = 77; coreId = 80; frameId = 71; motifId = 78;
        outerScale = 0.94f; middleScale = 0.70f; coreScale = 0.44f;
    } else if (style.find("fire") != std::string::npos) {
        outerId = 70; middleId = 71; coreId = 78; frameId = 72; motifId = 77;
        middleScale = 0.72f; coreScale = 0.46f; motifRotation += 45.f;
    } else if (style.find("ice") != std::string::npos) {
        outerId = 73; middleId = 70; coreId = 72; frameId = 80; motifId = 71;
        outerScale = 0.90f; middleScale = 0.72f; coreScale = 0.40f;
    } else if (style.find("neon") != std::string::npos) {
        outerId = 76; middleId = 70; coreId = 77; frameId = 80; motifId = 78;
        middleScale = 0.78f; coreScale = 0.50f;
    }

    appendObject(out, basePanel, pos.x, pos.y, sx * outerScale, sy * outerScale,
        rotation, baseHue, detailHue, 3);
    appendObject(out, outerId, pos.x, pos.y, sx * middleScale, sy * middleScale,
        rotation, detailHue, accentHue, 4);
    appendObject(out, middleId, pos.x, pos.y, sx * coreScale, sy * coreScale,
        rotation, accentHue, baseHue, 5);
    if (!minimal) {
        appendObject(out, feature.find("tech") != std::string::npos ? topPanel : frameId,
            pos.x, pos.y, sx * 0.32f, sy * 0.32f, rotation,
            baseHue, accentHue, 6);
        appendObject(out, (crystal || style.find("fantasy") != std::string::npos) ? motifId : coreId,
            pos.x, pos.y, sx * 0.19f, sy * 0.19f, motifRotation,
            accentHue, detailHue, 7);
    }

    if (lowDetail || minimal) return;

    const int cornerId = tech ? mechanicalOuter : motifId;
    const float insetX = tileX * 0.43f;
    const float insetY = tileY * 0.43f;
    const float cornerScaleX = sx * (crystal ? 0.13f : 0.16f);
    const float cornerScaleY = sy * (crystal ? 0.13f : 0.16f);
    for (int ix : {-1, 1}) {
        for (int iy : {-1, 1}) {
            appendObject(out, cornerId, pos.x + ix * insetX, pos.y + iy * insetY,
                cornerScaleX, cornerScaleY, rotation, accentHue, detailHue, 8);
        }
    }
}

}
// Real in-editor settings window. Every choice is saved immediately to Geode settings.
class AIADSettingsPanel : public CCLayerColor {
    std::vector<std::string> m_styles{"AI Neon","Cyberpunk","Anime","Fantasy","Minecraft","Fire","Ice"};
    std::vector<std::string> m_features{"Glow","Tech","Ornate","Crystal","Minimal"};
    CCLabelBMFont* m_styleLabel = nullptr;
    CCLabelBMFont* m_featureLabel = nullptr;
    CCLabelBMFont* m_detailLabel = nullptr;
    CCLabelBMFont* m_limitLabel = nullptr;

    void addButton(CCMenu* menu, const char* text, SEL_MenuHandler callback, float x, float y, float scale=0.55f) {
        auto spr=ButtonSprite::create(text,"goldFont.fnt","GJ_button_01.png",scale);
        auto item=CCMenuItemSpriteExtra::create(spr,this,callback);
        item->setPosition({x,y}); menu->addChild(item);
    }
    void addLabel(const char* text, float x, float y, float size=0.42f) {
        auto label=CCLabelBMFont::create(text,"bigFont.fnt");
        label->setScale(size); label->setPosition({x,y}); label->setColor({110,235,255});
        this->addChild(label);
    }
    void refreshValues() {
        auto style=Mod::get()->getSettingValue<std::string>("style-prompt");
        auto feature=Mod::get()->getSettingValue<std::string>("feature-preset");
        auto low=Mod::get()->getSettingValue<bool>("low-detail");
        auto limit=Mod::get()->getSettingValue<int>("max-blocks-per-run");
        m_styleLabel->setString(style.c_str());
        m_featureLabel->setString(feature.c_str());
        m_detailLabel->setString(low?"LOW DETAIL: ON":"LOW DETAIL: OFF");
        auto s=fmt::format("BLOCK LIMIT: {}",limit); m_limitLabel->setString(s.c_str());
    }
    void cycle(std::string key, const std::vector<std::string>& values, int dir) {
        auto current=Mod::get()->getSettingValue<std::string>(key);
        auto it=std::find(values.begin(),values.end(),current);
        int index=it==values.end()?0:static_cast<int>(it-values.begin());
        index=(index+dir+static_cast<int>(values.size()))%static_cast<int>(values.size());
        Mod::get()->setSettingValue<std::string>(key,values[index]); refreshValues();
    }
    void onStylePrev(CCObject*) { cycle("style-prompt",m_styles,-1); }
    void onStyleNext(CCObject*) { cycle("style-prompt",m_styles,1); }
    void onFeaturePrev(CCObject*) { cycle("feature-preset",m_features,-1); }
    void onFeatureNext(CCObject*) { cycle("feature-preset",m_features,1); }
    void onDetail(CCObject*) {
        bool v=Mod::get()->getSettingValue<bool>("low-detail");
        Mod::get()->setSettingValue<bool>("low-detail",!v); refreshValues();
    }
    void onLimitDown(CCObject*) {
        int v=Mod::get()->getSettingValue<int>("max-blocks-per-run");
        Mod::get()->setSettingValue<int>("max-blocks-per-run",std::max(1,v-25)); refreshValues();
    }
    void onLimitUp(CCObject*) {
        int v=Mod::get()->getSettingValue<int>("max-blocks-per-run");
        Mod::get()->setSettingValue<int>("max-blocks-per-run",std::min(500,v+25)); refreshValues();
    }
    void onClose(CCObject*) { this->removeFromParentAndCleanup(true); }
public:
    static AIADSettingsPanel* create() {
        auto ret=new AIADSettingsPanel();
        if(ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
    bool init() override {
        if(!CCLayerColor::initWithColor({5,10,28,225})) return false;
        this->setTouchEnabled(true); this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500); this->registerWithTouchDispatcher();
        auto win=CCDirector::sharedDirector()->getWinSize();
        auto panel=CCScale9Sprite::create("GJ_square05.png");
        panel->setContentSize({win.width*0.82f,win.height*0.78f});
        panel->setPosition({win.width/2,win.height/2}); this->addChild(panel);
        addLabel("AI AUTO DECORATOR",win.width/2,win.height*.82f,.62f);
        addLabel("NEON BLOCK DESIGN SYSTEM",win.width/2,win.height*.765f,.34f);
        addLabel("STYLE",win.width*.32f,win.height*.68f,.42f);
        addLabel("FEATURE",win.width*.32f,win.height*.54f,.42f);
        addLabel("LOW DETAIL",win.width*.32f,win.height*.40f,.42f);
        addLabel("BLOCK LIMIT",win.width*.32f,win.height*.27f,.42f);
        m_styleLabel=CCLabelBMFont::create("AI Neon","goldFont.fnt"); m_styleLabel->setScale(.52f); m_styleLabel->setPosition({win.width*.52f,win.height*.68f}); this->addChild(m_styleLabel);
        m_featureLabel=CCLabelBMFont::create("Glow","goldFont.fnt"); m_featureLabel->setScale(.52f); m_featureLabel->setPosition({win.width*.52f,win.height*.54f}); this->addChild(m_featureLabel);
        m_detailLabel=CCLabelBMFont::create("LOW DETAIL: OFF","goldFont.fnt"); m_detailLabel->setScale(.42f); m_detailLabel->setPosition({win.width*.52f,win.height*.40f}); this->addChild(m_detailLabel);
        m_limitLabel=CCLabelBMFont::create("BLOCK LIMIT: 250","goldFont.fnt"); m_limitLabel->setScale(.42f); m_limitLabel->setPosition({win.width*.52f,win.height*.27f}); this->addChild(m_limitLabel);
        auto menu=CCMenu::create(); menu->setPosition({0,0}); this->addChild(menu);
        addButton(menu,"<",menu_selector(AIADSettingsPanel::onStylePrev),win.width*.40f,win.height*.68f);
        addButton(menu,">",menu_selector(AIADSettingsPanel::onStyleNext),win.width*.64f,win.height*.68f);
        addButton(menu,"<",menu_selector(AIADSettingsPanel::onFeaturePrev),win.width*.40f,win.height*.54f);
        addButton(menu,">",menu_selector(AIADSettingsPanel::onFeatureNext),win.width*.64f,win.height*.54f);
        addButton(menu,"TOGGLE",menu_selector(AIADSettingsPanel::onDetail),win.width*.75f,win.height*.40f,.42f);
        addButton(menu,"-",menu_selector(AIADSettingsPanel::onLimitDown),win.width*.40f,win.height*.27f);
        addButton(menu,"+",menu_selector(AIADSettingsPanel::onLimitUp),win.width*.64f,win.height*.27f);
        addButton(menu,"DONE",menu_selector(AIADSettingsPanel::onClose),win.width*.525f,win.height*.17f,.62f);
        addButton(menu,"CLOSE",menu_selector(AIADSettingsPanel::onClose),win.width*.62f,win.height*.17f,.62f);
        refreshValues(); return true;
    }
    bool ccTouchBegan(CCTouch*,CCEvent*) override { return true; }
};

class $modify(AIAD_EditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if(!EditorUI::init(layer)) return false;
        auto menu=this->getChildByID("playback-menu");
        if(!menu) { log::warn("[AI AUTO DECORATOR] playback-menu not found"); return true; }
        auto sprite=ButtonSprite::create("AUTO DECORATE"); sprite->setScale(.78f);
        auto button=CCMenuItemSpriteExtra::create(sprite,this,menu_selector(AIAD_EditorUI::onAIAutoDecorate));
        button->setID("ai-auto-decorator-button"_spr); menu->addChild(button); m_uiItems->addObject(button);
        auto ss=ButtonSprite::create("SETTINGS"); ss->setScale(.78f);
        auto sb=CCMenuItemSpriteExtra::create(ss,this,menu_selector(AIAD_EditorUI::onAIDecoratorSettings));
        sb->setID("ai-auto-decorator-settings-button"_spr); menu->addChild(sb); m_uiItems->addObject(sb);
        menu->updateLayout(); return true;
    }
    void onAIDecoratorSettings(CCObject*) {
        if(auto panel=AIADSettingsPanel::create()) CCDirector::sharedDirector()->getRunningScene()->addChild(panel,1000);
    }
    void onAIAutoDecorate(CCObject*) {
        auto selected=this->getSelectedObjects();
        if(!selected || !selected->count()) { FLAlertLayer::create("AI AUTO DECORATOR","NO OBJECTS FOUND","OK")->show(); return; }
        const auto style=Mod::get()->getSettingValue<std::string>("style-prompt");
        const auto feature=Mod::get()->getSettingValue<std::string>("feature-preset");
        const bool low=Mod::get()->getSettingValue<bool>("low-detail");
        const int limit=std::clamp(Mod::get()->getSettingValue<int>("max-blocks-per-run"),1,500);
        const auto palette=ai_decorator::paletteFor(style);
        std::ostringstream data; int processed=0;
        for(auto object:CCArrayExt<GameObject*>(selected)) {
            if(!object || object->m_objectType!=GameObjectType::Solid || processed>=limit) continue;
            // Preserve the original gameplay block. Decoration is created
            // as separate objects to avoid unsafe color-channel access.
            ai_decorator::appendDecoratedBlock(data,object,palette,style,feature,low,processed);
            ++processed;
        }
        if(!processed) { FLAlertLayer::create("AI AUTO DECORATOR","NO SUPPORTED SOLID BLOCKS FOUND","OK")->show(); return; }
        auto generated=m_editorLayer->createObjectsFromString(data.str(),false,false);
        if(!generated || !generated->count()) { FLAlertLayer::create("AI AUTO DECORATOR","DECORATION FAILED - NO DECORATION PIECES WERE CREATED","OK")->show(); return; }
        for(auto object:CCArrayExt<GameObject*>(generated)) if(object) {
            object->m_isDecoration=true; object->m_isDecoration2=true; object->m_isNoTouch=true;
        }
        FLAlertLayer::create("AI AUTO DECORATOR",
            fmt::format("AI STYLE APPLIED\n\nBlocks styled: {}\nDecoration layers: {}\nSTYLE: {}\nFEATURE: {}\n\nOriginal blocks and collisions are untouched. Generated pieces are decoration-only.",processed,generated->count(),style,feature),"OK")->show();
    }
};
