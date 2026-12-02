#pragma once

#include <cstdint>
#include <memory>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include <nlohmann/json_fwd.hpp>

#include "fl/primitives/tower_balance.hpp"
#include "fl/context.hpp"

namespace fl::primitives { class WorldClock; }

namespace fl::regression {

inline constexpr std::string_view kSmokeFixture = "woodland_mouse_duel";
inline constexpr std::string_view kArmorFixture = "woodland_armor_duel";

struct Options {
  std::string fixture{std::string{kSmokeFixture}};
  std::uint64_t seed{42};
  std::uint64_t beat_cap{1200};
  int hero_armor{0};
  std::string variant{};
  fl::primitives::TowerBalance tower_balance{};
};

// Borrowed fixture authority; the owner must outlive the session.
struct RegressionCtx {
  fl::context::AccountCtx account;
  fl::primitives::WorldClock& clock;
  std::function<void()> advance;
  std::function<void()> start;
};

std::uint8_t party_size_for(std::string_view fixture);

class Session {
public:
  Session(Options options, RegressionCtx context);
  ~Session();
  Session(const Session&) = delete;
  Session& operator=(const Session&) = delete;

  void advance_beat();
  // Call after the simulation has dispatched a beat.
  void observe_beat();
  [[nodiscard]] bool finished() const;
  [[nodiscard]] std::string_view outcome() const;
  [[nodiscard]] std::uint64_t beats() const;
  [[nodiscard]] std::int64_t uwu() const;
  [[nodiscard]] const nlohmann::json& recording() const;
  [[nodiscard]] const nlohmann::json& summary() const;
  void write(const std::string& path) const;
  void write_summary(const std::string& path) const;
  [[nodiscard]] std::optional<std::string> first_divergence(const nlohmann::json& expected) const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

nlohmann::json read_recording(const std::string& path);
Options options_from_recording(const nlohmann::json& recording);

} // namespace fl::regression
