#include "fl/presentation/combat_visual_events.hpp"
#include "fmt/format.h"

#include "fl/context.hpp"
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/is_party.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/observing.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/ecs/systems/combat_status_system.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/events/party_bus.hpp"
#include "fl/loot/equipment_slot.hpp"
#include "fl/presentation/palette.hpp"
#include "fl/primitives/damage.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/presentation/combat_log.hpp"
#include "take_damage.hpp"

#include <chrono>
#include <limits>

namespace fl::ecs::systems {
int TakeDamage::commit(fl::context::AttackCtx& ctx) {
  return commit(ctx, fl::presentation::color_at(4));
}

int TakeDamage::commit(fl::context::AttackCtx& ctx, fl::presentation::RgbColor damage_number_color) {
  using fl::ecs::components::Stats;
  auto& defender_stats = ctx.reg().get<Stats>(ctx.defender());

  if (fl::ecs::systems::CombatStatusSystem::attack_misses(ctx)) {
    if (ctx.hit_kind() == fl::primitives::HitKind::Direct) {
      fl::presentation::record_combat_visual_event(ctx.reg(),
          fl::presentation::AttackMissed{ctx.defender()});
    }
    return 0;
  }

  const int incoming_total = ctx.damage().physical + ctx.damage().magical + ctx.damage().fire +
                             ctx.damage().ice + ctx.damage().lightning;
  const auto effective = effective_combat_stats(ctx.reg(), ctx.defender());
  // Channel resistance applies first to every landed damage packet; status
  // modifiers then run, followed by flat Armor for direct physical hits.
  auto adjusted = fl::primitives::apply_resistance(ctx.damage(), effective.resistances);
  fl::ecs::systems::CombatStatusSystem::apply_damage_modifiers(ctx, adjusted);
  // Flat Armor follows percentage status modifiers and affects only the
  // physical channel of direct hits. Scripted and periodic packets bypass it.
  if (ctx.hit_kind() == fl::primitives::HitKind::Direct && adjusted.physical > 0) {
    adjusted.physical = std::max(0, adjusted.physical - std::max(0, effective.armor));
  }
  int total =
      adjusted.physical + adjusted.magical + adjusted.fire + adjusted.ice + adjusted.lightning;
  if (incoming_total > 0) {
    total = std::max(1, total);
  }
  auto& attacker_stats = ctx.reg().get<Stats>(ctx.attacker());

  const int before = defender_stats.hp_;
  const bool was_alive = defender_stats.is_alive();
  defender_stats.hp_ = std::max(0, defender_stats.hp_ - total);

  if (defender_stats.hp_ < before) {
    fl::presentation::record_combat_visual_event(ctx.reg(),
        fl::presentation::CombatantDamaged{ctx.defender(), before - defender_stats.hp_});
  }
  if (total > 0) {
    fl::presentation::DecalConfig config;
    config.color = damage_number_color;
    config.hitpoints = total;
    fl::ecs::components::add_combatant_decal(
        ctx.reg(), ctx.defender(),
        fl::ecs::components::DecalEffect{
            seerin::uWu{std::numeric_limits<int64_t>::max()},
            fl::ecs::components::decal_time(ctx.reg()), std::chrono::seconds{1},
            fl::presentation::DecalAnimationKind::HitpointNumber, config, 2});
  }
  if (!defender_stats.is_alive() && was_alive) {
    ctx.reg().remove<fl::ecs::components::Observing>(ctx.defender());
    fl::presentation::record_combat_visual_event(ctx.reg(),
        fl::presentation::CombatantDied{ctx.defender()});
    auto party_member = ctx.reg().try_get<fl::ecs::components::PartyMember>(ctx.attacker());
    auto dead_party_member = ctx.reg().try_get<fl::ecs::components::PartyMember>(ctx.defender());

    ctx.log().append_markup(fmt::format("[name]({}) [error](killed) [name]({})!",
                                        attacker_stats.name_, defender_stats.name_));

    if (dead_party_member) {
      auto& dead_party_data = dead_party_member->party().party_data();
      if (dead_party_data.has_encounter()) {
        dead_party_data.encounter_data().clear_active_turn_for(ctx.defender());
        dead_party_data.encounter_data()
            .combatant_bus(ctx.defender())
            .emit(
                fl::events::CombatantEvent{fl::events::PlayerDied{ctx.defender(), ctx.attacker()}});
      }

      if (dead_party_data.all_members_dead()) {
        dead_party_data.party_bus().emit(fl::events::PartyEvent{fl::events::PartyWiped{}});
      }
    }

    if (party_member && !party_member->party().party_data().in_raid()) {
      auto& party_data = party_member->party().party_data();
      party_data.party_bus().emit(fl::events::PartyEvent{
          fl::events::LootDropRequested{ctx.defender(), party_member->party_id()}});
    }
  }
  // spdlog::info("{} hits {} for {} damage ({} HP left)",
  //            attacker.name(), name_, total, hp_);
  return total;
}

} // namespace fl::ecs::systems
