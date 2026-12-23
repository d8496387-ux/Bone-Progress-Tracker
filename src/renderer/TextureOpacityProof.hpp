#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>
namespace rendercore {
struct TextureUvBounds { float minU=0.f, maxU=0.f, minV=0.f, maxV=0.f; };
struct TextureOpacitySamplingState {
    bool mipmapsKnownDisabled=false;
    bool wrapClampToEdgeKnown=false;
    bool filterFootprintKnownWithinOneTexel=false;
};
// RGBA8 CPU proof. Each 8x8 tile must be fully alpha-opaque. Queries require
// a known <=1-texel filter footprint, no mipmaps and clamp-to-edge wrapping.
class TextureOpacityProof {
public:
    static constexpr std::uint32_t kTileSize=8;
    static constexpr std::uint32_t kMaxTextureDimension=16384;
    static constexpr std::uint64_t kMaxTileCells=65536;
    bool buildRGBA8(std::uint8_t const* pixels,std::size_t byteCount,std::uint32_t width,
                    std::uint32_t height,std::size_t rowStrideBytes) {
        reset();
        if(!pixels||!width||!height||width>kMaxTextureDimension||height>kMaxTextureDimension
            ||static_cast<std::size_t>(width)>std::numeric_limits<std::size_t>::max()/4) return false;
        auto const rowBytes=static_cast<std::size_t>(width)*4;
        if(rowStrideBytes<rowBytes) return false;
        if(height>1&&rowStrideBytes>(std::numeric_limits<std::size_t>::max()-rowBytes)/(height-1)) return false;
        auto const required=static_cast<std::size_t>(height-1)*rowStrideBytes+rowBytes;
        if(byteCount<required) return false;
        auto const columns=(width+kTileSize-1)/kTileSize;
        auto const rows=(height+kTileSize-1)/kTileSize;
        auto const cells=static_cast<std::uint64_t>(columns)*rows;
        if(!cells||cells>kMaxTileCells) return false;
        auto const stride=static_cast<std::size_t>(columns)+1;
        auto const prefixRows=static_cast<std::size_t>(rows)+1;
        if(prefixRows>std::numeric_limits<std::size_t>::max()/stride) return false;
        std::vector<std::uint32_t> prefix(stride*prefixRows,0);
        for(std::uint32_t ty=0;ty<rows;++ty) {
            auto const y0=ty*kTileSize, y1=std::min(height,y0+kTileSize);
            for(std::uint32_t tx=0;tx<columns;++tx) {
                auto const x0=tx*kTileSize, x1=std::min(width,x0+kTileSize);
                bool opaque=true;
                for(auto y=y0;y<y1&&opaque;++y) {
                    auto const* row=pixels+static_cast<std::size_t>(y)*rowStrideBytes;
                    for(auto x=x0;x<x1;++x) if(row[static_cast<std::size_t>(x)*4+3]!=255) { opaque=false; break; }
                }
                auto const failed=opaque?0u:1u;
                auto const index=static_cast<std::size_t>(ty+1)*stride+tx+1;
                prefix[index]=failed+prefix[index-stride]+prefix[index-1]-prefix[index-stride-1];
            }
        }
        m_width=width; m_height=height; m_columns=columns; m_rows=rows;
        m_prefix=std::move(prefix); m_valid=true; return true;
    }
    void reset() noexcept { m_width=0; m_height=0; m_columns=0; m_rows=0; m_prefix.clear(); m_valid=false; }
    bool valid() const noexcept { return m_valid; }
    bool regionOpaque(TextureUvBounds const& uv,TextureOpacitySamplingState const& sampling) const noexcept {
        if(!m_valid||!sampling.mipmapsKnownDisabled||!sampling.wrapClampToEdgeKnown
            ||!sampling.filterFootprintKnownWithinOneTexel) return false;
        if(!std::isfinite(uv.minU)||!std::isfinite(uv.maxU)||!std::isfinite(uv.minV)||!std::isfinite(uv.maxV)
            ||uv.minU<0.f||uv.minV<0.f||uv.maxU>1.f||uv.maxV>1.f
            ||uv.minU>=uv.maxU||uv.minV>=uv.maxV) return false;
        // Expand by one texel for the proven filter footprint; clamp only with
        // explicitly established clamp-to-edge wrapping.
        auto const x0f=std::floor(static_cast<double>(uv.minU)*m_width)-1.0;
        auto const y0f=std::floor(static_cast<double>(uv.minV)*m_height)-1.0;
        auto const x1f=std::ceil(static_cast<double>(uv.maxU)*m_width)+1.0;
        auto const y1f=std::ceil(static_cast<double>(uv.maxV)*m_height)+1.0;
        auto const x0=static_cast<std::uint32_t>(std::max(0.0,x0f));
        auto const y0=static_cast<std::uint32_t>(std::max(0.0,y0f));
        auto const x1=static_cast<std::uint32_t>(std::min(static_cast<double>(m_width-1),x1f));
        auto const y1=static_cast<std::uint32_t>(std::min(static_cast<double>(m_height-1),y1f));
        if(x0>x1||y0>y1) return false;
        auto const tx0=x0/kTileSize, ty0=y0/kTileSize, tx1=x1/kTileSize, ty1=y1/kTileSize;
        auto const stride=static_cast<std::size_t>(m_columns)+1;
        auto const a=m_prefix[static_cast<std::size_t>(ty0)*stride+tx0];
        auto const b=m_prefix[static_cast<std::size_t>(ty0)*stride+tx1+1];
        auto const c=m_prefix[static_cast<std::size_t>(ty1+1)*stride+tx0];
        auto const d=m_prefix[static_cast<std::size_t>(ty1+1)*stride+tx1+1];
        return d-b-c+a==0;
    }
private:
    std::uint32_t m_width=0,m_height=0,m_columns=0,m_rows=0;
    std::vector<std::uint32_t> m_prefix;
    bool m_valid=false;
};
} // namespace rendercore
