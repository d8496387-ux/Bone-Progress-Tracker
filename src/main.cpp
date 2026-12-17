#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

class $modify(PathfinderLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) {
            return false;
        }

        // The button can be hidden from the Geode mod settings.
        if (!Mod::get()->getSettingValue<bool>("show-detect-button")) {
            return true;
        }

        // ButtonSprite creates a complete button using the game's button texture.
        // GJ_button_05.png is the red button style.
        auto sprite = ButtonSprite::create(
            "DETECTAR",
            "goldFont.fnt",
            "GJ_button_05.png",
            0.8f
        );
        if (!sprite) {
            log::error("Pathfinder: failed to create detector button sprite");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(PathfinderLevelInfoLayer::onPathfinderDetect)
        );
        if (!button) {
            log::error("Pathfinder: failed to create detector menu item");
            return true;
        }

        const auto scale = static_cast<float>(
            Mod::get()->getSettingValue<double>("button-scale")
        );
        button->setScale(scale);
        button->setID("pathfinder-detect-button");

        auto menu = CCMenu::create();
        if (!menu) {
            log::error("Pathfinder: failed to create detector menu");
            return true;
        }

        menu->addChild(button);
        menu->setID("pathfinder-detect-menu");
        button->setPosition(CCPointZero);

        auto size = this->getContentSize();
        if (size.width <= 0.f || size.height <= 0.f) {
            size = CCDirector::sharedDirector()->getWinSize();
        }

        const std::string position =
            Mod::get()->getSettingValue<std::string>("button-position");

        CCPoint buttonPosition = {
            size.width - 72.f,
            size.height * 0.5f
        };

        if (position == "Top right") {
            buttonPosition.y = size.height - 58.f;
        } else if (position == "Bottom right") {
            buttonPosition.y = 58.f;
        }

        menu->setPosition(buttonPosition);
        this->addChild(menu, 1000);

        log::info("Pathfinder detector button added to LevelInfoLayer");
        return true;
    }

    void onPathfinderDetect(CCObject*) {
        FLAlertLayer::create(
            "Pathfinder",
            "El botón DETECTAR está activo.\n"
            "El simulador y la búsqueda de rutas todavía están en desarrollo.\n\n"
            "Pathfinder no registra victorias ni modifica tus estadísticas.",
            "OK"
        )->show();
    }
};
