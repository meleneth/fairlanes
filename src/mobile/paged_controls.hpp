#pragma once
#include "management_layout.hpp"
#include "widgets.hpp"
namespace fl::mobile {
inline void draw_paged_controls(SDL_Renderer* renderer,PageRegions bounds,std::size_t page,std::size_t size,std::size_t count) {
  button(renderer,bounds.previous,"Previous",false,page>0);
  button(renderer,bounds.next,"Next",false,size != 0 && count != 0 && page < (count-1)/size);
  label(renderer,bounds.label.x+4,bounds.label.y+8,"Page "+std::to_string(page+1));
}
inline void bounded_paragraph(SDL_Renderer* renderer,Rect bounds,std::string_view value) {
  const auto columns=static_cast<std::size_t>(std::max(0.0F,bounds.w)/8);
  if(!columns)return;
  for(float y=bounds.y;y+8<=bounds.y+bounds.h&&!value.empty();y+=13) {
    auto count=std::min(columns,value.size());
    if(count<value.size()) {
      const auto space=value.substr(0,count).find_last_of(' ');
      if(space!=std::string_view::npos&&space!=0)count=space;
    }
    label(renderer,bounds.x,y,value.substr(0,count));
    value.remove_prefix(count);
    while(!value.empty()&&value.front()==' ')value.remove_prefix(1);
  }
}
}
