#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "ui/NeatPopup.hpp"

using namespace geode::prelude;

// Fases Online
class $modify(NeatLevelInfo, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        auto btn = CCMenuItemSpriteExtra::create(
            CircleButtonSprite::createWithSpriteFrameName("GJ_playBtn2_001.png", 0.7f, CircleBaseColor::Green),
            this, menu_selector(NeatLevelInfo::onOpenNeat)
        );
        if (auto menu = this->getChildByID("left-side-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onOpenNeat(CCObject*) { NeatPopup::create(m_level)->show(); }
};

// Fases Locais (Editor)
class $modify(NeatEditLevel, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;
        auto btn = CCMenuItemSpriteExtra::create(
            CircleButtonSprite::createWithSpriteFrameName("GJ_playBtn2_001.png", 0.7f, CircleBaseColor::Green),
            this, menu_selector(NeatEditLevel::onOpenNeat)
        );
        if (auto menu = this->getChildByID("level-actions-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onOpenNeat(CCObject*) { NeatPopup::create(m_level)->show(); }
};

// Fases Principais (Stereo Madness, etc.)
class $modify(NeatLevelPage, LevelPage) {
    void updateDynamicPage(GJGameLevel* level) {
        LevelPage::updateDynamicPage(level);
        if (!level || level->m_levelID <= 0) return;

        if (!this->getChildByID("neat-ai-menu")) {
            auto menu = CCMenu::create();
            menu->setID("neat-ai-menu");
            menu->setPosition({CCDirector::sharedDirector()->getWinSize().width * 0.85f, 160.f});
            auto btn = CCMenuItemSpriteExtra::create(
                CircleButtonSprite::createWithSpriteFrameName("GJ_playBtn2_001.png", 0.75f, CircleBaseColor::Green),
                this, menu_selector(NeatLevelPage::onOpenNeat)
            );
            menu->addChild(btn);
            this->addChild(menu, 10);
        }
    }
    void onOpenNeat(CCObject*) {
        if (m_level) NeatPopup::create(m_level)->show();
    }
};

// IA jogando ao vivo no PlayLayer
class $modify(NeatPlayLayer, PlayLayer) {
    struct Fields {
        bool lastHold = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!g_aiPlayingLive || !m_player1 || m_player1->m_isDead) return;

        PlayerState p;
        p.x = m_player1->getPositionX();
        p.y = m_player1->getPositionY();
        p.velY = static_cast<float>(m_player1->m_yVelocity) * 60.f;
        p.onGround = m_player1->m_isOnGround;
        p.isShip = m_player1->m_isShip;

        auto vis = Sim::buildVision(g_liveLevelData, p);
        bool hold = NeatTrainer::get().bestGenome.evaluate(vis) > 0.5f;

        if (hold && !m_fields->lastHold) m_player1->pushButton(PlayerButton::Jump);
        else if (!hold && m_fields->lastHold) m_player1->releaseButton(PlayerButton::Jump);
        m_fields->lastHold = hold;
    }

    void onQuit() {
        g_aiPlayingLive = false;
        PlayLayer::onQuit();
    }
};
