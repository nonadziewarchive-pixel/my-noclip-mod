#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

// 1. Noclip Hook
class $modify(NoclipPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object == m_anticheatSpike) {
            return PlayLayer::destroyPlayer(player, object);
        }

        if (Mod::get()->getSettingValue<bool>("noclip-enabled")) {
            return;
        }

        PlayLayer::destroyPlayer(player, object);
    }
};

// 2. Simple Popup UI for your Mod Menu
class NoclipPopup : public geode::Popup<> {
protected:
    CCMenuItemToggler* m_toggle = nullptr;

    bool setup() override {
        this->setTitle("Noclip Mod");

        auto winSize = m_mainLayer->getContentSize();

        auto label = CCLabelBMFont::create("Enable Noclip", "bigFont.fnt");
        label->setScale(0.55f);
        label->setPosition({winSize.width / 2.f - 25.f, winSize.height / 2.f});
        m_mainLayer->addChild(label);

        m_toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(NoclipPopup::onToggle),
            0.8f
        );
        m_toggle->toggle(Mod::get()->getSettingValue<bool>("noclip-enabled"));
        m_toggle->setPosition({winSize.width / 2.f + 75.f, winSize.height / 2.f});

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->addChild(m_toggle);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onToggle(CCObject* sender) {
        bool newState = !Mod::get()->getSettingValue<bool>("noclip-enabled");
        Mod::get()->setSettingValue("noclip-enabled", newState);
    }

public:
    static NoclipPopup* create() {
        auto ret = new NoclipPopup();
        if (ret && ret->initAnchored(260.f, 150.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// 3. Pause Menu UI & Toggle Hook
class $modify(NoclipPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Create a menu on the left side of the Pause Menu
        auto menu = CCMenu::create();
        menu->setID("noclip-pause-menu"_spr);
        menu->setPosition({45.f, winSize.height - 45.f});
        this->addChild(menu);

        // Quick Toggle Checkbox directly in the Pause Menu
        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(NoclipPauseLayer::onPauseToggle),
            0.75f
        );
        toggler->toggle(Mod::get()->getSettingValue<bool>("noclip-enabled"));
        toggler->setPosition({0.f, 0.f});
        menu->addChild(toggler);

        auto label = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        label->setScale(0.35f);
        label->setPosition({45.f, winSize.height - 68.f});
        this->addChild(label);

        // Button to open the full Mod UI Popup
        auto uiSprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_optionsBtn02_001.png",
            1.f,
            CircleBaseColor::Green,
            CircleBaseSize::Small
        );
        auto uiBtn = CCMenuItemSpriteExtra::create(
            uiSprite,
            this,
            menu_selector(NoclipPauseLayer::onOpenUI)
        );
        uiBtn->setPosition({0.f, -48.f});
        menu->addChild(uiBtn);
    }

    void onPauseToggle(CCObject* sender) {
        bool newState = !Mod::get()->getSettingValue<bool>("noclip-enabled");
        Mod::get()->setSettingValue("noclip-enabled", newState);
    }

    void onOpenUI(CCObject* sender) {
        NoclipPopup::create()->show();
    }
};
