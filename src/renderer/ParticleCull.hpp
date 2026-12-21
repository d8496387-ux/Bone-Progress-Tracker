#pragma once
#include <algorithm>
#include <cmath>
namespace rendercore {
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
  auto tx=[&](double x,double y){return a.originX+x*a.xAxisX+y*a.yAxisX;};
  auto ty=[&](double x,double y){return a.originY+x*a.xAxisY+y*a.yAxisY;};
  double const xs[4]={tx(m_left,m_bottom),tx(m_right,m_bottom),tx(m_left,m_top),tx(m_right,m_top)};
  double const ys[4]={ty(m_left,m_bottom),ty(m_right,m_bottom),ty(m_left,m_top),ty(m_right,m_top)};
  l=xs[0];r=xs[0];b=ys[0];t=ys[0];
  for(int i=0;i<4;++i){if(!std::isfinite(xs[i])||!std::isfinite(ys[i]))return false;l=std::min(l,xs[i]);r=std::max(r,xs[i]);b=std::min(b,ys[i]);t=std::max(t,ys[i]);}
  return true;
 }
 double m_left=0,m_bottom=0,m_right=0,m_top=0;
 bool m_hasParticle=false,m_valid=true;
};
} // namespace rendercore
