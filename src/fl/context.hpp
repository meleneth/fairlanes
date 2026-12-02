#pragma once

#include <concepts>
#include <entt/entity/entity.hpp>
#include <entt/entity/fwd.hpp>

#include "fl/events/party_bus.hpp"
#include "fl/fwd.hpp" // if this already forward-declares some of these
#include "fl/primitives/damage.hpp"

namespace fl::primitives {
class RandomHub;
struct AccountData;
struct PartyData;
struct EncounterData;
} // namespace fl::primitives

namespace fl::presentation {
class CombatLog;
}

namespace fl::context {
struct EncounterCtx;

struct EntityCtx {
public:
  EntityCtx(entt::registry& reg, fl::primitives::RandomHub& rng, fl::presentation::CombatLog& log,
            entt::entity self);

  EntityCtx(const EntityCtx&) = default;
  EntityCtx& operator=(const EntityCtx& rhs);

  entt::registry& reg() const {
    //  FL_ASSERT(reg_);
    return *reg_;
  }
  fl::primitives::RandomHub& rng() const {
    // FL_ASSERT(rng_);
    return *rng_;
  }
  fl::presentation::CombatLog& log() const {
    // FL_ASSERT(log_);
    return *log_;
  }
  entt::entity self() const {
    return self_;
  }

  EntityCtx entity_context(entt::entity ent) const;
  [[nodiscard]] PartyCtx expect_party_ctx() const;

private:
  entt::registry* reg_{};
  fl::primitives::RandomHub* rng_{};
  fl::presentation::CombatLog* log_{};
  entt::entity self_{entt::null};
};

struct BuildCtx {
public:
  BuildCtx(entt::registry& reg, fl::primitives::RandomHub& rng, fl::presentation::CombatLog& log)
      : reg_{&reg}, rng_{&rng}, log_{&log} {}

  BuildCtx() = delete;

  entt::registry& reg() const {
    return *reg_;
  }

  fl::primitives::RandomHub& rng() const {
    return *rng_;
  }

  fl::presentation::CombatLog& log() const {
    return *log_;
  }

  EntityCtx entity_context(entt::entity ent) const;

private:
  entt::registry* reg_{};
  fl::primitives::RandomHub* rng_{};
  fl::presentation::CombatLog* log_{};
};

struct PartyCtx {
public:
  PartyCtx(entt::registry& reg, fl::primitives::RandomHub& rng, fl::primitives::AccountData& acc,
           fl::primitives::PartyData& party);

  PartyCtx(const PartyCtx&) = default;
  PartyCtx& operator=(const PartyCtx&) = default;

  entt::registry& reg() const {
    // FL_ASSERT(reg_);
    return *reg_;
  }
  fl::primitives::RandomHub& rng() const {
    // FL_ASSERT(rng_);
    return *rng_;
  }
  fl::primitives::AccountData& account_data() const {
    // FL_ASSERT(account_data_);
    return *account_data_;
  }
  fl::primitives::PartyData& party_data() const {
    // FL_ASSERT(party_data_);
    return *party_data_;
  }
  fl::presentation::CombatLog& log() const {
    // FL_ASSERT(log_);
    return *log_;
  }
  fl::events::PartyBus& bus() const {
    //  FL_ASSERT(bus_);
    return *bus_;
  }

  EncounterCtx& encounter_context() const;
  operator EncounterCtx&() const {
    return encounter_context();
  }

  entt::entity self() const;
  EntityCtx entity_context(entt::entity ent) const;
  BuildCtx build_context() const;

private:
  entt::registry* reg_{};
  fl::primitives::RandomHub* rng_{};
  fl::primitives::AccountData* account_data_{};
  fl::primitives::PartyData* party_data_{};
  fl::presentation::CombatLog* log_{};
  fl::events::PartyBus* bus_{};
};

// Owned by EncounterData; borrowed only while that encounter lives. Its log,
// bus and field-effect owner are encounter scoped, not necessarily party scoped.
struct EncounterCtx {
  EncounterCtx(entt::registry& reg, fl::primitives::RandomHub& rng, fl::presentation::CombatLog& log,
               fl::events::PartyBus& bus, entt::entity owner,
               fl::primitives::EncounterData& encounter)
      : reg_(&reg), rng_(&rng), log_(&log), bus_(&bus), owner_(owner), encounter_(&encounter) {}
  entt::registry& reg() const {
    return *reg_;
  }
  fl::primitives::RandomHub& rng() const {
    return *rng_;
  }
  fl::presentation::CombatLog& log() const {
    return *log_;
  }
  fl::events::PartyBus& bus() const {
    return *bus_;
  }
  entt::entity self() const {
    return owner_;
  }
  fl::primitives::EncounterData& encounter() const {
    return *encounter_;
  }
  EntityCtx entity_context(entt::entity entity) const {
    return {reg(), rng(), log(), entity};
  }
  BuildCtx build_context() const {
    return {reg(), rng(), log()};
  }

private:
  entt::registry* reg_;
  fl::primitives::RandomHub* rng_;
  fl::presentation::CombatLog* log_;
  fl::events::PartyBus* bus_;
  entt::entity owner_;
  fl::primitives::EncounterData* encounter_;
};

// Borrows the registry and account for the lifetime of the owning session.
struct AccountReadCtx {
  AccountReadCtx(const entt::registry& reg, const fl::primitives::AccountData& account)
      : reg_(&reg), account_(&account) {}

  const entt::registry& reg() const noexcept { return *reg_; }
  const fl::primitives::AccountData& account_data() const noexcept { return *account_; }

private:
  const entt::registry* reg_;
  const fl::primitives::AccountData* account_;
};

struct AccountCtx {
public:
  entt::registry& reg() const {
    // FL_ASSERT(reg_);
    return *reg_;
  }
  fl::primitives::RandomHub& rng() const {
    // FL_ASSERT(rng_);
    return *rng_;
  }
  fl::primitives::AccountData& account_data() const {
    // FL_ASSERT(account_);
    return *account_data_;
  }
  fl::presentation::CombatLog& log() const;

  entt::entity self() const;

  PartyCtx party_context(std::size_t idx) const;
  PartyCtx party_context(fl::primitives::PartyData& data) const;
  EntityCtx entity_context(entt::entity ent) const;
  AccountCtx(entt::registry& reg, fl::primitives::RandomHub& rng,
             fl::primitives::AccountData& account)
      : reg_{&reg}, rng_{&rng}, account_data_{&account} {}

private:
  entt::registry* reg_{};
  fl::primitives::RandomHub* rng_{};
  fl::primitives::AccountData* account_data_{};
};

struct AttackCtx {
public:
  AttackCtx(entt::registry& reg, fl::primitives::RandomHub& rng, fl::presentation::CombatLog& log,
            entt::entity attacker, entt::entity defender);

  entt::registry& reg() const {
    // FL_ASSERT(reg_);
    return *reg_;
  }

  fl::primitives::RandomHub& rng() const {
    // FL_ASSERT(rng_);
    return *rng_;
  }

  fl::presentation::CombatLog& log() const {
    // FL_ASSERT(log_);
    return *log_;
  }

  entt::entity attacker() const {
    // FL_ASSERT(attacker_ != entt::null);
    return attacker_;
  }

  entt::entity defender() const {
    // FL_ASSERT(defender_ != entt::null);
    return defender_;
  }

  fl::primitives::Damage& damage() {
    return damage_;
  }

  const fl::primitives::Damage& damage() const {
    return damage_;
  }

  void set_hit_kind(fl::primitives::HitKind kind) noexcept {
    hit_kind_ = kind;
  }
  fl::primitives::HitKind hit_kind() const noexcept {
    return hit_kind_;
  }

  fl::context::EntityCtx entity_context(entt::entity e) const;
  static AttackCtx make_attack(EncounterCtx& ctx, entt::entity attacker, entt::entity defender);
  static AttackCtx make_attack(PartyCtx& ctx, entt::entity attacker, entt::entity defender);

private:
  entt::registry* reg_{};
  fl::primitives::RandomHub* rng_{};
  fl::presentation::CombatLog* log_{};
  entt::entity attacker_{entt::null};
  entt::entity defender_{entt::null};
  fl::primitives::Damage damage_;
  fl::primitives::HitKind hit_kind_{fl::primitives::HitKind::Scripted};
};

template <typename C>
concept WorldCoreCtx = requires(C c) {
  { c.reg() } -> std::same_as<entt::registry&>;
  { c.log() } -> std::same_as<fl::presentation::CombatLog&>;
  { c.rng() } -> std::same_as<fl::primitives::RandomHub&>;
};

} // namespace fl::context
