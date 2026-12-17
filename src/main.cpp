#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class $modify(BonePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto bone = CCNode::create();
        bone->setContentSize({36.f, 24.f});

        auto drawing = CCDrawNode::create();
        drawing->drawSegment({8.f, 12.f}, {28.f, 12.f}, 3.5f, ccc4f(1.f, 1.f, 1.f, 1.f));
        drawing->drawDot({7.f, 7.f}, 5.5f, ccc4f(1.f, 1.f, 1.f, 1.f));
        drawing->drawDot({7.f, 17.f}, 5.5f, ccc4f(1.f, 1.f, 1.f, 1.f));
        drawing->drawDot({29.f, 7.f}, 5.5f, ccc4f(1.f, 1.f, 1.f, 1.f));
        drawing->drawDot({29.f, 17.f}, 5.5f, ccc4f(1.f, 1.f, 1.f, 1.f));
        bone->addChild(drawing);

        auto button = CCMenuItemSpriteExtra::create(
            bone,
            this,
            menu_selector(BonePauseLayer::onBoneTracker)
        );

        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition({CCDirector::sharedDirector()->getWinSize().width / 2.f,
                           CCDirector::sharedDirector()->getWinSize().height / 2.f - 105.f});
        menu->setID("bone-progress-tracker-menu"_spr);
        this->addChild(menu, 100);
    }

    void onBoneTracker(CCObject*) {
        auto layer = PlayLayer::get();
        if (!layer) {
            FLAlertLayer::create("Bone Progress Tracker", "No active level was found.", "OK")->show();
            return;
        }

        auto percent = layer->getCurrentPercent();
        auto message = fmt::format(
            "Current progress: <co>{}%</c>\n\nThe live progress tracker is active.",
            percent
        );
        FLAlertLayer::create("Bone Progress Tracker", message, "OK")->show();
    }
};
