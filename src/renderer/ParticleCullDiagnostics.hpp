#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
namespace rendercore {
enum class ParticleCullReason : std::size_t {
 Culled,Batched,Empty,InvalidStorage,BudgetExhausted,UnsafeHierarchy,GridActive,
 UnsupportedCamera,Non2DTransform,UnsupportedPosition,UninitializedFreePosition,
 MissingDirector,InvalidViewport,InvalidBounds,VisibleEarlyExit,VisibleConservativeBounds,Count
};
inline constexpr std::size_t kParticleCullReasonCount=static_cast<std::size_t>(ParticleCullReason::Count);
constexpr char const* particleCullReasonName(ParticleCullReason r) noexcept {
 switch(r){
 case ParticleCullReason::Culled:return "OFFSCREEN";case ParticleCullReason::Batched:return "BATCHED";
 case ParticleCullReason::Empty:return "EMPTY";case ParticleCullReason::InvalidStorage:return "STORAGE";
 case ParticleCullReason::BudgetExhausted:return "BUDGET";case ParticleCullReason::UnsafeHierarchy:return "SCENE";
 case ParticleCullReason::GridActive:return "GRID";case ParticleCullReason::UnsupportedCamera:return "CAMERA";
 case ParticleCullReason::Non2DTransform:return "3D-TRANSFORM";case ParticleCullReason::UnsupportedPosition:return "POSITION";
 case ParticleCullReason::UninitializedFreePosition:return "FREE-ORIGIN";case ParticleCullReason::MissingDirector:return "DIRECTOR";
 case ParticleCullReason::InvalidViewport:return "VIEWPORT";case ParticleCullReason::InvalidBounds:return "BOUNDS";
 case ParticleCullReason::VisibleEarlyExit:return "VISIBLE-EARLY";case ParticleCullReason::VisibleConservativeBounds:return "VISIBLE-BOUNDS";
 case ParticleCullReason::Count:break;
 }return "NO-DATA";
}
class ParticleCullDiagnostics {
public:
 void record(ParticleCullReason r) noexcept {auto i=static_cast<std::size_t>(r);if(i>=m_counts.size())return;if(m_counts[i]!=std::numeric_limits<std::uint32_t>::max())++m_counts[i];if(m_total!=std::numeric_limits<std::uint64_t>::max())++m_total;}
 std::uint32_t count(ParticleCullReason r)const noexcept{auto i=static_cast<std::size_t>(r);return i<m_counts.size()?m_counts[i]:0;}
 std::uint64_t total()const noexcept{return m_total;}
 ParticleCullReason dominantReason()const noexcept{std::size_t best=m_counts.size();std::uint32_t n=0;for(std::size_t i=0;i<m_counts.size();++i)if(m_counts[i]>n){best=i;n=m_counts[i];}return best==m_counts.size()?ParticleCullReason::Count:static_cast<ParticleCullReason>(best);}
 std::uint32_t dominantCount()const noexcept{auto r=dominantReason();return r==ParticleCullReason::Count?0:count(r);}
 std::array<std::uint32_t,kParticleCullReasonCount> const& counts()const noexcept{return m_counts;}
 void reset()noexcept{m_counts.fill(0);m_total=0;}
private:
 std::array<std::uint32_t,kParticleCullReasonCount> m_counts{};
 std::uint64_t m_total=0;
};
} // namespace rendercore
