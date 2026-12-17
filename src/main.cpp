#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdint>

using namespace geode::prelude;

namespace {

CCLabelBMFont* g_fpsLabel = nullptr;
bool g_fpsSampleReady = false;
unsigned int g_lastDirectorFrame = 0;
std::chrono::steady_clock::time_point g_lastFpsSample{};

bool particlesDisabled() {
    auto const mod = Mod::get();
    return mod && mod->getSettingValue<bool>("disable-particles");
}

// Clamp particle pools before Cocos allocates their backing arrays.
unsigned int limitParticlePool(unsigned int requested) {
    auto const mod = Mod::get();
    if (!mod || !mod->getSettingValue<bool>("limit-particles")) {
        return requested;
    }

    auto const configured = mod->getSettingValue<int64_t>("particle-cap");
    auto const cap = static_cast<unsigned int>(
        std::clamp<int64_t>(configured, 8, 512)
    );
    return std::min(requested, cap);
}

void updateFpsCounter(CCDirector* director) {
    if (!g_fpsLabel || !director) {
        return;
    }

    auto const now = std::chrono::steady_clock::now();
    auto const currentFrame = director->getTotalFrames();

    if (!g_fpsSampleReady) {
        g_lastDirectorFrame = currentFrame;
        g_lastFpsSample = now;
        g_fpsSampleReady = true;
        return;
    }

    auto const elapsed =
        std::chrono::duration<double>(now - g_lastFpsSample).count();

    if (elapsed >= 0.5) {
        auto const frameDelta = currentFrame - g_lastDirectorFrame;
        auto const fps = static_cast<unsigned int>(
            static_cast<double>(frameDelta) / elapsed + 0.5
        );

        char text[24] = {};
        std::snprintf(text, sizeof(text), "FPS: %u", fps);
        g_fpsLabel->setString(text);

        g_lastDirectorFrame = currentFrame;
        g_lastFpsSample = now;
    }
}

} // namespace

class $modify(RenderDirector, CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        updateFpsCounter(this);
    }
};

// Particle controls are visual-only:
// - cap limits allocated/active particle count per system;
// - update interval batches elapsed time to reduce simulation work;
// - disable-particles skips both simulation and drawing.
class $modify(RenderParticleSystemQuad, CCParticleSystemQuad) {
    struct Fields {
        float accumulatedDelta = 0.f;
        std::uint8_t accumulatedFrames = 0;
    };

    bool initWithTotalParticles(unsigned int total, bool flag) {
        return CCParticleSystemQuad::initWithTotalParticles(
            limitParticlePool(total), flag
        );
    }

    void setTotalParticles(unsigned int total) {
        CCParticleSystemQuad::setTotalParticles(limitParticlePool(total));
    }

    void update(float dt) {
        if (particlesDisabled()) {
            m_fields->accumulatedDelta = 0.f;
            m_fields->accumulatedFrames = 0;
            return;
        }

        auto const mod = Mod::get();
        auto const configured = mod
            ? mod->getSettingValue<int64_t>("particle-update-interval")
            : 1;
        auto const interval = static_cast<std::uint8_t>(
            std::clamp<int64_t>(configured, 1, 4)
        );

        if (interval <= 1) {
            m_fields->accumulatedDelta = 0.f;
            m_fields->accumulatedFrames = 0;
            CCParticleSystemQuad::update(dt);
            return;
        }

        m_fields->accumulatedDelta += dt;
        ++m_fields->accumulatedFrames;

        if (m_fields->accumulatedFrames >= interval) {
            auto const combinedDelta = m_fields->accumulatedDelta;
            m_fields->accumulatedDelta = 0.f;
            m_fields->accumulatedFrames = 0;
            CCParticleSystemQuad::update(combinedDelta);
        }
    }

    void draw() {
        if (particlesDisabled() || m_uParticleCount == 0) {
            return;
        }
        CCParticleSystemQuad::draw();
    }
};

class $modify(RenderPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* fpsLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        g_fpsLabel = nullptr;
        g_fpsSampleReady = false;

        if (Mod::get()->getSettingValue<bool>("show-fps")) {
            auto label = CCLabelBMFont::create("FPS: --", "chatFont.fnt");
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
                g_fpsLabel = label;
                g_lastDirectorFrame =
                    CCDirector::sharedDirector()->getTotalFrames();
                g_lastFpsSample = std::chrono::steady_clock::now();
                g_fpsSampleReady = true;
            }
        }
        return true;
    }

    void onExit() {
        if (m_fields->fpsLabel && g_fpsLabel == m_fields->fpsLabel) {
            g_fpsLabel = nullptr;
            g_fpsSampleReady = false;
        }
        PlayLayer::onExit();
    }
};
