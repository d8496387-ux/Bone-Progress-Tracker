#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class $modify(PathfinderPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
        if (!sprite) sprite = CCSprite::create("GJ_button_01.png");
        if (!sprite) return;

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(PathfinderPauseLayer::onPathfinder)
        );
        auto menu = CCMenu::create();
        menu->addChild(button);
        auto size = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({size.width / 2.f, size.height / 2.f - 105.f});
        menu->setID("pathfinder-menu");
        addChild(menu, 100);
    }

    void onPathfinder(CCObject*) {
        FLAlertLayer::create(
            "Pathfinder",
            "The 2.2 route solver is under development.\n"
            "No route has been simulated or validated yet.\n\n"
            "This build does not play macros or record level completions.",
            "OK"
        )->show();
    }
};
