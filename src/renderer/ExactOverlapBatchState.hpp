#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
namespace rendercore {
namespace exactOverlapGl {
inline constexpr std::uint32_t kZero=0, kOne=1, kSrcAlpha=0x0302;
inline constexpr std::uint32_t kOneMinusSrcAlpha=0x0303, kFuncAdd=0x8006;
}
struct ExactOverlapShaderBlendParameters {
 bool queryComplete=false,blendingEnabled=true;
 std::uint32_t currentProgram=0,nodeProgram=0,stockProgram=0;
 std::array<bool,4> colorWriteMask{};
 std::uint32_t sourceRgb=0,destinationRgb=0,sourceAlpha=0,destinationAlpha=0;
 std::uint32_t equationRgb=0,equationAlpha=0;
};
inline bool exactOverlapOpaqueSourceFactor(std::uint32_t f) noexcept {
 return f==exactOverlapGl::kOne||f==exactOverlapGl::kSrcAlpha;
}
inline bool exactOverlapZeroDestinationFactor(std::uint32_t f) noexcept {
 return f==exactOverlapGl::kZero||f==exactOverlapGl::kOneMinusSrcAlpha;
}
// The phase 1/3 texture + vertex proofs establish source alpha == 1.
inline bool provesExactOverlapOpaqueOutput(ExactOverlapShaderBlendParameters const& s) noexcept {
 if(!s.queryComplete||!s.stockProgram||s.nodeProgram!=s.stockProgram
    ||s.currentProgram!=s.stockProgram) return false;
 for(bool writable:s.colorWriteMask) if(!writable) return false;
 if(!s.blendingEnabled) return true;
 if(s.equationRgb!=exactOverlapGl::kFuncAdd||s.equationAlpha!=exactOverlapGl::kFuncAdd) return false;
 return exactOverlapOpaqueSourceFactor(s.sourceRgb)
  &&exactOverlapZeroDestinationFactor(s.destinationRgb)
  &&exactOverlapOpaqueSourceFactor(s.sourceAlpha)
  &&exactOverlapZeroDestinationFactor(s.destinationAlpha);
}
struct ExactOverlapClipParameters {
 bool queryComplete=false,ancestorGridKnownAbsent=false;
 bool stencilEnabled=true,scissorEnabled=true,depthEnabled=true;
 bool sampleAlphaToCoverageEnabled=true,sampleCoverageEnabled=true;
 bool alphaTestEnabled=true,colorLogicOpEnabled=true;
};
inline bool provesExactOverlapClipEquivalent(ExactOverlapClipParameters const& s) noexcept {
 return s.queryComplete&&s.ancestorGridKnownAbsent&&!s.stencilEnabled&&!s.scissorEnabled
  &&!s.depthEnabled&&!s.sampleAlphaToCoverageEnabled&&!s.sampleCoverageEnabled
  &&!s.alphaTestEnabled&&!s.colorLogicOpEnabled;
}
struct ExactOverlapBatchIdentity {
 std::uintptr_t contextIdentity=0,batchAddress=0;
 std::uint32_t batchObjectId=0;
 std::uintptr_t atlasAddress=0;
 std::uint32_t atlasObjectId=0;
 std::uintptr_t textureAddress=0;
 std::uint32_t textureObjectId=0,textureName=0;
 std::uintptr_t quadDataAddress=0,indexDataAddress=0;
 std::uint32_t totalQuads=0,atlasCapacity=0,vertexVbo=0,indexVbo=0;
 bool valid() const noexcept {
  return contextIdentity&&batchAddress&&batchObjectId&&atlasAddress&&atlasObjectId
   &&textureAddress&&textureObjectId&&textureName&&quadDataAddress&&indexDataAddress
   &&totalQuads&&atlasCapacity>=totalQuads&&vertexVbo&&indexVbo;
 }
 bool sameBatchObject(ExactOverlapBatchIdentity const& o) const noexcept {
  return batchAddress==o.batchAddress&&batchObjectId==o.batchObjectId;
 }
 bool operator==(ExactOverlapBatchIdentity const&) const = default;
};
struct ExactOverlapBatchStateSnapshot {
 ExactOverlapBatchIdentity identity{};
 std::uint64_t frameSerial=0;
 bool shaderBlendKnownOpaque=false,clipStateKnownEquivalent=false;
 // Evidence belongs to this native draw and Director frame only.
 bool stableForFrame=false;
};
struct ExactOverlapBatchStateProof {
 bool shaderBlendKnownOpaque=false,clipStateKnownEquivalent=false,stableForFrame=false;
};
class ExactOverlapBatchStateRegistry {
public:
 static constexpr std::size_t kCapacity=256;
 bool record(ExactOverlapBatchStateSnapshot const& s) noexcept {
  if(!s.identity.valid()||!s.frameSerial)return false;
  Entry* exact=nullptr;bool repeated=false;
  for(auto& e:m_entries) {
   if(!e.occupied)continue;
   if(e.snapshot.frameSerial==s.frameSerial&&e.snapshot.identity.sameBatchObject(s.identity)) {
    repeated=true;e.drawCount=2;
   }
   if(e.snapshot.frameSerial==s.frameSerial&&e.snapshot.identity==s.identity)exact=&e;
  }
  if(exact){exact->drawCount=2;exact->lastUsed=nextTimestamp();return false;}
  Entry* dst=nullptr;
  for(auto& e:m_entries)if(e.occupied&&e.snapshot.identity==s.identity){dst=&e;break;}
  if(!dst)for(auto& e:m_entries)if(!e.occupied){dst=&e;break;}
  if(!dst){dst=&m_entries[0];for(auto& e:m_entries)if(e.lastUsed<dst->lastUsed)dst=&e;}
  dst->snapshot=s;dst->drawCount=repeated?2:1;dst->lastUsed=nextTimestamp();dst->occupied=true;
  return !repeated;
 }
 ExactOverlapBatchStateProof find(ExactOverlapBatchIdentity const& id,std::uint64_t frame) noexcept {
  if(!id.valid()||!frame)return {};
  for(auto& e:m_entries) {
   if(!e.occupied||e.drawCount!=1||e.snapshot.frameSerial!=frame||!(e.snapshot.identity==id))continue;
   e.lastUsed=nextTimestamp();
   return {e.snapshot.shaderBlendKnownOpaque,e.snapshot.clipStateKnownEquivalent,e.snapshot.stableForFrame};
  }
  return {};
 }
 void clear() noexcept {for(auto& e:m_entries)e={};m_clock=0;}
private:
 struct Entry {ExactOverlapBatchStateSnapshot snapshot{};std::uint64_t lastUsed=0;std::uint8_t drawCount=0;bool occupied=false;};
 std::uint64_t nextTimestamp() noexcept {
  if(m_clock==std::numeric_limits<std::uint64_t>::max()) {
   std::uint64_t t=1;for(auto& e:m_entries)if(e.occupied)e.lastUsed=t++;m_clock=t;
  }
  return ++m_clock;
 }
 std::array<Entry,kCapacity> m_entries{};
 std::uint64_t m_clock=0;
};
} // namespace rendercore
