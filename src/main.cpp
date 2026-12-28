#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <fmt/format.h>
#include <array>
#include <CustomObjectsAPI.hpp>

using namespace geode::prelude;

namespace ai_decorator {
static constexpr std::array<const char*,16> SPRITE_NAMES = {
    "neon","cyberpunk","anime","nature","minecraft","fire","ice","fantasy",
    "crystal","tech","space","pulse","circuit","solar","steel","prism"
};
static std::array<int,16> CUSTOM_OBJECT_IDS{};

static void registerCustomBlocks() {
    const auto modID = Mod::get()->getID();
    for (size_t i = 0; i < SPRITE_NAMES.size(); ++i) {
        const auto name = std::string(SPRITE_NAMES[i]);
        // The API's first argument is the actual custom sprite filename.
        // It creates a new object ID whose main texture is this mod-owned PNG.
        auto&& config = CustomObjectsAPI::registerCustomObject(
            fmt::format("{}/block-{}.png", modID, name), 30, 30
        );
        // Keep default batch mode 10 so the API includes this texture in its
        // generated spritesheet. Disabling batching skips sprite registration.
        config.setObjectType(GameObjectType::Decoration)
            .setBoxSize(30, 30);
        CUSTOM_OBJECT_IDS[i] = config.getObjectID();
    }
}

static int styleIndex(const std::string& rawStyle, const std::string& rawFeature, int variation) {
    auto style = rawStyle;
    std::transform(style.begin(), style.end(), style.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    auto feature = rawFeature;
    std::transform(feature.begin(), feature.end(), feature.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (feature.find("minimal") != std::string::npos) return 14; // brushed steel
    if (feature.find("crystal") != std::string::npos) return 8;
    if (feature.find("tech") != std::string::npos) return variation % 2 ? 12 : 9;
    if (feature.find("ornate") != std::string::npos) return 7;
    if (style.find("cyberpunk") != std::string::npos) return 1;
    if (style.find("anime") != std::string::npos) return 2;
    if (style.find("fantasy") != std::string::npos) return 7;
    if (style.find("minecraft") != std::string::npos) return 4;
    if (style.find("fire") != std::string::npos) return 5;
    if (style.find("ice") != std::string::npos) return 6;
    if (style.find("space") != std::string::npos) return 10;
    return variation % 2 ? 15 : 0;
}

static void appendCustomBlock(std::ostringstream& out, GameObject* source,
    const std::string& style, const std::string& feature, int variation) {
    const int index = styleIndex(style, feature, variation);
    const int objectID = CUSTOM_OBJECT_IDS[index];
    if (objectID <= 0) return;
    const auto pos = source->getPosition();
    out << "1," << objectID << ",2," << std::fixed << std::setprecision(2) << pos.x
        << ",3," << pos.y << ",6," << source->getRotation()
        << ",128," << std::max(0.1f, source->m_scaleX)
        << ",129," << std::max(0.1f, source->m_scaleY)
        << ",24,1,25,2;";
}
}
$execute {
    ai_decorator::registerCustomBlocks();
}

// 0.6.6-v2 custom sprite object pipeline. Settings are saved immediately to Geode.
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
        
        std::ostringstream data; int processed=0;
        for(auto object:CCArrayExt<GameObject*>(selected)) {
            if(!object || object->m_objectType!=GameObjectType::Solid || processed>=limit) continue;
            // Preserve the original gameplay block. Decoration is created
            // as separate objects to avoid unsafe color-channel access.
            ai_decorator::appendCustomBlock(data,object,style,feature,processed);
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
