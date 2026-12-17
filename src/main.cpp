#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/ShaderLayer.hpp>
#include <Geode/cocos/misc_nodes/CCRenderTexture.h>
#include <Geode/cocos/platform/android/jni/JniHelper.h>
#include <jni.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <unistd.h>

using namespace geode::prelude;

namespace {

CCLabelBMFont* g_fpsLabel = nullptr;
bool g_fpsSampleReady = false;
unsigned int g_lastDirectorFrame = 0;
std::chrono::steady_clock::time_point g_lastFpsSample{};

double g_displayRefreshHz = 0.0;
std::chrono::steady_clock::time_point g_lastRefreshProbe{};
unsigned int g_autoParticleInterval = 1;
std::uint8_t g_lowFpsSamples = 0;
std::uint8_t g_stableFpsSamples = 0;

// Shader render-target fail-safe. This latch remains set for the current process
// after any failed validation, so another ShaderLayer cannot re-enable the risky path.
bool g_shaderRtFaulted = false;

struct AndroidDeviceInfo {
    std::string manufacturer;
    std::string model;
    std::string brand;
    std::string hardware;
    std::uint64_t ramBytes = 0;
    long cpuCores = 0;
};

AndroidDeviceInfo g_deviceInfo;
bool g_deviceInfoReady = false;
CCLabelBMFont* g_deviceLabel = nullptr;

// v0.7.0 TESTER: render-only culling for primary decoration objects.
bool g_behindCullBoundsReady = false;
float g_behindCullLeft = 0.f;

std::string readAndroidBuildString(JNIEnv* env, jclass buildClass, char const* fieldName) {
    auto const field = env->GetStaticFieldID(
        buildClass, fieldName, "Ljava/lang/String;"
    );
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    if (!field) {
        return {};
    }

    auto const value = reinterpret_cast<jstring>(
        env->GetStaticObjectField(buildClass, field)
    );
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    if (!value) {
        return {};
    }

    auto const chars = env->GetStringUTFChars(value, nullptr);
    std::string result = chars ? chars : "";
    if (chars) {
        env->ReleaseStringUTFChars(value, chars);
    }
    env->DeleteLocalRef(value);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    return result;
}

void detectAndroidDevice() {
    if (g_deviceInfoReady) {
        return;
    }

    g_deviceInfo.cpuCores = sysconf(_SC_NPROCESSORS_ONLN);
    auto const pages = sysconf(_SC_PHYS_PAGES);
    auto const pageSize = sysconf(_SC_PAGESIZE);
    if (pages > 0 && pageSize > 0) {
        g_deviceInfo.ramBytes =
            static_cast<std::uint64_t>(pages)
            * static_cast<std::uint64_t>(pageSize);
    }

    auto* vm = cocos2d::JniHelper::getJavaVM();
    if (vm) {
        JNIEnv* env = nullptr;
        bool attached = false;
        auto const envStatus = vm->GetEnv(
            reinterpret_cast<void**>(&env), JNI_VERSION_1_6
        );

        if (envStatus == JNI_EDETACHED) {
            if (vm->AttachCurrentThread(&env, nullptr) == JNI_OK && env) {
                attached = true;
            }
        }
        else if (envStatus != JNI_OK) {
            env = nullptr;
        }

        if (env) {
            auto buildClass = env->FindClass("android/os/Build");
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                buildClass = nullptr;
            }

            if (buildClass) {
                g_deviceInfo.manufacturer =
                    readAndroidBuildString(env, buildClass, "MANUFACTURER");
                g_deviceInfo.model =
                    readAndroidBuildString(env, buildClass, "MODEL");
                g_deviceInfo.brand =
                    readAndroidBuildString(env, buildClass, "BRAND");
                g_deviceInfo.hardware =
                    readAndroidBuildString(env, buildClass, "HARDWARE");
                env->DeleteLocalRef(buildClass);
            }

            if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
        }

        if (attached) {
            vm->DetachCurrentThread();
        }
    }

    g_deviceInfoReady = true;
    log::info(
        "Render device: {} {} | {} cores | {:.1f} GiB RAM",
        g_deviceInfo.manufacturer.empty() ? "Unknown" : g_deviceInfo.manufacturer,
        g_deviceInfo.model.empty() ? "Android device" : g_deviceInfo.model,
        std::max(0L, g_deviceInfo.cpuCores),
        static_cast<double>(g_deviceInfo.ramBytes) / (1024.0 * 1024.0 * 1024.0)
    );
}

std::string detectedDeviceTier() {
    if (!g_deviceInfoReady) {
        detectAndroidDevice();
    }

    auto const ramGiB =
        static_cast<double>(g_deviceInfo.ramBytes) / (1024.0 * 1024.0 * 1024.0);
    auto const cores = g_deviceInfo.cpuCores;

    if (g_deviceInfo.ramBytes == 0 && cores <= 0) {
        return "Gama media";
    }
    if ((ramGiB > 0.0 && ramGiB < 4.0) || (cores > 0 && cores <= 4)) {
        return "Gama baja";
    }
    if ((ramGiB > 0.0 && ramGiB < 7.0) || (cores > 0 && cores <= 6)) {
        return "Gama media";
    }
    return "Gama alta";
}

std::string selectedDeviceTier() {
    auto const mod = Mod::get();
    if (!mod) {
        return "Gama media";
    }

    auto const selected = mod->getSettingValue<std::string>("device-profile");
    if (selected == "Gama baja"
        || selected == "Gama media"
        || selected == "Gama alta") {
        return selected;
    }
    return detectedDeviceTier();
}

bool usesAutomaticPreset() {
    auto const mod = Mod::get();
    return mod
        && mod->getSettingValue<std::string>("device-profile") != "Manual";
}

bool isStabilityMode() {
    auto const mod = Mod::get();
    return mod
        && mod->getSettingValue<std::string>("performance-mode")
            == "Estabilidad sin caídas";
}

struct PerformancePreset {
    double renderScale = 0.60;
    unsigned int particleCap = 64;
    std::uint8_t particleInterval = 1;
};

PerformancePreset activePerformancePreset() {
    auto const tier = selectedDeviceTier();
    auto const maximumPerformance = Mod::get()
        && Mod::get()->getSettingValue<std::string>("performance-mode")
            == "Máxima potencia";

    if (tier == "Gama baja") {
        return maximumPerformance
            ? PerformancePreset{0.30, 24, 3}
            : PerformancePreset{0.45, 32, 1};
    }
    if (tier == "Gama alta") {
        return maximumPerformance
            ? PerformancePreset{0.58, 96, 2}
            : PerformancePreset{0.70, 112, 1};
    }
    return maximumPerformance
        ? PerformancePreset{0.42, 48, 2}
        : PerformancePreset{0.60, 64, 1};
}

double effectiveRenderScale() {
    auto const mod = Mod::get();
    if (!mod) {
        return 0.50;
    }
    if (usesAutomaticPreset()) {
        return activePerformancePreset().renderScale;
    }
    return mod->getSettingValue<double>("shader-rt-scale");
}

unsigned int effectiveParticleCap() {
    auto const mod = Mod::get();
    if (!mod) {
        return 64;
    }
    if (usesAutomaticPreset()) {
        return activePerformancePreset().particleCap;
    }
    auto const configured = mod->getSettingValue<int64_t>("particle-cap");
    return static_cast<unsigned int>(
        std::clamp<int64_t>(configured, 8, 512)
    );
}

std::uint8_t baseParticleUpdateInterval() {
    auto const mod = Mod::get();
    if (!mod) {
        return 1;
    }
    if (usesAutomaticPreset()) {
        return static_cast<std::uint8_t>(
            activePerformancePreset().particleInterval
        );
    }
    auto const configured =
        mod->getSettingValue<int64_t>("particle-update-interval");
    return static_cast<std::uint8_t>(
        std::clamp<int64_t>(configured, 1, 4)
    );
}

std::string deviceDisplayName() {
    auto const model = g_deviceInfo.model;
    auto const brand = g_deviceInfo.manufacturer.empty()
        ? g_deviceInfo.brand
        : g_deviceInfo.manufacturer;

    if (model.empty() && brand.empty()) {
        return "Android no identificado";
    }
    if (model.empty()) {
        return brand;
    }
    if (brand.empty() || model.find(brand) == 0) {
        return model;
    }
    return brand + " " + model;
}

std::string performanceModeDisplayName() {
    auto const mod = Mod::get();
    if (mod && mod->getSettingValue<std::string>("performance-mode")
        == "Máxima potencia") {
        return "Máxima potencia";
    }
    return "Estabilidad";
}

bool particlesDisabled() {
    auto const mod = Mod::get();
    return mod && mod->getSettingValue<bool>("disable-particles");
}

bool shaderRtEnabled() {
    auto const mod = Mod::get();
    return mod
        && mod->getSettingValue<bool>("shader-rt-cap")
        && !g_shaderRtFaulted;
}

bool shaderRtDebugEnabled() {
    auto const mod = Mod::get();
    return mod && mod->getSettingValue<bool>("shader-rt-debug");
}

void disableShaderRtAfterFault(char const* reason) {
    if (g_shaderRtFaulted) {
        return;
    }

    g_shaderRtFaulted = true;
    if (auto mod = Mod::get()) {
        // This also changes the visible Geode toggle; the process-wide latch above
        // independently prevents the feature from running again this session.
        mod->setSettingValue<bool>("shader-rt-cap", false);
    }

    log::error(
        "Render shader RT FAIL-SAFE: disabled downscaled render target: {}",
        reason ? reason : "unknown validation failure"
    );
}

// Clamp particle pools before Cocos allocates their backing arrays.
unsigned int limitParticlePool(unsigned int requested) {
    auto const mod = Mod::get();
    if (!mod || !mod->getSettingValue<bool>("limit-particles")) {
        return requested;
    }

    return std::min(requested, effectiveParticleCap());
}

float readAndroidDisplayRefreshRate() {
    auto* vm = cocos2d::JniHelper::getJavaVM();
    if (!vm) {
        return 0.f;
    }

    JNIEnv* env = nullptr;
    bool attached = false;
    auto const envStatus = vm->GetEnv(
        reinterpret_cast<void**>(&env), JNI_VERSION_1_6
    );

    if (envStatus == JNI_EDETACHED) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) {
            return 0.f;
        }
        attached = true;
    }
    else if (envStatus != JNI_OK || !env) {
        return 0.f;
    }

    auto clearException = [&]() {
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            return true;
        }
        return false;
    };

    jclass viewClass = nullptr;
    jobject companion = nullptr;
    jclass companionClass = nullptr;
    jobject view = nullptr;
    jobject display = nullptr;
    jclass displayClass = nullptr;
    float refreshRate = 0.f;

    // Read the active Android Display from the launcher's Cocos surface view.
    // If the launcher's Java class layout changes, fail closed and leave the
    // rendering path untouched.
    do {
        viewClass = env->FindClass(
            "org/cocos2dx/lib/Cocos2dxGLSurfaceView"
        );
        if (!viewClass || clearException()) {
            break;
        }

        auto const companionField = env->GetStaticFieldID(
            viewClass,
            "Companion",
            "Lorg/cocos2dx/lib/Cocos2dxGLSurfaceView$Companion;"
        );
        if (!companionField || clearException()) {
            break;
        }

        companion = env->GetStaticObjectField(viewClass, companionField);
        if (!companion || clearException()) {
            break;
        }

        companionClass = env->GetObjectClass(companion);
        if (!companionClass || clearException()) {
            break;
        }

        auto const getSurfaceView = env->GetMethodID(
            companionClass,
            "getCocos2dxGLSurfaceView",
            "()Lorg/cocos2dx/lib/Cocos2dxGLSurfaceView;"
        );
        if (!getSurfaceView || clearException()) {
            break;
        }

        view = env->CallObjectMethod(companion, getSurfaceView);
        if (!view || clearException()) {
            break;
        }

        auto const getDisplay = env->GetMethodID(
            viewClass, "getDisplay", "()Landroid/view/Display;"
        );
        if (!getDisplay || clearException()) {
            break;
        }

        display = env->CallObjectMethod(view, getDisplay);
        if (!display || clearException()) {
            break;
        }

        displayClass = env->GetObjectClass(display);
        if (!displayClass || clearException()) {
            break;
        }

        auto const getRefreshRate = env->GetMethodID(
            displayClass, "getRefreshRate", "()F"
        );
        if (!getRefreshRate || clearException()) {
            break;
        }

        refreshRate = env->CallFloatMethod(display, getRefreshRate);
        if (clearException()) {
            refreshRate = 0.f;
        }
    } while (false);

    clearException();
    if (displayClass) env->DeleteLocalRef(displayClass);
    if (display) env->DeleteLocalRef(display);
    if (view) env->DeleteLocalRef(view);
    if (companionClass) env->DeleteLocalRef(companionClass);
    if (companion) env->DeleteLocalRef(companion);
    if (viewClass) env->DeleteLocalRef(viewClass);

    if (attached) {
        vm->DetachCurrentThread();
    }

    if (!std::isfinite(refreshRate) || refreshRate < 30.f || refreshRate > 360.f) {
        return 0.f;
    }
    return refreshRate;
}

void updateDisplayRefreshRate(std::chrono::steady_clock::time_point now) {
    if (g_lastRefreshProbe.time_since_epoch().count() != 0
        && now - g_lastRefreshProbe < std::chrono::seconds(3)) {
        return;
    }

    g_lastRefreshProbe = now;
    auto const detected = static_cast<double>(readAndroidDisplayRefreshRate());

    if (!std::isfinite(detected) || detected < 30.0 || detected > 360.0) {
        g_displayRefreshHz = 0.0;
        return;
    }

    if (std::abs(detected - g_displayRefreshHz) >= 1.0) {
        log::info("Render detected Android display refresh rate: {:.1f} Hz", detected);
    }
    g_displayRefreshHz = detected;
}

void updateAdaptiveParticleInterval(unsigned int fps) {
    auto const mod = Mod::get();
    bool const presetStability = mod
        && usesAutomaticPreset()
        && isStabilityMode();
    bool const manualAdaptive = mod
        && !usesAutomaticPreset()
        && mod->getSettingValue<bool>("adaptive-particles");
    bool const enabled = presetStability || manualAdaptive;

    auto const baseline = static_cast<unsigned int>(
        baseParticleUpdateInterval()
    );
    auto const maximumInterval = std::min(4u, baseline + 2u);

    if (!enabled || g_displayRefreshHz < 30.0 || !PlayLayer::get()) {
        g_autoParticleInterval = baseline;
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        return;
    }

    auto const target = g_displayRefreshHz;
    auto const oldInterval = g_autoParticleInterval;

    // Stability mode reacts to sustained drops, not a single bad frame.
    // It can add at most two update-interval steps above the selected preset.
    if (static_cast<double>(fps) < target * 0.90) {
        if (g_lowFpsSamples < 255) {
            ++g_lowFpsSamples;
        }
        g_stableFpsSamples = 0;
        if (g_lowFpsSamples >= 3) {
            g_autoParticleInterval = std::min(
                maximumInterval, std::max(baseline, g_autoParticleInterval) + 1u
            );
            g_lowFpsSamples = 0;
        }
    }
    else if (static_cast<double>(fps) >= target * 0.97) {
        if (g_stableFpsSamples < 255) {
            ++g_stableFpsSamples;
        }
        g_lowFpsSamples = 0;
        if (g_stableFpsSamples >= 6) {
            if (g_autoParticleInterval > baseline) {
                --g_autoParticleInterval;
            }
            g_stableFpsSamples = 0;
        }
    }
    else {
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
    }

    if (oldInterval != g_autoParticleInterval) {
        log::info(
            "Render stability governor: particle interval {} -> {} ({} FPS / {:.0f} Hz)",
            oldInterval, g_autoParticleInterval, fps, target
        );
    }
}

void updateFpsCounter(CCDirector* director) {
    if (!director) {
        return;
    }

    auto const now = std::chrono::steady_clock::now();
    updateDisplayRefreshRate(now);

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

        updateAdaptiveParticleInterval(fps);

        if (g_fpsLabel) {
            char text[64] = {};
            if (g_displayRefreshHz >= 30.0) {
                std::snprintf(
                    text, sizeof(text), "FPS: %u | %.0fHz", fps, g_displayRefreshHz
                );
            }
            else {
                std::snprintf(text, sizeof(text), "FPS: %u | Hz:--", fps);
            }
            g_fpsLabel->setString(text);
        }

        if (g_deviceLabel) {
            auto const deviceName = deviceDisplayName();
            auto const tierName = selectedDeviceTier();
            auto const modeName = performanceModeDisplayName();
            char deviceText[200] = {};
            std::snprintf(
                deviceText, sizeof(deviceText), "TESTER 0.7.0 | %s | %s | %s",
                deviceName.c_str(), tierName.c_str(), modeName.c_str()
            );
            g_deviceLabel->setString(deviceText);
        }

        g_lastDirectorFrame = currentFrame;
        g_lastFpsSample = now;
    }
}

bool finiteSize(CCSize const& size) {
    return std::isfinite(size.width)
        && std::isfinite(size.height)
        && size.width > 0.f
        && size.height > 0.f;
}

bool behindCameraCullingEnabled() {
    auto const mod = Mod::get();
    return mod && mod->getSettingValue<bool>("behind-culling-22");
}

// Cache viewport bounds in object-layer coordinates after GD's own visibility pass.
// The minimum X of all four corners is conservative even if the camera is rotated.
void refreshBehindCullBounds(PlayLayer* layer) {
    g_behindCullBoundsReady = false;

    if (!behindCameraCullingEnabled() || !layer || !layer->m_objectLayer) {
        return;
    }

    auto* director = CCDirector::sharedDirector();
    if (!director) {
        return;
    }

    auto const screen = director->getWinSize();
    if (!finiteSize(screen)) {
        return;
    }

    auto* objectLayer = layer->m_objectLayer;
    auto const bottomLeft = objectLayer->convertToNodeSpace({0.f, 0.f});
    auto const topLeft = objectLayer->convertToNodeSpace({0.f, screen.height});
    auto const bottomRight = objectLayer->convertToNodeSpace({screen.width, 0.f});
    auto const topRight = objectLayer->convertToNodeSpace({screen.width, screen.height});

    auto const visibleLeft = std::min({
        bottomLeft.x, topLeft.x, bottomRight.x, topRight.x
    });

    if (!std::isfinite(visibleLeft)) {
        return;
    }

    // Do not cull decorations at the viewport edge; preserve a safety margin.
    g_behindCullLeft = visibleLeft - 64.f;
    g_behindCullBoundsReady = true;
}

bool shouldSkipBehindDecoration(GameObject* object) {
    if (!object || !g_behindCullBoundsReady) {
        return false;
    }

    auto* layer = PlayLayer::get();
    if (!layer || !layer->m_objectLayer
        || object->getParent() != layer->m_objectLayer) {
        return false;
    }

    // First tester scope: primary decorations only. Secondary decorations,
    // gameplay objects, triggers, UI, particle emitters and animated children
    // remain on their original rendering path.
    if (!object->m_isDecoration
        || object->m_isTrigger
        || object->m_isHide
        || object->m_isInvisible
        || object->m_isDisabled
        || object->m_isDisabled2
        || object->m_isUIObject
        || object->m_skipVisibilityCulling
        || object->m_hasParticles
        || object->m_particle
        || object->m_hasAnimatedChild) {
        return false;
    }

    auto const bounds = object->boundingBox();
    if (!std::isfinite(bounds.origin.x)
        || !std::isfinite(bounds.size.width)
        || bounds.size.width <= 0.f) {
        return false;
    }

    auto const objectRight = bounds.origin.x + bounds.size.width;
    return std::isfinite(objectRight) && objectRight < g_behindCullLeft;
}

} // namespace

// Skip only the draw traversal. Do not mutate node visibility, scheduling,
// object updates or gameplay state.
class $modify(RenderGameObject, GameObject) {
    void visit() {
        if (shouldSkipBehindDecoration(this)) {
            return;
        }
        GameObject::visit();
    }
};

class $modify(RenderDirector, CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        updateFpsCounter(this);
    }
};

// ShaderLayer Android port:
// setupShader(bool) has no Android hook address in the 2.2091 bindings, so this
// hooks the virtual visit() instead. The game's stock setup has already created
// m_renderTexture by the time it is visited. We replace that target once, keeping
// aspect ratio and updating the same size fields used by ShaderLayer::visit/update.
class $modify(RenderShaderLayer, ShaderLayer) {
    struct Fields {
        CCRenderTexture* cappedRT = nullptr;
        CCRenderTexture* backupRT = nullptr;

        CCSize oldTextureContent{0.f, 0.f};
        CCSize oldTargetTexture{0.f, 0.f};
        CCSize oldScreenSize{0.f, 0.f};
        CCSize oldTargetExtra{0.f, 0.f};
        float oldScaleFactor = 1.f;
        bool oldAntiAlias = true;

        std::uint8_t pendingVisits = 0;
        std::uint8_t stableVisits = 0;
    };

    void restoreOriginalRenderTarget() {
        auto* backup = m_fields->backupRT;
        auto* current = m_renderTexture;

        if (!backup || !current || current != m_fields->cappedRT || !m_sprite) {
            return;
        }

        auto* backupSprite = backup->getSprite();
        auto* backupTexture = backupSprite ? backupSprite->getTexture() : nullptr;
        if (!backupTexture) {
            return;
        }

        // The retained backup reference becomes the ShaderLayer-owned reference.
        m_sprite->setTexture(backupTexture);
        current->release();
        m_renderTexture = backup;

        m_textureContentSize = m_fields->oldTextureContent;
        m_targetTextureSize = m_fields->oldTargetTexture;
        m_screenSize = m_fields->oldScreenSize;
        m_targetTextureSizeExtra = m_fields->oldTargetExtra;
        m_scaleFactor = m_fields->oldScaleFactor;
        this->toggleAntiAlias(m_fields->oldAntiAlias);

        m_fields->backupRT = nullptr;
        m_fields->cappedRT = nullptr;
        m_fields->stableVisits = 0;
    }

    bool validateCappedRenderTarget() {
        if (!m_renderTexture || !m_sprite || m_renderTexture != m_fields->cappedRT) {
            return false;
        }

        auto* rtSprite = m_renderTexture->getSprite();
        auto* texture = rtSprite ? rtSprite->getTexture() : nullptr;
        if (!texture || m_sprite->getTexture() != texture) {
            return false;
        }

        auto const actualPixels = texture->getContentSizeInPixels();
        if (!finiteSize(actualPixels)) {
            return false;
        }

        if (!finiteSize(m_targetTextureSize)
            || std::abs(actualPixels.width - m_targetTextureSize.width) > 1.f
            || std::abs(actualPixels.height - m_targetTextureSize.height) > 1.f
            || !std::isfinite(m_scaleFactor)
            || m_scaleFactor <= 0.f) {
            return false;
        }

        return true;
    }

    bool applyCappedRenderTarget() {
        auto* director = CCDirector::get();
        if (!director || !m_renderTexture || !m_sprite) {
            return false;
        }

        auto* oldRT = m_renderTexture;
        auto* oldRtSprite = oldRT->getSprite();
        auto* oldTexture = oldRtSprite ? oldRtSprite->getTexture() : nullptr;
        if (!oldTexture) {
            return false;
        }

        auto const stockPixels = oldTexture->getContentSizeInPixels();
        auto const winSize = director->getWinSize();
        auto const scale = static_cast<float>(
            std::clamp<double>(effectiveRenderScale(), 0.25, 0.75)
        );

        if (!finiteSize(stockPixels) || !finiteSize(winSize)
            || !std::isfinite(scale) || scale <= 0.f || scale >= 1.f) {
            return false;
        }

        int const width = static_cast<int>(std::floor(stockPixels.width * scale));
        int const height = static_cast<int>(std::floor(stockPixels.height * scale));
        if (width < 64 || height < 64
            || width >= static_cast<int>(stockPixels.width)
            || height >= static_cast<int>(stockPixels.height)) {
            return false;
        }

        auto const oldContentScale = director->m_fContentScaleFactor;
        if (!std::isfinite(oldContentScale) || oldContentScale <= 0.f) {
            return false;
        }

        // CCRenderTexture dimensions are pixel dimensions when the Cocos content
        // scale factor is 1. Restore the game's value immediately after allocation.
        director->m_fContentScaleFactor = 1.f;
        auto* replacement = CCRenderTexture::create(
            width, height, kCCTexture2DPixelFormat_RGBA8888
        );
        director->m_fContentScaleFactor = oldContentScale;

        if (!replacement) {
            return false;
        }

        auto* replacementSprite = replacement->getSprite();
        auto* replacementTexture =
            replacementSprite ? replacementSprite->getTexture() : nullptr;
        if (!replacementTexture) {
            return false;
        }

        auto const replacementPixels =
            replacementTexture->getContentSizeInPixels();
        auto const replacementContent = replacementTexture->getContentSize();

        // Verify the driver actually created a texture close to the requested size.
        // Do not mutate the live ShaderLayer unless this check passes.
        if (!finiteSize(replacementPixels)
            || !finiteSize(replacementContent)
            || std::abs(replacementPixels.width - static_cast<float>(width)) > 1.f
            || std::abs(replacementPixels.height - static_cast<float>(height)) > 1.f
            || replacementPixels.width >= stockPixels.width
            || replacementPixels.height >= stockPixels.height) {
            return false;
        }

        auto* backupSpriteTexture = oldTexture;
        (void)backupSpriteTexture;

        // Keep the original target alive briefly as a rollback copy. If the first
        // few visits reveal inconsistent state, restore it before the game's visit.
        oldRT->retain();
        replacement->retain();

        m_fields->backupRT = oldRT;
        m_fields->oldTextureContent = m_textureContentSize;
        m_fields->oldTargetTexture = m_targetTextureSize;
        m_fields->oldScreenSize = m_screenSize;
        m_fields->oldTargetExtra = m_targetTextureSizeExtra;
        m_fields->oldScaleFactor = m_scaleFactor;
        m_fields->oldAntiAlias = m_antiAlias;

        m_sprite->setTexture(replacementTexture);
        oldRT->release(); // release the old ShaderLayer-owned reference
        m_renderTexture = replacement;

        m_textureContentSize = replacementContent;
        m_targetTextureSize = replacementPixels;
        m_screenSize = replacementPixels;
        m_targetTextureSizeExtra = CCSize{0.f, 0.f};
        m_scaleFactor = replacementPixels.height / winSize.height;
        m_sprite->setTextureRect(CCRect{
            -1.f, -1.f, replacementPixels.width + 2.f, replacementPixels.height + 2.f
        });

        // Nearest filtering makes the reduced internal target visibly pixelated.
        this->toggleAntiAlias(false);

        m_fields->cappedRT = replacement;
        m_fields->stableVisits = 0;

        if (!validateCappedRenderTarget()) {
            restoreOriginalRenderTarget();
            return false;
        }

        if (shaderRtDebugEnabled()) {
            log::info(
                "Render shader RT: {}x{} -> {}x{} (scale {:.2f}, nearest filter)",
                stockPixels.width, stockPixels.height,
                replacementPixels.width, replacementPixels.height, scale
            );
        }
        return true;
    }

    void visit() {
        auto* mod = Mod::get();
        bool const enabled = mod
            && mod->getSettingValue<bool>("shader-rt-cap")
            && !g_shaderRtFaulted;

        // This is a gameplay-only quality/performance setting. The editor preview
        // and menus keep the game's original render target.
        bool const inGameplay = PlayLayer::get() && !LevelEditorLayer::get();

        if (enabled && inGameplay) {
            auto* currentRT = m_renderTexture;

            if (m_fields->cappedRT && currentRT == m_fields->cappedRT) {
                if (!validateCappedRenderTarget()) {
                    restoreOriginalRenderTarget();
                    disableShaderRtAfterFault("post-swap render-target validation failed");
                }
                else if (m_fields->backupRT) {
                    ++m_fields->stableVisits;
                    if (m_fields->stableVisits >= 3) {
                        m_fields->backupRT->release();
                        m_fields->backupRT = nullptr;
                    }
                }
            }
            else {
                // The game can rebuild ShaderLayer after a reset/resize. If it did,
                // the new stock pointer is different; drop any old backup and cap
                // the newly-created target instead.
                if (m_fields->backupRT) {
                    m_fields->backupRT->release();
                    m_fields->backupRT = nullptr;
                }
                m_fields->cappedRT = nullptr;
                m_fields->stableVisits = 0;

                if (!currentRT || !m_sprite || !m_sprite->getTexture()) {
                    if (++m_fields->pendingVisits > 10) {
                        disableShaderRtAfterFault(
                            "ShaderLayer render target did not become ready after 10 visits"
                        );
                    }
                }
                else {
                    m_fields->pendingVisits = 0;
                    if (!applyCappedRenderTarget()) {
                        disableShaderRtAfterFault(
                            "invalid stock dimensions, allocation failure, or replacement verification failed"
                        );
                    }
                }
            }
        }

        ShaderLayer::visit();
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
        auto const interval = static_cast<std::uint8_t>(
            std::clamp<unsigned int>(
                std::max<unsigned int>(
                    baseParticleUpdateInterval(), g_autoParticleInterval
                ),
                1u, 4u
            )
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
        CCLabelBMFont* deviceLabel = nullptr;
    };

    void updateVisibility(float dt) {
        // Always preserve Geometry Dash's native visibility and section logic.
        PlayLayer::updateVisibility(dt);
        refreshBehindCullBounds(this);
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        detectAndroidDevice();
        g_fpsLabel = nullptr;
        g_deviceLabel = nullptr;
        g_fpsSampleReady = false;
        g_displayRefreshHz = 0.0;
        g_lastRefreshProbe = {};
        g_autoParticleInterval = baseParticleUpdateInterval();
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        g_behindCullBoundsReady = false;
        g_behindCullLeft = 0.f;

        if (behindCameraCullingEnabled()) {
            log::info("Render TESTER: 2.2 primary-decoration behind-camera draw culling enabled");
        }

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

        if (Mod::get()->getSettingValue<bool>("show-device-info")) {
            auto label = CCLabelBMFont::create(
                "Android device | profile | mode", "chatFont.fnt"
            );
            if (label) {
                auto const size = CCDirector::sharedDirector()->getWinSize();
                label->setAnchorPoint({1.f, 1.f});
                label->setPosition({size.width - 12.f, size.height - 27.f});
                label->setScale(0.38f);
                label->setOpacity(220);
                label->setColor({175, 195, 225});
                label->setID("render-device-hud");
                this->addChild(label, 100000);

                m_fields->deviceLabel = label;
                g_deviceLabel = label;
            }
        }

        return true;
    }

    void onExit() {
        if (m_fields->fpsLabel && g_fpsLabel == m_fields->fpsLabel) {
            g_fpsLabel = nullptr;
            g_fpsSampleReady = false;
        }
        if (m_fields->deviceLabel && g_deviceLabel == m_fields->deviceLabel) {
            g_deviceLabel = nullptr;
        }
        g_autoParticleInterval = 1;
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        g_behindCullBoundsReady = false;
        PlayLayer::onExit();
    }
};
