#pragma once
#include "battlefield_scene.hpp"
#include <functional>
#include <utility>
#include "widgets.hpp"
#include <cstdint>

namespace fl::mobile {
class ChaosAttractView {
  std::uint64_t seed_;
  std::size_t parties_;
  std::function<BattlefieldRoster(std::size_t)> roster_;
  bool active_{};
  std::size_t selected_{};
  int speed_{1};
  struct Regions { Rect title, battlefield, previous, next, speed, back; };
  static Regions compose(Rect canvas) {
    const float w=canvas.w-8, h=canvas.h, cell=(w-8)/3;
    return {{4,4,w-84,44},{4,52,w,std::max(1.0F,h-104)},
      {4,h-48,cell,44},{8+cell,h-48,cell,44},{12+2*cell,h-48,cell,44},
      {canvas.w-84,4,80,36}};
  }
public:
  ChaosAttractView(std::uint64_t seed, std::size_t parties,
                   std::function<BattlefieldRoster(std::size_t)> roster)
      : seed_(seed), parties_(parties), roster_(std::move(roster)) {}
  void enter() { active_=true; selected_=0; speed_=1; }
  void leave() { active_=false; }
  int speed() const noexcept { return speed_; }
  bool activate(Rect canvas,float x,float y) {
    const auto r=compose(canvas);
    if(r.previous.contains(x,y)) selected_=(selected_+parties_-1)%parties_;
    if(r.next.contains(x,y)) selected_=(selected_+1)%parties_;
    if(r.speed.contains(x,y)) speed_=speed_==4 ? 1 : speed_*2;
    return r.back.contains(x,y);
  }
  void draw(SDL_Renderer* renderer,Rect canvas,BattlefieldScene& battlefield) {
    clear_background(renderer);
    const auto r=compose(canvas);
    label(renderer,r.title.x,r.title.y,"CHAOS ATTRACT");
    label(renderer,r.title.x,r.title.y+18,"Party "+std::to_string(selected_+1)+" / seed "+std::to_string(seed_));
    if(active_ && !battlefield.draw(renderer,r.battlefield,roster_(selected_)))
      label(renderer,r.battlefield.x+4,r.battlefield.y+4,battlefield.error().substr(0,42));
    button(renderer,r.previous,"Prev party"); button(renderer,r.next,"Next party");
    button(renderer,r.speed,std::to_string(speed_)+"x speed");
    button(renderer,r.back,"Back");
  }
};
} // namespace fl::mobile
