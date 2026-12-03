#include "story_screen.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

#include <ftxui/dom/elements.hpp>

#include "fl/generated/story_content.hpp"
#include "fl/lospec500.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/primitives/objective_system.hpp"
#include "fl/primitives/party_data.hpp"

namespace fl::widgets {

namespace {

constexpr std::array<std::string_view, 5> kOriginBiomeNames{
    "Origin Woodland", "Origin Plains", "Origin Murky Swamp", "Origin Caves", "Origin Desert"};

std::string_view origin_biome_name(std::string_view biome_id) {
  const auto found = std::ranges::find(fl::primitives::PartyData::kOriginBiomeIds, biome_id);
  if (found == fl::primitives::PartyData::kOriginBiomeIds.end()) return biome_id;
  return kOriginBiomeNames[static_cast<std::size_t>(
      std::distance(fl::primitives::PartyData::kOriginBiomeIds.begin(), found))];
}

} // namespace

StoryScreen::StoryScreen(const fl::primitives::ObjectiveSystem& objectives,
                         const fl::primitives::PartyData& party, fl::presentation::StoryIntents intents,
                         fl::presentation::StoryOutcomes outcomes,
                         fl::presentation::PartyIntents party_intents, Start start)
    : objectives_(&objectives), party_(&party), intents_(intents), party_intents_(party_intents),
      mode_(start == Start::Objectives ? Mode::Objectives : Mode::Village),
      dialogue_outcome_(outcomes.subscribe<fl::events::DialogueResolved>([this](const auto& result) {
        if (result.dialogue != dialogue_id_) return;
        if (result.open && (mode_ == Mode::Pub || mode_ == Mode::Village || mode_ == Mode::Dialogue)) {
          node_id_ = result.node;
          selection_ = 0;
          mode_ = Mode::Dialogue;
        } else if (!result.open && mode_ == Mode::Dialogue) {
          mode_ = Mode::Village;
          selection_ = 0;
        }
      })) {}

std::size_t StoryScreen::biome_count() const noexcept {
  return party_->unlocked_origin_biome_count();
}

std::string_view StoryScreen::selected_biome_id() const noexcept {
  return fl::primitives::PartyData::kOriginBiomeIds[biome_selection_];
}

void StoryScreen::open_dialogue(std::string_view id) {
  dialogue_id_ = id;
  intents_.publish(fl::events::DialogueOpenRequested{dialogue_id_});
}

bool StoryScreen::OnEvent(ftxui::Event event) {
  if (event == ftxui::Event::Escape || event == ftxui::Event::Character("q")) {
    if (mode_ == Mode::Dialogue)
      mode_ = dialogue_id_ == "angry_fellow" ? Mode::Pub : Mode::Village;
    else if (mode_ == Mode::Floors) {
      mode_ = Mode::Biomes;
      selection_ = biome_selection_;
    } else if (mode_ == Mode::Pub || mode_ == Mode::Outfitter || mode_ == Mode::Biomes ||
               mode_ == Mode::Recruitment)
      mode_ = Mode::Village;
    else
      return false;
    selection_ = mode_ == Mode::Biomes ? biome_selection_ : 0;
    return true;
  }
  if (mode_ == Mode::Objectives) return false;
  const auto* dialogue = fl::story::generated_content::find_dialogue(dialogue_id_);
  const auto* node = dialogue && mode_ == Mode::Dialogue
                         ? fl::story::generated_content::find_node(*dialogue, node_id_)
                         : nullptr;
  const std::size_t count =
      mode_ == Mode::Dialogue && node                                       ? node->choices.size()
      : mode_ == Mode::Village && objectives_->can_talk("second_volunteer") ? 5
      : mode_ == Mode::Village                                              ? 4
      : mode_ == Mode::Biomes                                               ? biome_count()
      : mode_ == Mode::Recruitment
          ? static_cast<std::size_t>(std::ranges::count_if(
                objectives_->recruitment_opportunities(),
                [](const auto& entry) {
                  return entry.state != fl::primitives::RecruitmentOpportunityState::Locked;
                }))
      : mode_ == Mode::Floors
          ? static_cast<std::size_t>(party_->latest_tower_floor(selected_biome_id()))
          : 1;
  if (event == ftxui::Event::ArrowDown || event == ftxui::Event::ArrowRight ||
      event == ftxui::Event::Character("j") || event == ftxui::Event::Character("l")) {
    if (count) selection_ = (selection_ + 1) % count;
    return true;
  }
  if (event == ftxui::Event::ArrowUp || event == ftxui::Event::ArrowLeft ||
      event == ftxui::Event::Character("k") || event == ftxui::Event::Character("h")) {
    if (count) selection_ = (selection_ + count - 1) % count;
    return true;
  }
  if (event != ftxui::Event::Return) return false;
  if (mode_ == Mode::Village) {
    if (selection_ == 0)
      mode_ = Mode::Pub;
    else if (selection_ == 1)
      mode_ = Mode::Outfitter;
    else if (selection_ == 2)
      mode_ = Mode::Biomes;
    else if (selection_ == 3)
      mode_ = Mode::Recruitment;
    else
      open_dialogue("second_volunteer");
  } else if (mode_ == Mode::Pub) {
    open_dialogue("angry_fellow");
  } else if (mode_ == Mode::Outfitter) {
    intents_.publish(fl::events::VillagePurchaseRequested{"village_guard_hide"});
  } else if (mode_ == Mode::Biomes) {
    biome_selection_ = selection_;
    const auto biome = selected_biome_id();
    selection_ = static_cast<std::size_t>(std::max(1, party_->latest_tower_floor(biome)) - 1);
    mode_ = Mode::Floors;
    return true;
  } else if (mode_ == Mode::Floors) {
    party_intents_.publish(fl::events::TowerSelectionRequested{
        std::string(selected_biome_id()), static_cast<int>(selection_) + 1});
    return true;
  } else if (mode_ == Mode::Recruitment) {
    std::vector<const fl::primitives::RecruitmentOpportunity*> visible;
    for (const auto& opportunity : objectives_->recruitment_opportunities())
      if (opportunity.state != fl::primitives::RecruitmentOpportunityState::Locked)
        visible.push_back(&opportunity);
    if (selection_ < visible.size() &&
        visible[selection_]->state == fl::primitives::RecruitmentOpportunityState::Available)
      intents_.publish(fl::events::RecruitmentClaimRequested{visible[selection_]->id});
  } else if (node && selection_ < node->choices.size()) {
    intents_.publish(fl::events::DialogueChoiceRequested{dialogue_id_, node_id_, selection_});
  } else if (node && node->choices.empty()) {
    mode_ = Mode::Village;
  }
  selection_ = 0;
  return true;
}

ftxui::Element StoryScreen::Render() {
  using namespace ftxui;
  std::vector<Element> lines;
  std::string title;
  if (mode_ == Mode::Objectives) {
    title = "Objectives";
    bool any = false;
    for (const auto& objective : fl::story::generated_content::kObjectives) {
      if (!objectives_->active(objective.id) && !objectives_->completed(objective.id)) continue;
      any = true;
      lines.push_back(
          text(std::string(objectives_->completed(objective.id) ? "[done] " : "[active] ") +
               std::string(objective.title)) |
          bold);
      lines.push_back(paragraph(std::string(objective.description)));
      lines.push_back(separator());
    }
    if (!any) lines.push_back(text("No objectives revealed yet."));
  } else if (mode_ == Mode::Village) {
    title = "Village";
    lines.push_back(paragraph("The first Visitor left the village in ruins. The pub survived."));
    lines.push_back(text(std::string(selection_ == 0 ? "> " : "  ") + "Visit the pub"));
    lines.push_back(
        text(std::string(selection_ == 1 ? "> " : "  ") + "Visit the outfitter's shop"));
    lines.push_back(text(std::string(selection_ == 2 ? "> " : "  ") + "Choose a biome expedition"));
    lines.push_back(
        text(std::string(selection_ == 3 ? "> " : "  ") + "Visit the recruitment board"));
    if (objectives_->can_talk("second_volunteer"))
      lines.push_back(text(std::string(selection_ == 4 ? "> " : "  ") + "Speak to the volunteer"));
  } else if (mode_ == Mode::Pub) {
    title = "Village Pub";
    lines.push_back(paragraph("An angry-looking fellow watches the door."));
    lines.push_back(text(objectives_->can_talk("angry_fellow")
                             ? "> Speak to the angry fellow"
                             : "He has already joined your party."));
  } else if (mode_ == Mode::Outfitter) {
    title = "Outfitter's Shop";
    lines.push_back(
        text("> Buy Village Guard Hide (10 Darrin-marks)" +
             std::string(objectives_->can_buy_village_guard_hide() ? "" : " [unavailable]")));
    lines.push_back(
        text("Purse: " + std::to_string(objectives_->darrin_marks()) + " Darrin-marks"));
  } else if (mode_ == Mode::Biomes) {
    title = "Choose a Biome";
    const auto add_biome = [&](std::size_t index, std::string_view name, std::string_view id) {
      lines.push_back(text(std::string(selection_ == index ? "> " : "  ") + std::string(name) +
                           "  Cleared " + std::to_string(party_->highest_tower_floor_cleared(id)) +
                           "  Next " + std::to_string(party_->latest_tower_floor(id))));
    };
    for (std::size_t index = 0; index < biome_count(); ++index)
      add_biome(index, kOriginBiomeNames[index], fl::primitives::PartyData::kOriginBiomeIds[index]);
  } else if (mode_ == Mode::Floors) {
    title = "Choose a Floor";
    const auto biome = selected_biome_id();
    const int latest = party_->latest_tower_floor(biome);
    lines.push_back(text(std::string(origin_biome_name(biome))) | bold);
    lines.push_back(text("Cleared through floor " +
                         std::to_string(party_->highest_tower_floor_cleared(biome))));
    lines.push_back(
        text("> Floor " + std::to_string(selection_ + 1) +
             (selection_ + 1 == static_cast<std::size_t>(latest) ? " [next target]" : "")));
    lines.push_back(text("Left/Right or Up/Down changes the floor") | dim);
  } else if (mode_ == Mode::Recruitment) {
    title = "Recruitment Board";
    std::size_t index = 0;
    for (const auto& opportunity : objectives_->recruitment_opportunities()) {
      if (opportunity.state == fl::primitives::RecruitmentOpportunityState::Locked) continue;
      const auto state = opportunity.state == fl::primitives::RecruitmentOpportunityState::Claimed
                             ? "claimed"
                             : "available";
      const auto source = opportunity.floor > 0
                              ? opportunity.biome_id + " floor " + std::to_string(opportunity.floor)
                              : "party 4 roster completion";
      lines.push_back(text(std::string(selection_ == index ? "> " : "  ") + "Party " +
                           std::to_string(opportunity.destination_party + 1) + " — " + source +
                           " [" + state + "]"));
      ++index;
    }
    if (index == 0) lines.push_back(text("No recruitment opportunities are available yet."));
  } else {
    const auto* dialogue = fl::story::generated_content::find_dialogue(dialogue_id_);
    const auto* node =
        dialogue ? fl::story::generated_content::find_node(*dialogue, node_id_) : nullptr;
    title = dialogue ? std::string(dialogue->npc) : "Dialogue";
    if (node) {
      lines.push_back(text(std::string(node->speaker)) | bold);
      lines.push_back(paragraph(std::string(node->text)));
      lines.push_back(separator());
      for (std::size_t i = 0; i < node->choices.size(); ++i)
        lines.push_back(
            text(std::string(i == selection_ ? "> " : "  ") + std::string(node->choices[i].label)));
      if (node->choices.empty()) lines.push_back(text("Enter to continue"));
    }
  }
  lines.push_back(separator());
  lines.push_back(text("Up/Down choose  Enter confirm  Esc back") | dim);
  return window(text(title) | bold, vbox(std::move(lines))) | bgcolor(fl::lospec500::color_at(0)) |
         color(fl::lospec500::color_at(32)) | flex;
}

} // namespace fl::widgets
