#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

class $modify(PathfinderLevelInfoLayer, LevelInfoLayer) {
    void onEnter() {
        LevelInfoLayer::onEnter();

        // Keep the detector on the level information screen, not the pause menu.
        if (getChildByID("pathfinder-detect-menu")) return;

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        if (!sprite) sprite = CCSprite::create("GJ_button_01.png");
        if (!sprite) return;

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(PathfinderLevelInfoLayer::onPathfinderDetect)
        );
        if (!button) return;

        auto label = CCLabelBMFont::create("DETECTAR", "bigFont.fnt");
        if (label) {
            label->setScale(0.42f);
            label->setPosition(sprite->getContentSize() / 2.f);
            button->addChild(label);
        }

        auto menu = CCMenu::create();
        if (!menu) return;
        menu->addChild(button);
        menu->setID("pathfinder-detect-menu");
        menu->setPosition({0.f, 0.f});

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        button->setPosition({winSize.width - 58.f, 42.f});
        addChild(menu, 100);
    }

    void onPathfinderDetect(CCObject*) {
        FLAlertLayer::create(
            "Pathfinder",
            "El detector de rutas está en desarrollo.\n"
            "Esta versión todavía no simula ni valida rutas.\n\n"
            "Pathfinder no registra victorias ni modifica tus estadísticas.",
            "OK"
        )->show();
    }
};
