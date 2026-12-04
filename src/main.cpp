
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

// Noclip functionality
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

// Pause menu: checkbox only
class $modify(NoclipPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("noclip-pause-menu"_spr);

        menu->setPosition({
            winSize.width * 0.20f,
            winSize.height * 0.35f
        });

        this->addChild(menu);

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(NoclipPauseLayer::onToggle),
            0.85f
        );

        toggle->toggle(
            Mod::get()->getSettingValue<bool>("noclip-enabled")
        );

        toggle->setPosition({0.f, 0.f});

        menu->addChild(toggle);
    }

    void onToggle(CCObject*) {
        bool state = !Mod::get()->getSettingValue<bool>(
            "noclip-enabled"
        );

        Mod::get()->setSettingValue("noclip-enabled", state);
    }
};
