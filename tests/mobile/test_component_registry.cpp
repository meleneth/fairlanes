#include <catch2/catch_test_macros.hpp>
#include "mobile/component_registry.hpp"
#include "mobile/pointer_capture.hpp"
#include "mobile/pagination.hpp"

using namespace fl::mobile;

namespace {
struct ImmovableState {
  explicit ImmovableState(int value) : counter{value} {}
  ImmovableState(const ImmovableState&) = delete;
  ImmovableState& operator=(const ImmovableState&) = delete;
  int counter;
};
}

TEST_CASE("Named mobile components own independent stable state") {
  ComponentRegistry<ImmovableState, PointerCapture> registry;
  auto& alpha = registry.emplace<ImmovableState>("alpha_log", 3);
  auto& bravo = registry.emplace<ImmovableState>("bravo_log", 8);
  alpha.counter += 2;
  CHECK(bravo.counter == 8);
  CHECK(registry.find<ImmovableState>("alpha_log") == &alpha);
  CHECK(registry.find<ImmovableState>("bravo_log") == &bravo);
  CHECK(registry.find<ImmovableState>("unknown") == nullptr);
  CHECK_THROWS_AS(registry.emplace<ImmovableState>("alpha_log", 9), std::logic_error);
  CHECK_THROWS_AS(registry.emplace<ImmovableState>("", 0), std::invalid_argument);
  CHECK(alpha.counter == 5);
  registry.emplace<PointerCapture>("alpha_log");
  CHECK(registry.find<ImmovableState>("alpha_log") == &alpha);
  const auto& read_only = registry;
  CHECK(read_only.find<ImmovableState>("alpha_log") == &alpha);
}

TEST_CASE("Repeated mobile instances isolate SML pagination and pointer ownership") {
  ComponentRegistry<Pagination, PointerCapture> registry;
  auto& alpha = registry.emplace<Pagination>("alpha_pages");
  auto& bravo = registry.emplace<Pagination>("bravo_pages");
  alpha.refresh(12, 4);
  bravo.refresh(12, 4);
  alpha.next();
  CHECK(alpha.first() == 4);
  CHECK(bravo.first() == 0);

  auto& left = registry.emplace<PointerCapture>("alpha_log");
  auto& right = registry.emplace<PointerCapture>("bravo_log");
  const PointerId pointer{PointerDevice::Touch, 1, 2};
  REQUIRE(left.begin(pointer));
  CHECK_FALSE(right.active());
  left.cancel();
  CHECK_FALSE(left.active());
  CHECK(alpha.first() == 4);
}
