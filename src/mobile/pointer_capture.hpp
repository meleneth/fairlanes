#pragma once
#include <cstdint>
#include <optional>

namespace fl::mobile {
enum class PointerDevice { Touch, Mouse };
struct PointerId {
  PointerDevice device;
  std::int64_t source;
  std::int64_t contact;
  bool operator==(const PointerId&) const = default;
};
class PointerCapture {
public:
  bool begin(PointerId id) {
    if (owner_) return false;
    owner_ = id;
    return true;
  }
  [[nodiscard]] bool active() const { return owner_.has_value(); }
  [[nodiscard]] bool owns(PointerId id) const { return owner_ == id; }
  bool release(PointerId id) {
    if (!owns(id)) return false;
    cancel();
    return true;
  }
  void cancel() { owner_.reset(); }
private:
  std::optional<PointerId> owner_;
};
class RowDrag {
public:
  explicit RowDrag(float row_height) : row_height_{row_height > 0 ? row_height : 1} {}
  bool begin(PointerId id) {
    if (!capture_.begin(id)) return false;
    remainder_ = 0;
    return true;
  }
  [[nodiscard]] bool active() const { return capture_.active(); }
  int move(PointerId id, float dy) {
    if (!capture_.owns(id)) return 0;
    remainder_ += dy;
    const int rows = static_cast<int>(remainder_ / row_height_);
    remainder_ -= static_cast<float>(rows) * row_height_;
    return rows;
  }
  void end(PointerId id) {
    if (capture_.release(id)) remainder_ = 0;
  }
  void cancel() {
    capture_.cancel();
    remainder_ = 0;
  }
private:
  PointerCapture capture_;
  float row_height_;
  float remainder_{};
};
}
