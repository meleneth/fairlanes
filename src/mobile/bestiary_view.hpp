#pragma once
#include "battlefield_scene.hpp"
#include "widgets.hpp"
#include <cmath>

namespace fl::mobile {
class BestiaryView {
  std::size_t selected_{};
  float angle_{};
  bool rotating_{true};
  static constexpr std::size_t count=battlefield_content::gallery.size()+1;
  struct Regions { Rect title, preview, previous, next, rotate, back; };
  static Regions compose(Rect canvas) {
    const float w=canvas.w-8, h=canvas.h, cell=(w-8)/3;
    return {{4,4,w-84,44},{4,52,w,std::max(1.0F,h-104)},
      {4,h-48,cell,44},{8+cell,h-48,cell,44},{12+2*cell,h-48,cell,44},
      {canvas.w-84,4,80,36}};
  }
public:
  void advance(double seconds) {
    if(rotating_) angle_=std::fmod(angle_+static_cast<float>(seconds)*0.65F,6.2831853F);
  }
  bool activate(Rect canvas,float x,float y) {
    const auto r=compose(canvas);
    if(r.previous.contains(x,y)) selected_=(selected_+count-1)%count;
    if(r.next.contains(x,y)) selected_=(selected_+1)%count;
    if(r.rotate.contains(x,y)) rotating_=!rotating_;
    return r.back.contains(x,y);
  }
  void draw(SDL_Renderer* renderer,Rect canvas,BattlefieldScene& battlefield) {
    clear_background(renderer);
    const auto r=compose(canvas);
    const auto name=selected_<battlefield_content::gallery.size() ?
      battlefield_content::gallery[selected_].name : std::string_view{"Scarecrow (fallback)"};
    label(renderer,r.title.x,r.title.y,"BESTIARY "+std::to_string(selected_+1)+"/"+std::to_string(count));
    label(renderer,r.title.x,r.title.y+18,std::string(name));
    if(!battlefield.draw(renderer,r.preview,{},selected_,angle_))
      label(renderer,r.preview.x+4,r.preview.y+4,battlefield.error().substr(0,42));
    button(renderer,r.previous,"Previous");
    button(renderer,r.next,"Next");
    button(renderer,r.rotate,rotating_?"Rotate ON":"Rotate OFF",rotating_);
    button(renderer,r.back,"Back");
  }
};
} // namespace fl::mobile
