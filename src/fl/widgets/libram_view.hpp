#pragma once

#include <ftxui/component/component.hpp>
#include <optional>
#include <string>
#include <vector>

#include "fl/primitives/discovery_journal.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/presentation/session_context.hpp"

namespace fl::widgets {

class LibramView : public ftxui::ComponentBase {
public:
  explicit LibramView(const fl::primitives::DiscoveryJournal& journal,
                      std::optional<fl::skills::SkillId> selected = std::nullopt,
                      const fl::primitives::PartyData* party = nullptr,
                      const entt::registry* reg = nullptr,
                      fl::presentation::PartyInteraction events = {});
  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

private:
  void refresh();
  const fl::primitives::DiscoveryJournal& journal_;
  std::vector<fl::skills::SkillId> skills_;
  std::vector<std::string> names_;
  int selected_{0};
  ftxui::Component menu_;
  const fl::primitives::PartyData* party_{};
  const entt::registry* reg_{};
  fl::presentation::PartyIntents intents_;
  int member_{0};
  std::string action_status_;
  fl::events::PartyBus::Subscription<fl::events::ForgottenSkillFarmResolved> farm_outcome_;
};

} // namespace fl::widgets
