#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include "../ai/Trainer.hpp"
#include <algorithm>
#include <cstdlib>

using namespace geode::prelude;

// Flag global para o PlayLayer saber quando a IA deve jogar ao vivo
inline bool g_aiPlayingLive = false;
inline LevelData g_liveLevelData;

class NeatPopup : public geode::Popup<GJGameLevel*> {
protected:
    GJGameLevel* m_level = nullptr;
    TextInput* m_popInput = nullptr;
    TextInput* m_genInput = nullptr;
    CCMenuItemToggler* m_continueToggle = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCSprite* m_barFill = nullptr;
    CCMenuItemSpriteExtra* m_startBtn = nullptr;

    bool setup(GJGameLevel* level) override {
        m_level = level;
        this->setTitle("NEAT AI Trainer");

        auto win = m_mainLayer->getContentSize();

        // Inputs
        m_popInput = TextInput::create(100.f, "500");
        m_popInput->setString("500");
        m_popInput->setFilter("0123456789");
        m_popInput->setPosition({win.width * 0.3f, win.height * 0.65f});
        m_mainLayer->addChild(m_popInput);

        auto popLbl = CCLabelBMFont::create("Individuos:", "bigFont.fnt");
        popLbl->setScale(0.4f);
        popLbl->setPosition({win.width * 0.3f, win.height * 0.76f});
        m_mainLayer->addChild(popLbl);

        m_genInput = TextInput::create(100.f, "1000");
        m_genInput->setString("1000");
        m_genInput->setFilter("0123456789");
        m_genInput->setPosition({win.width * 0.7f, win.height * 0.65f});
        m_mainLayer->addChild(m_genInput);

        auto genLbl = CCLabelBMFont::create("Geracoes:", "bigFont.fnt");
        genLbl->setScale(0.4f);
        genLbl->setPosition({win.width * 0.7f, win.height * 0.76f});
        m_mainLayer->addChild(genLbl);

        // Toggle continuar cerebro salvo
        m_continueToggle = CCMenuItemToggler::createWithStandardSprites(this, nullptr, 0.75f);
        m_continueToggle->toggle(true);
        m_continueToggle->setPosition({win.width * 0.22f, win.height * 0.48f});
        m_buttonMenu->addChild(m_continueToggle);

        auto togLbl = CCLabelBMFont::create("Continuar cerebro salvo", "bigFont.fnt");
        togLbl->setScale(0.38f);
        togLbl->setAnchorPoint({0.f, 0.5f});
        togLbl->setPosition({win.width * 0.28f, win.height * 0.48f});
        m_mainLayer->addChild(togLbl);

        // Barra de progresso
        auto barBg = CCSprite::create("slidergroove.png");
        barBg->setPosition({win.width * 0.5f, win.height * 0.32f});
        m_mainLayer->addChild(barBg);

        m_barFill = CCSprite::create("sliderBar.png");
        m_barFill->setAnchorPoint({0.f, 0.5f});
        m_barFill->setPosition({2.f, barBg->getContentSize().height / 2.f});
        m_barFill->setScaleX(0.f);
        barBg->addChild(m_barFill);

        m_statusLabel = CCLabelBMFont::create("Pronto para treinar", "goldFont.fnt");
        m_statusLabel->setScale(0.45f);
        m_statusLabel->setPosition({win.width * 0.5f, win.height * 0.22f});
        m_mainLayer->addChild(m_statusLabel);

        // Botao verde Start
        auto startSpr = ButtonSprite::create("Start", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        m_startBtn = CCMenuItemSpriteExtra::create(startSpr, this, menu_selector(NeatPopup::onStart));
        m_startBtn->setPosition({win.width * 0.5f, win.height * 0.10f});
        m_buttonMenu->addChild(m_startBtn);

        this->scheduleUpdate();
        return true;
    }

    void onStart(CCObject*) {
        int pop = std::max(10, std::atoi(m_popInput->getString().c_str()));
        int gens = std::max(1, std::atoi(m_genInput->getString().c_str()));
        bool cont = m_continueToggle->isToggled();

        g_liveLevelData = LevelData::fromLevel(m_level);
        NeatTrainer::get().start(g_liveLevelData, pop, gens, cont);
        m_startBtn->setVisible(false);
    }

    void update(float dt) override {
        auto& tr = NeatTrainer::get();
        if (tr.running) {
            float progress = (float)tr.currentGen.load() / std::max(1, tr.totalGens.load());
            m_barFill->setScaleX(std::clamp(progress, 0.f, 1.f));
            m_statusLabel->setString(fmt::format(
                "Gen {}/{} | Tentativas: {} | Melhor: {:.1f}%",
                tr.currentGen.load(), tr.totalGens.load(), tr.totalAttempts.load(), tr.bestPercent.load()
            ).c_str());
        } else if (tr.finished) {
            tr.finished = false;
            g_aiPlayingLive = true;
            auto level = m_level;
            this->onClose(nullptr);
            // Abre a fase com a melhor IA jogando ao vivo
            CCDirector::sharedDirector()->replaceScene(
                CCTransitionFade::create(0.4f, PlayLayer::scene(level, false, false))
            );
        }
    }

    void onClose(CCObject* sender) override {
        NeatTrainer::get().stop();
        Popup::onClose(sender);
    }

public:
    static NeatPopup* create(GJGameLevel* level) {
        auto ret = new NeatPopup();
        if (ret && ret->initAnchored(340.f, 240.f, level)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
