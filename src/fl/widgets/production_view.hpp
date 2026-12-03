#pragma once

#include <cstddef>

#include <ftxui/component/component_base.hpp>

#include "fl/presentation/session_context.hpp"

namespace fl::widgets {

class ProductionView : public ftxui::ComponentBase {
public:
  ProductionView(fl::context::AccountReadCtx ctx, std::size_t party_index,
                 fl::presentation::PartyIntents intents);
  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

private:
  std::size_t option_count() const;
  void apply();

  fl::context::AccountReadCtx ctx_;
  fl::presentation::PartyIntents intents_;
  std::size_t party_index_{0};
  std::size_t mode_{0};
  std::size_t option_{0};
};

} // namespace fl::widgets
