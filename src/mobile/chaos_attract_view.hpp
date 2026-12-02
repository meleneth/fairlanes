#pragma once
#include "battlefield_scene.hpp"
#include "fl/grand_central.hpp"
#include "widgets.hpp"
#include <memory>
#include <cstdint>

namespace fl::mobile {
class ChaosAttractView {
  static constexpr std::uint64_t seed=0xFA17ULL;
  static constexpr std::size_t parties=5;
  std::unique_ptr<fl::GrandCentral> game_;
  std::size_t selected_{};
  int speed_{1};
  double pending_{};
  struct Regions { Rect title, battlefield, previous, next, speed, back; };
  static Regions compose(Rect canvas) {
    const float w=canvas.w-8, h=canvas.h, cell=(w-8)/3;
    return {{4,4,w-84,44},{4,52,w,std::max(1.0F,h-104)},
      {4,h-48,cell,44},{8+cell,h-48,cell,44},{12+2*cell,h-48,cell,44},
      {canvas.w-84,4,80,36}};
  }
public:
  void enter() {
    if(game_) return;
    game_=std::make_unique<fl::GrandCentral>(1,5,5,false,false,seed,false,false);
    game_->innervate_event_system(false);
    selected_=0; speed_=1; pending_=0;
  }
  void leave() { game_.reset(); pending_=0; }
  void advance(double seconds) {
    if(!game_) return;
    pending_+=seconds;
    const double interval=1.0/(game_->world_clock().effective_beats_per_wall_second()*speed_);
    for(int i=0;i<32 && pending_>=interval;++i) {
      game_->advance_beat(); pending_-=interval;
    }
    game_->resolve_visuals_for_render();
    for(const auto& party:game_->accounts().front().parties())
      if(party.log().max_entries()!=log_capacity) party.log().set_max_entries(log_capacity);
  }
  bool activate(Rect canvas,float x,float y) {
    const auto r=compose(canvas);
    if(r.previous.contains(x,y)) selected_=(selected_+parties-1)%parties;
    if(r.next.contains(x,y)) selected_=(selected_+1)%parties;
    if(r.speed.contains(x,y)) { speed_=speed_==4 ? 1 : speed_*2; pending_=0; }
    return r.back.contains(x,y);
  }
  void draw(SDL_Renderer* renderer,Rect canvas,BattlefieldScene& battlefield) {
    clear_background(renderer);
    const auto r=compose(canvas);
    label(renderer,r.title.x,r.title.y,"CHAOS ATTRACT");
    label(renderer,r.title.x,r.title.y+18,"Party "+std::to_string(selected_+1)+" / seed "+std::to_string(seed));
    if(game_ && !battlefield.draw(renderer,r.battlefield,battlefield_roster(game_->account_context(0),selected_)))
      label(renderer,r.battlefield.x+4,r.battlefield.y+4,battlefield.error().substr(0,42));
    button(renderer,r.previous,"Prev party"); button(renderer,r.next,"Next party");
    button(renderer,r.speed,std::to_string(speed_)+"x speed");
    button(renderer,r.back,"Back");
  }
};
} // namespace fl::mobile
