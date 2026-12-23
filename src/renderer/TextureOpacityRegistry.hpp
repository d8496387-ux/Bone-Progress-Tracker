#pragma once
#include "TextureOpacityProof.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
namespace rendercore {
struct TextureOpacityIdentity {
    std::uintptr_t objectAddress=0;
    std::uint32_t objectId=0,textureName=0,width=0,height=0,pixelFormat=0;
    bool valid() const noexcept { return objectAddress&&objectId&&textureName&&width&&height; }
    bool operator==(TextureOpacityIdentity const&) const = default;
};
struct TextureOpacitySourceInfo {
    std::uint32_t imageWidth=0,imageHeight=0,textureWidth=0,textureHeight=0;
    int bitsPerComponent=0;
    bool hasAlpha=false,rgba8888=false,dataAvailable=false;
    float maxS=0.f,maxT=0.f;
};
inline bool isEligibleRgba8TextureSource(TextureOpacitySourceInfo const& s) noexcept {
    return s.dataAvailable&&s.hasAlpha&&s.bitsPerComponent==8&&s.rgba8888
        &&s.imageWidth&&s.imageHeight&&s.imageWidth==s.textureWidth
        &&s.imageHeight==s.textureHeight&&s.maxS==1.f&&s.maxT==1.f;
}
inline bool checkedRgba8ByteCount(std::uint32_t width,std::uint32_t height,std::size_t& out) noexcept {
    out=0;
    if(!width||!height||static_cast<std::size_t>(width)>std::numeric_limits<std::size_t>::max()/4) return false;
    auto const row=static_cast<std::size_t>(width)*4;
    if(static_cast<std::size_t>(height)>std::numeric_limits<std::size_t>::max()/row) return false;
    out=row*static_cast<std::size_t>(height); return true;
}
// Bounded non-owning cache: no CCTexture2D retain/release or destructor hook.
// Object ID, GL name, dimensions and format protect against address reuse.
class TextureOpacityRegistry {
public:
    static constexpr std::size_t kCapacity=16;
    bool store(TextureOpacityIdentity const& key,TextureOpacityProof&& proof) {
        if(!key.valid()||!proof.valid()) return false;
        Entry* dst=nullptr;
        for(auto& e:m_entries) if(e.occupied&&e.identity==key){dst=&e;break;}
        if(!dst) for(auto& e:m_entries) if(!e.occupied){dst=&e;break;}
        if(!dst){dst=&m_entries[0];for(auto& e:m_entries)if(e.lastUsed<dst->lastUsed)dst=&e;}
        dst->proof.reset(); dst->identity=key; dst->proof=std::move(proof);
        dst->lastUsed=nextTimestamp(); dst->occupied=true; return true;
    }
    TextureOpacityProof const* find(TextureOpacityIdentity const& key) noexcept {
        if(!key.valid()) return nullptr;
        for(auto& e:m_entries) if(e.occupied&&e.identity==key){e.lastUsed=nextTimestamp();return &e.proof;}
        return nullptr;
    }
    void invalidate(std::uintptr_t address,std::uint32_t id) noexcept {
        if(!address) return;
        for(auto& e:m_entries) if(e.occupied&&e.identity.objectAddress==address
            &&(!id||e.identity.objectId==id)) clear(e);
    }
    void clear() noexcept { for(auto& e:m_entries) clear(e); }
    std::size_t size() const noexcept { std::size_t n=0;for(auto const& e:m_entries)if(e.occupied)++n;return n; }
private:
    struct Entry { TextureOpacityIdentity identity{}; TextureOpacityProof proof{}; std::uint64_t lastUsed=0; bool occupied=false; };
    static void clear(Entry& e) noexcept {e.proof.reset();e.identity={};e.lastUsed=0;e.occupied=false;}
    std::uint64_t nextTimestamp() noexcept {
        if(m_clock==std::numeric_limits<std::uint64_t>::max()){for(auto& e:m_entries)if(e.occupied)e.lastUsed=1;m_clock=1;}
        return ++m_clock;
    }
    std::array<Entry,kCapacity> m_entries{};
    std::uint64_t m_clock=0;
};
} // namespace rendercore
