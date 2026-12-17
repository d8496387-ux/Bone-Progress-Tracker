#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <chrono>
#include <cstdio>
#include <cstdint>

using namespace geode::prelude;

// Render v0.1.0 prototype: a lightweight in-level update-rate counter.
// This hook does not alter physics, input, particles, progress, or save data.
class $modify(RenderPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* fpsLabel = nullptr;
        std::chrono::steady_clock::time_point sampleStart =
            std::chrono::steady_clock::now();
        std::uint32_t sampleFrames = 0;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        if (Mod::get()->getSettingValue<bool>("show-fps")) {
            auto label = CCLabelBMFont::create("RENDER | FPS: --", "chatFont.fnt");
            if (label) {
                auto const size = CCDirector::sharedDirector()->getWinSize();
                label->setAnchorPoint({1.f, 1.f});
                label->setPosition({size.width - 10.f, size.height - 10.f});
                label->setScale(0.45f);
                label->setOpacity(230);
                label->setColor({190, 150, 255});
                label->setID("render-fps-hud");
                this->addChild(label, 100000);

                m_fields->fpsLabel = label;
                m_fields->sampleStart = std::chrono::steady_clock::now();
                m_fields->sampleFrames = 0;
            }
        }
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        auto label = m_fields->fpsLabel;
        if (!label) return;

        ++m_fields->sampleFrames;
        auto const now = std::chrono::steady_clock::now();
        auto const elapsed =
            std::chrono::duration<double>(now - m_fields->sampleStart).count();

        // Refresh twice per second. This is an approximate game-update rate,
        // not a GPU presentation-time measurement.
        if (elapsed >= 0.5) {
            auto const fps =
                static_cast<double>(m_fields->sampleFrames) / elapsed;
            char text[48] = {};
            std::snprintf(text, sizeof(text), "RENDER | FPS ~ %.0f", fps);
            label->setString(text);
            m_fields->sampleStart = now;
            m_fields->sampleFrames = 0;
        }
    }
};
