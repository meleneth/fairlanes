#pragma once

#include <string>
#include <string_view>

#include <ftxui/component/component.hpp>

#include "fl/presentation/session_context.hpp"

namespace fl::primitives {
class ObjectiveSystem;
}
namespace fl::primitives {
struct PartyData;
}

namespace fl::widgets {

class StoryScreen : public ftxui::ComponentBase {
public:
  enum class Start { Objectives, Village };
  StoryScreen(const fl::primitives::ObjectiveSystem& objectives,
              const fl::primitives::PartyData& party, fl::presentation::StoryIntents intents,
              fl::presentation::StoryOutcomes outcomes, fl::presentation::PartyIntents party_intents,
              Start start);
  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

private:
  enum class Mode { Objectives, Village, Pub, Outfitter, Biomes, Floors, Recruitment, Dialogue };
  void open_dialogue(std::string_view id);
  std::size_t biome_count() const noexcept;
  std::string_view selected_biome_id() const noexcept;
  const fl::primitives::ObjectiveSystem* objectives_;
  const fl::primitives::PartyData* party_;
  fl::presentation::StoryIntents intents_;
  fl::presentation::PartyIntents party_intents_;
  Mode mode_;
  std::string dialogue_id_;
  std::string node_id_;
  std::size_t selection_{0};
  std::size_t biome_selection_{0};
  fl::events::StoryBus::Subscription<fl::events::DialogueResolved> dialogue_outcome_;
};

} // namespace fl::widgets
