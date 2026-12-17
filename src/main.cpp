#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/cocos/particle_nodes/CCParticleSystemQuad.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdint>

using namespace geode::prelude;

// Render v0.1.0. No hooks alter physics, input, save data, or completion state.
class $modify(RenderPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* fpsLabel = nullptr;
        std::chrono::steady_clock::time_point sampleStart =
            std::chrono::steady_clock::now();
        std::uint32_t sampleFrames = 0;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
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

        // Update twice per second. This is an approximate game-update rate,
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

class $modify(RenderParticleSystemQuad, CCParticleSystemQuad) {
    bool initWithTotalParticles(unsigned int particleCount, bool unknown) {
        if (Mod::get()->getSettingValue<bool>("limit-particles")) {
            auto const configuredCap =
                Mod::get()->getSettingValue<std::int64_t>("particle-cap");
            auto const cap = static_cast<unsigned int>(
                std::clamp<std::int64_t>(configuredCap, 32, 1000)
            );
            particleCount = std::min(particleCount, cap);
        }
        // Apply the cap before cocos2d allocates this system's particle buffers.
        return CCParticleSystemQuad::initWithTotalParticles(particleCount, unknown);
    }

    void draw() {
        // Optional aggressive visual-only mode; physics and collision are untouched.
        if (Mod::get()->getSettingValue<bool>("hide-particles")) return;
        CCParticleSystemQuad::draw();
    }
};
