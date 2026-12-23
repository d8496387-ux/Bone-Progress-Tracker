#pragma once
#include "TextureOpacityProof.hpp"
#include <cmath>
#include <cstdint>
namespace rendercore {
struct TextureOpacitySamplerParameters {
    bool hasMipmaps=true;
    std::uint32_t minFilter=0,magFilter=0,wrapS=0,wrapT=0;
    bool samplerObjectsSupported=false,samplerObjectBound=false;
    bool anisotropySupported=false,anisotropyValueKnown=false;
    float anisotropy=0.f;
};
inline TextureOpacitySamplingState classifyTextureOpacitySampler(TextureOpacitySamplerParameters const& p) noexcept {
    constexpr std::uint32_t kNearest=0x2600,kLinear=0x2601,kClamp=0x812F;
    bool const minOK=p.minFilter==kNearest||p.minFilter==kLinear;
    bool const magOK=p.magFilter==kNearest||p.magFilter==kLinear;
    bool const samplerOK=!p.samplerObjectsSupported||!p.samplerObjectBound;
    bool const anisoOK=!p.anisotropySupported||(p.anisotropyValueKnown
        &&std::isfinite(p.anisotropy)&&p.anisotropy>=1.f&&p.anisotropy<=1.0001f);
    TextureOpacitySamplingState s{};
    s.mipmapsKnownDisabled=!p.hasMipmaps&&minOK;
    s.wrapClampToEdgeKnown=p.wrapS==kClamp&&p.wrapT==kClamp;
    s.filterFootprintKnownWithinOneTexel=minOK&&magOK&&samplerOK&&anisoOK;
    return s;
}
} // namespace rendercore
