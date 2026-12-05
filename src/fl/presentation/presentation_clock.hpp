#pragma once

#include <cstdint>
#include <functional>

namespace fl::presentation {
// A snapshot of the two time domains at a frame or occurrence boundary.
struct PresentationStamp {
  std::uint64_t beat{};
  double seconds{};
};

using PresentationClock = std::function<PresentationStamp()>;
}
