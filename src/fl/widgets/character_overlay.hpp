#pragma once

#include <cstddef>
#include <string>

#include <ftxui/component/component.hpp>

#include "fl/presentation/session_context.hpp"

namespace fl::widgets {

class CharacterOverlay : public ftxui::ComponentBase {
public:
  CharacterOverlay(fl::context::AccountReadCtx ctx, std::size_t party_index,
                   fl::presentation::PartyInteraction events);
  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

private:
  fl::context::AccountReadCtx ctx_;
  std::size_t party_index_{0};
  std::size_t member_index_{0};
  std::string message_;
  fl::presentation::PartyIntents intents_;
  fl::events::PartyBus::Subscription<fl::events::CombatAffinityResolved> affinity_outcome_;
};

} // namespace fl::widgets
