#pragma once
#include "fl/context.hpp"
#include <ftxui/component/component_base.hpp>

namespace fl::widgets {
class RaidView : public ftxui::ComponentBase {
public:
  explicit RaidView(fl::context::AccountReadCtx ctx) : ctx_(ctx) {}
  ftxui::Element Render() override;

private:
  fl::context::AccountReadCtx ctx_;
};
} // namespace fl::widgets
