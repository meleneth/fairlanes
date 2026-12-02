#include "fl/ecs/systems/loot_drop.hpp"


#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/generated/gear_content.hpp"
#include "fl/economy/material.hpp"
#include "fl/generated/production_content.hpp"
#include "fl/loot/global_loot_table.hpp"
#include "fl/loot/unique_items.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/presentation/equipment_description.hpp"
#include "fl/presentation/combat_log.hpp"

namespace fl::ecs::systems {
namespace {
bool grant_builder(fl::context::PartyCtx& ctx, const fl::loot::EquipmentBuilder& builder) {
  auto& party = ctx.party_data();
  if (fl::loot::inventory_has_unique_item(ctx.reg(), party.items(), builder.unique_id))
    return false;
  const auto item = builder.create(ctx.reg());
  const auto& equipment = ctx.reg().get<fl::ecs::components::Equipment>(item);
  ctx.log().append_markup("[ok](Loot found: )" + fl::presentation::equipment_log_markup(equipment));
  using namespace fl::ecs::components;
  const LootCelebration celebration{decal_time(ctx.reg()),std::string(equipment.name()),
    equipment.tier(),equipment.is_unique()};
  party.add_item(item);
  auto& recent=ctx.reg().get_or_emplace<LootCelebrations>(ctx.self()).entries;
  std::erase_if(recent,[&](const auto& entry) { return entry.progress(celebration.started)>=1.0F; });
  if(recent.size()>=LootCelebrations::capacity) recent.erase(recent.begin());
  recent.push_back(celebration);
  return true;
}
} // namespace

fl::events::ScopedPartyListener LootDropSystem::bind_listener(fl::context::PartyCtx& party_ctx) {
  return fl::events::ScopedPartyListener{party_ctx.bus(),
                                         std::in_place_type<fl::events::LootDropRequested>,
                                         [&party_ctx](const fl::events::LootDropRequested& ev) {
                                           if (ev.party != party_ctx.self()) {
                                             return;
                                           }

                                           LootDropSystem::commit(party_ctx, ev.source);
                                         }};
}

void LootDropSystem::commit(fl::context::PartyCtx& party_ctx, entt::entity source) {
  if (source == entt::null || !party_ctx.reg().valid(source)) {
    return;
  }

  if (const auto* material = fl::economy::generated_content::combat_material_for_biome(
          party_ctx.party_data().encounter_biome())) {
    party_ctx.account_data().economy().add_material(material->id, material->combat_drop_quantity);
    party_ctx.bus().emit(fl::events::PartyEvent{
        fl::events::MaterialGathered{entt::null, material->id, material->combat_drop_quantity, 0}});
  }

  auto builder = fl::loot::global_loot_table().roll(party_ctx, "loot.global",
                                                    party_ctx.party_data().encounter_biome());
  if (!builder) {
    return;
  }

  (void)grant_builder(party_ctx, *builder);
}

bool LootDropSystem::grant_unique(fl::context::PartyCtx& ctx,
                                  fl::loot::generated_content::GearId item) {
  return grant_builder(ctx, fl::loot::generated_content::definition(item).item);
}

} // namespace fl::ecs::systems
