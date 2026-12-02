#pragma once

#include <entt/entity/registry.hpp>
#include <string>
#include <utility>

#include "fl/context.hpp"
#include "fl/ecs/components/closet.hpp"
#include "fl/ecs/components/is_party.hpp"
#include "fl/ecs/fwd.hpp"

namespace fl::ecs::components {

struct PartyMember {
  PartyMember(PartyMember&&) noexcept = default;
  PartyMember& operator=(PartyMember&&) noexcept = default;
  PartyMember(const PartyMember&) = delete;
  PartyMember& operator=(const PartyMember&) = delete;

  PartyMember(fl::context::EntityCtx ctx, std::string /*name*/, entt::entity party,
              fl::primitives::MemberData& member_data);

  [[nodiscard]] entt::entity party_id() const noexcept { return party_; }

  [[nodiscard]] Closet& closet() {
    return ctx_.reg().get<Closet>(closet_);
  }

  [[nodiscard]] const Closet& closet() const {
    return ctx_.reg().get<Closet>(closet_);
  }

  [[nodiscard]] entt::entity closet_entity_id() const noexcept {
    return closet_;
  }

  [[nodiscard]] IsParty& party() {
    return ctx_.reg().get<IsParty>(party_);
  }

  [[nodiscard]] const IsParty& party() const {
    return ctx_.reg().get<IsParty>(party_);
  }

  [[nodiscard]] fl::primitives::MemberData& member_data() {
    return *member_data_;
  }

  [[nodiscard]] const fl::primitives::MemberData& member_data() const {
    return *member_data_;
  }

  [[nodiscard]] bool can_equip_skill(fl::skills::SkillKey skill) const;
  bool equip_known_skill(fl::skills::SkillKey skill) noexcept;
  void reassign(fl::context::EntityCtx ctx, entt::entity party) noexcept {
    ctx_ = std::move(ctx);
    party_ = party;
  }

private:
  fl::ecs::Entity party_;
  fl::context::EntityCtx ctx_;
  entt::entity closet_;
  fl::primitives::MemberData* member_data_;
};

template <typename PM = PartyMember, typename Fn>
inline void for_each_member(entt::registry& reg, entt::entity party_e, Fn&& fn) {
  auto view = reg.view<PM>();
  for (auto e : view) {
    if (view.get(e).party_id() == party_e) {
      fn(entt::handle{reg, e});
    }
  }
}

template <typename PM = PartyMember, typename Fn>
inline void for_each_member(entt::registry* reg, entt::entity party_e, Fn&& fn) {
  for_each_member<PM>(*reg, party_e, std::forward<Fn>(fn));
}

template <typename Ctx, typename PM = PartyMember, typename Fn>
inline void for_each_member(Ctx& ctx, entt::entity party_e, Fn&& fn) {
  for_each_member<PM>(*ctx.reg(), party_e, std::forward<Fn>(fn));
}

} // namespace fl::ecs::components
