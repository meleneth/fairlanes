// fl/ecs/components/is_account.hpp
#pragma once
#include <entt/entity/entity.hpp>

#include "fl/primitives/account_data.hpp"

namespace fl::presentation {
class CombatLog;
}

namespace fl::ecs::components {

struct IsAccount {
  IsAccount(IsAccount&&) noexcept = default;
  IsAccount& operator=(IsAccount&&) noexcept = default;
  IsAccount(const IsAccount&) = delete;
  IsAccount& operator=(const IsAccount&) = delete;

  explicit IsAccount(entt::entity self, fl::presentation::CombatLog& log,
                     fl::primitives::AccountData& account_data)
      : self_(self), log_(&log), account_data_(&account_data) {}

  entt::entity self() const {
    return self_;
  }

  fl::presentation::CombatLog& log() { return *log_; }
  const fl::presentation::CombatLog& log() const {
    return *log_;
  }

  fl::primitives::AccountData& account_data() { return *account_data_; }
  const fl::primitives::AccountData& account_data() const {
    return *account_data_;
  }

private:
  entt::entity self_{entt::null};
  fl::presentation::CombatLog* log_{nullptr};
  fl::primitives::AccountData* account_data_{nullptr};
};

} // namespace fl::ecs::components
