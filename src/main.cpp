
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// ==========================================
// 1. NOCLIP FUNCTIONALITY
// ==========================================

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

// ==========================================
// 2. SETTINGS POPUP
// ==========================================

class NoclipPopup : public geode::Popup {
protected:
    CCMenuItemToggler* m_toggle = nullptr;

    bool init() {
        if (!Popup::init(260.f, 150.f)) {
            return false;
        }

        this->setTitle("Noclip UI");

        auto size = m_mainLayer->getContentSize();

        auto label = CCLabelBMFont::create(
            "Enable Noclip",
            "bigFont.fnt"
        );

        label->setScale(0.55f);
        label->setPosition({
            size.width / 2.f - 25.f,
            size.height / 2.f
        });

        m_mainLayer->addChild(label);

        m_toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(NoclipPopup::onToggle),
            0.8f
        );

        m_toggle->toggle(
            Mod::get()->getSettingValue<bool>("noclip-enabled")
        );

        m_toggle->setPosition({
            size.width / 2.f + 75.f,
            size.height / 2.f
        });

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->addChild(m_toggle);

        m_mainLayer->addChild(menu);

        return true;
    }

    void onToggle(CCObject*) {
        bool state = !Mod::get()->getSettingValue<bool>(
            "noclip-enabled"
        );

        Mod::get()->setSettingValue("noclip-enabled", state);
    }

public:
    static NoclipPopup* create() {
        auto ret = new NoclipPopup();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ==========================================
// 3. BUTTON OVERLAP DETECTION
// ==========================================

bool rectanglesOverlap(
    float x1, float y1, float w1, float h1,
    float x2, float y2, float w2, float h2
) {
    return x1 < x2 + w2 &&
           x1 + w1 > x2 &&
           y1 < y2 + h2 &&
           y1 + h1 > y2;
}

bool hasOverlappingButton(
    CCNode* node,
    CCMenu* ignoredMenu,
    float x, float y,
    float w, float h
) {
    if (!node || node == ignoredMenu) {
        return false;
    }

    auto item = typeinfo_cast<CCMenuItem*>(node);

    if (item && item->getParent()) {
        auto rect = item->boundingBox();
        auto parent = item->getParent();

        auto p1 = parent->convertToWorldSpace(rect.origin);

        auto p2 = parent->convertToWorldSpace(
            ccp(rect.getMaxX(), rect.getMaxY())
        );

        float bx = std::min(p1.x, p2.x);
        float by = std::min(p1.y, p2.y);

        float bw = std::abs(p2.x - p1.x);
        float bh = std::abs(p2.y - p1.y);

        if (rectanglesOverlap(
            x, y, w, h,
            bx, by, bw, bh
        )) {
            return true;
        }
    }

    auto children = node->getChildren();

    if (!children) {
        return false;
    }

    CCObject* obj;

    CCARRAY_FOREACH(children, obj) {
        auto child = static_cast<CCNode*>(obj);

        if (hasOverlappingButton(
            child,
            ignoredMenu,
            x, y, w, h
        )) {
            return true;
        }
    }

    return false;
}

// ==========================================
// 4. PAUSE MENU UI
// ==========================================

class $modify(NoclipPauseLayer, PauseLayer) {
    CCMenu* m_noclipMenu = nullptr;

    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Main control menu
        m_noclipMenu = CCMenu::create();

        m_noclipMenu->setID("noclip-pause-menu"_spr);

        m_noclipMenu->setPosition({
            winSize.width / 2.f - 160.f,
            winSize.height / 2.f + 55.f
        });

        this->addChild(m_noclipMenu);

        // Noclip toggle
        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(NoclipPauseLayer::onPauseToggle),
            0.75f
        );

        toggler->toggle(
            Mod::get()->getSettingValue<bool>("noclip-enabled")
        );

        toggler->setPosition({0.f, 0.f});

        m_noclipMenu->addChild(toggler);

        // Noclip label
        auto label = CCLabelBMFont::create(
            "NOCLIP",
            "bigFont.fnt"
        );

        label->setScale(0.4f);
        label->setPosition({48.f, 0.f});

        m_noclipMenu->addChild(label);

        // Settings button
        auto sprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_optionsBtn02_001.png",
            1.f,
            CircleBaseColor::Green,
            CircleBaseSize::Small
        );

        auto settings = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(NoclipPauseLayer::onOpenUI)
        );

        settings->setPosition({145.f, 0.f});

        m_noclipMenu->addChild(settings);

        // Wait for other mods to create their buttons
        this->scheduleOnce(
            schedule_selector(
                NoclipPauseLayer::adjustNoclipPosition
            ),
            0.15f
        );
    }

    // ======================================
    // 5. AUTOMATIC POSITION ADJUSTMENT
    // ======================================

    void adjustNoclipPosition(float dt) {
        if (!m_noclipMenu) {
            return;
        }

        auto pos = m_noclipMenu->getPosition();

        // Approximate bounds of the entire control row
        float width = 200.f;
        float height = 60.f;

        // Move downward until no button overlaps
        while (true) {
            auto p1 = this->convertToWorldSpace(
                ccp(pos.x - 25.f, pos.y - 30.f)
            );

            auto p2 = this->convertToWorldSpace(
                ccp(pos.x + width - 25.f,
                    pos.y + height - 30.f)
            );

            float left = std::min(p1.x, p2.x);
            float bottom = std::min(p1.y, p2.y);

            float w = std::abs(p2.x - p1.x);
            float h = std::abs(p2.y - p1.y);

            bool collision = hasOverlappingButton(
                this,
                m_noclipMenu,
                left,
                bottom,
                w,
                h
            );

            if (!collision) {
                break;
            }

            pos.y -= 55.f;

            // Prevent the controls from going off-screen
            if (pos.y < 65.f) {
                pos.y = 65.f;
                break;
            }

            m_noclipMenu->setPosition(pos);
        }
    }

    // ======================================
    // 6. BUTTON CALLBACKS
    // ======================================

    void onPauseToggle(CCObject*) {
        bool state = !Mod::get()->getSettingValue<bool>(
            "noclip-enabled"
        );

        Mod::get()->setSettingValue("noclip-enabled", state);
    }

    void onOpenUI(CCObject*) {
        NoclipPopup::create()->show();
    }
};
