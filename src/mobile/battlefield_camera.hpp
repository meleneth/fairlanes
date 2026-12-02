#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace fl::mobile {
struct BattlefieldCamera {
  using Point = std::array<float,3>;
  using Uniform = std::array<float,16>;
  static constexpr float battlefield_pitch = 0.3490658504F;
  static constexpr float battlefield_vertical_fov = 0.3839724354F;
  static constexpr float gallery_pitch = 0.607450F;
  static constexpr float padding = 0.96F;
  static constexpr float depth_scale = 0.035F;

  // Rows of the world-to-clip transform, shared by GPU and overlays.
  Uniform rows{};
  static BattlefieldCamera make(float aspect,float pitch,float yaw,float scale,Point center) {
    const float c=std::cos(yaw), s=std::sin(yaw);
    const float up=std::cos(pitch), forward=std::sin(pitch);
    const float sx=scale/std::max(1.0F,aspect);
    const float sy=scale*std::min(1.0F,aspect);
    BattlefieldCamera result;
    result.rows={c*sx,0,s*sx,0,
      -s*forward*sy,up*sy,c*forward*sy,0,
      -s*up*depth_scale,-forward*depth_scale,c*up*depth_scale,0.5F,
      0,0,0,1};
    for(std::size_t row=0;row<3;++row)
      for(std::size_t axis=0;axis<3;++axis)
        result.rows[row*4+3]-=result.rows[row*4+axis]*center[axis];
    return result;
  }
  static BattlefieldCamera battlefield(float aspect,Point low,Point high) {
    const float up=std::cos(battlefield_pitch), forward=std::sin(battlefield_pitch);
    const float sy=1.0F/std::tan(battlefield_vertical_fov*0.5F);
    const float sx=sy/std::max(0.01F,aspect);
    const Point center{(low[0]+high[0])*0.5F,(low[1]+high[1])*0.5F,(low[2]+high[2])*0.5F};
    constexpr float near_plane=0.1F;
    float distance=near_plane;
    float max_depth=0;
    // Fit each corner at its actual perspective depth rather than fitting
    // the entire box at the depth of its nearest corner.
    for(float x : {low[0],high[0]})
      for(float y : {low[1],high[1]})
        for(float z : {low[2],high[2]}) {
          const float dx=x-center[0], dy=y-center[1], dz=z-center[2];
          const float vertical=up*dy+forward*dz;
          const float depth=-forward*dy+up*dz;
          distance=std::max(distance,std::max({near_plane,std::abs(dx)*sx/padding,
            std::abs(vertical)*sy/padding})-depth);
          max_depth=std::max(max_depth,depth);
        }
    const float far_plane=distance+max_depth+64.0F;
    const float a=far_plane/(far_plane-near_plane);
    const float b=-near_plane*a;
    BattlefieldCamera result;
    result.rows={sx,0,0,-sx*center[0],
      0,up*sy,forward*sy,-sy*(up*center[1]+forward*center[2]),
      0,-forward*a,up*a,a*(distance+forward*center[1]-up*center[2])+b,
      0,-forward,up,distance+forward*center[1]-up*center[2]};
    return result;
  }
  static BattlefieldCamera gallery(float aspect,float yaw,float radius,float center_y) {
    return make(aspect,gallery_pitch,yaw,0.82F/std::max(0.1F,radius),{0,center_y,0});
  }
  Point project(Point point) const {
    Point result{};
    for(std::size_t row=0;row<3;++row) {
      result[row]=rows[row*4+3];
      for(std::size_t axis=0;axis<3;++axis)
        result[row]+=rows[row*4+axis]*point[axis];
    }
    float w=rows[15];
    for(std::size_t axis=0;axis<3;++axis) w+=rows[12+axis]*point[axis];
    if(std::abs(w)>0.00001F) for(auto& component:result) component/=w;
    return result;
  }
};
} // namespace fl::mobile
