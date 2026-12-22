#pragma once

#include <array>
#include <cstdint>

namespace cocos2d { class CCTextureAtlas; class CCGLProgram; }

namespace rendercore {

// Runtime-resolved compute path. False means caller must execute its CPU/native fallback.
bool trySubmitGpuQuadCull(
    cocos2d::CCTextureAtlas* atlas,
    cocos2d::CCGLProgram* stockProgram,
    std::array<float, 16> const& mvp,
    std::uintptr_t contextIdentity
) noexcept;

// Forget cached GL names when the atlas is structurally recreated or GL context changes.
void invalidateGpuQuadCullAtlas(cocos2d::CCTextureAtlas* atlas) noexcept;
void resetGpuQuadCullForCurrentContext(std::uintptr_t contextIdentity) noexcept;

} // namespace rendercore
