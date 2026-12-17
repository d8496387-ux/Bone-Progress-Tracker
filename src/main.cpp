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

    // Refresh twice per second using Cocos' global frame counter.
    if (elapsed >= 0.5) {
        // Unsigned subtraction also handles the counter wrapping around.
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

// Count frames at the Cocos director level instead of relying on
// PlayLayer::update(), which may not represent every rendered game frame.
class $modify(RenderDirector, CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        updateFpsCounter(this);
    }
};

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

class $modify(RenderPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* fpsLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        // Clear any old non-owning HUD pointer before creating this level's HUD.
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
