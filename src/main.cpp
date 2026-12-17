#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdint>

using namespace geode::prelude;

namespace {

// Clamp particle pools before Cocos allocates their backing arrays.
// This only changes particle density; it never changes gameplay state.
unsigned int limitParticlePool(unsigned int requested) {
    auto const mod = Mod::get();
    if (!mod || !mod->getSettingValue<bool>("limit-particles")) {
        return requested;
    }

    auto const configured =
        mod->getSettingValue<int64_t>("particle-cap");
    auto const cap = static_cast<unsigned int>(
        std::clamp<int64_t>(configured, 16, 512)
    );
    return std::min(requested, cap);
}

} // namespace

// Particle fast path: empty particle systems have nothing to render.
// The pool cap is applied at creation and whenever the engine resizes a pool.
class $modify(RenderParticleSystemQuad, CCParticleSystemQuad) {
    bool initWithTotalParticles(unsigned int total, bool flag) {
        return CCParticleSystemQuad::initWithTotalParticles(
            limitParticlePool(total), flag
        );
    }

    void setTotalParticles(unsigned int total) {
        CCParticleSystemQuad::setTotalParticles(
            limitParticlePool(total)
        );
    }

    void draw() {
        if (m_uParticleCount == 0) {
            return;
        }
        CCParticleSystemQuad::draw();
    }
};

// Render v0.2.0: estimate game updates per second during a level.
// This is not a GPU timer or a direct display-presentation measurement.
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
            // Start with a numeric value so the HUD never appears as a blank counter.
            auto label = CCLabelBMFont::create("FPS: 0", "chatFont.fnt");
            if (label) {
                auto const size = CCDirector::sharedDirector()->getWinSize();
                label->setAnchorPoint({1.f, 1.f});
                label->setPosition({size.width - 12.f, size.height - 10.f});
                label->setScale(0.55f);
                label->setOpacity(235);
                label->setColor({210, 165, 255});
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
        if (!label) {
            return;
        }

        ++m_fields->sampleFrames;
        auto const now = std::chrono::steady_clock::now();
        auto const elapsed =
            std::chrono::duration<double>(now - m_fields->sampleStart).count();

        // Refresh twice per second. This reports update calls per real second.
        if (elapsed >= 0.5) {
            auto const fps = static_cast<unsigned int>(
                static_cast<double>(m_fields->sampleFrames) / elapsed + 0.5
            );
            char text[24] = {};
            std::snprintf(text, sizeof(text), "FPS: %u", fps);
            label->setString(text);

            m_fields->sampleStart = now;
            m_fields->sampleFrames = 0;
        }
    }
};
