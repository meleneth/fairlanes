#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace fl::mobile {
struct BattlefieldCamera {
  using Point = std::array<float,3>;
  using Uniform = std::array<float,16>;
  static constexpr float battlefield_pitch = 0.3490658504F;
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
    const float width=std::max(0.1F,high[0]-low[0]);
    const float height=std::max(0.1F,(high[1]-low[1])*up+(high[2]-low[2])*forward);
    const float scale=2*padding*std::min(std::max(1.0F,aspect)/width,
      1.0F/(height*std::min(1.0F,aspect)));
    return make(aspect,battlefield_pitch,0,scale,
      {(low[0]+high[0])*0.5F,(low[1]+high[1])*0.5F,(low[2]+high[2])*0.5F});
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
    return result;
  }
};
} // namespace fl::mobile
