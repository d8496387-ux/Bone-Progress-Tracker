#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <cstdint>

namespace rendercore {

inline constexpr std::uint32_t kParticleCullViewportProbeStride = 4;

// Check the first particle immediately, then every fourth particle.
// The accumulated bounds are monotonic: once they touch the viewport,
// including more particles cannot make them stop intersecting.
constexpr bool shouldProbeParticleCullViewport(
    std::uint32_t particlesScanned
) noexcept {
    return particlesScanned == 1
        || (particlesScanned > 1
            && particlesScanned % kParticleCullViewportProbeStride == 0);
}

enum class ParticleCullPositionMode { Free, Relative, Grouped };
struct ParticleCullViewport { double left=0,bottom=0,right=0,top=0; bool valid=false; };
struct ParticleCullBasis { double originX=0,originY=0,xAxisX=1,xAxisY=0,yAxisX=0,yAxisY=1; };
class ParticleCullBounds {
public:
 bool include(double px,double py,double sx,double sy,double size,ParticleCullPositionMode mode,double cx,double cy) noexcept {
  if(!m_valid||!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(size)||!std::isfinite(cx)||!std::isfinite(cy)){m_valid=false;return false;}
  double x=px,y=py;
  if(mode!=ParticleCullPositionMode::Grouped){if(!std::isfinite(sx)||!std::isfinite(sy)){m_valid=false;return false;}x-=cx-sx;y-=cy-sy;}
  double const pad=std::fabs(size)*0.7072;
  double const l=x-pad,r=x+pad,b=y-pad,t=y+pad;
  if(!std::isfinite(l)||!std::isfinite(r)||!std::isfinite(b)||!std::isfinite(t)){m_valid=false;return false;}
  if(!m_hasParticle){m_left=l;m_right=r;m_bottom=b;m_top=t;m_hasParticle=true;}
  else{m_left=std::min(m_left,l);m_right=std::max(m_right,r);m_bottom=std::min(m_bottom,b);m_top=std::max(m_top,t);}
  return true;
 }
 bool intersectsViewport(ParticleCullBasis const& a,ParticleCullViewport const& v,double margin)const noexcept{
  double l=0,r=0,b=0,t=0;if(!transformedBounds(a,v,margin,l,r,b,t))return false;
  return !(r<v.left-margin||l>v.right+margin||t<v.bottom-margin||b>v.top+margin);
 }
 bool completelyOutside(ParticleCullBasis const& a,ParticleCullViewport const& v,double margin)const noexcept{
  double l=0,r=0,b=0,t=0;if(!transformedBounds(a,v,margin,l,r,b,t))return false;
  return r<v.left-margin||l>v.right+margin||t<v.bottom-margin||b>v.top+margin;
 }
private:
 bool transformedBounds(ParticleCullBasis const& a,ParticleCullViewport const& v,double margin,double& l,double& r,double& b,double& t)const noexcept{
  if(!m_valid||!m_hasParticle||!v.valid||!std::isfinite(margin)||margin<0
   ||!std::isfinite(v.left)||!std::isfinite(v.right)||!std::isfinite(v.bottom)||!std::isfinite(v.top)
   ||v.left>v.right||v.bottom>v.top||!std::isfinite(a.originX)||!std::isfinite(a.originY)
   ||!std::isfinite(a.xAxisX)||!std::isfinite(a.xAxisY)||!std::isfinite(a.yAxisX)||!std::isfinite(a.yAxisY))return false;
  // Transform the local AABB using its center and half-extents. This is
  // algebraically equivalent to transforming all four corners, but avoids
  // four separate point transforms and the temporary corner arrays.
  double const centerX = m_left * 0.5 + m_right * 0.5;
  double const centerY = m_bottom * 0.5 + m_top * 0.5;
  double const halfWidth = m_right * 0.5 - m_left * 0.5;
  double const halfHeight = m_top * 0.5 - m_bottom * 0.5;

  double const worldCenterX =
      a.originX + centerX * a.xAxisX + centerY * a.yAxisX;
  double const worldCenterY =
      a.originY + centerX * a.xAxisY + centerY * a.yAxisY;
  double const worldHalfWidth =
      halfWidth * std::fabs(a.xAxisX) + halfHeight * std::fabs(a.yAxisX);
  double const worldHalfHeight =
      halfWidth * std::fabs(a.xAxisY) + halfHeight * std::fabs(a.yAxisY);

  // Bound roundoff from cancellation in the center/extent form using the
  // absolute input magnitudes, then still round each final edge outward.
  double const magnitudeX = std::fabs(a.originX)
      + (std::fabs(m_left) + std::fabs(m_right)) * std::fabs(a.xAxisX)
      + (std::fabs(m_bottom) + std::fabs(m_top)) * std::fabs(a.yAxisX);
  double const magnitudeY = std::fabs(a.originY)
      + (std::fabs(m_left) + std::fabs(m_right)) * std::fabs(a.xAxisY)
      + (std::fabs(m_bottom) + std::fabs(m_top)) * std::fabs(a.yAxisY);
  double const roundingGuardX =
      32.0 * std::numeric_limits<double>::epsilon() * magnitudeX;
  double const roundingGuardY =
      32.0 * std::numeric_limits<double>::epsilon() * magnitudeY;

  double const rawLeft = worldCenterX - worldHalfWidth - roundingGuardX;
  double const rawRight = worldCenterX + worldHalfWidth + roundingGuardX;
  double const rawBottom = worldCenterY - worldHalfHeight - roundingGuardY;
  double const rawTop = worldCenterY + worldHalfHeight + roundingGuardY;
  if (!std::isfinite(centerX) || !std::isfinite(centerY)
      || !std::isfinite(halfWidth) || !std::isfinite(halfHeight)
      || !std::isfinite(worldCenterX) || !std::isfinite(worldCenterY)
      || !std::isfinite(worldHalfWidth) || !std::isfinite(worldHalfHeight)
      || !std::isfinite(magnitudeX) || !std::isfinite(magnitudeY)
      || !std::isfinite(roundingGuardX) || !std::isfinite(roundingGuardY)
      || !std::isfinite(rawLeft) || !std::isfinite(rawRight)
      || !std::isfinite(rawBottom) || !std::isfinite(rawTop)) {
      return false;
  }

  // Round the guarded bounds outward by one representable value. If this
  // reaches infinity, fail open instead of making an unsafe offscreen decision.
  double const infinity = std::numeric_limits<double>::infinity();
  l = std::nextafter(rawLeft, -infinity);
  r = std::nextafter(rawRight, infinity);
  b = std::nextafter(rawBottom, -infinity);
  t = std::nextafter(rawTop, infinity);
  if (!std::isfinite(l) || !std::isfinite(r)
      || !std::isfinite(b) || !std::isfinite(t)) {
      return false;
  }
  return true;
 }
 double m_left=0,m_bottom=0,m_right=0,m_top=0;
 bool m_hasParticle=false,m_valid=true;
};
} // namespace rendercore
