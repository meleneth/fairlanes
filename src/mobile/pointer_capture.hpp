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
enum class PressLength { Short, Long };

class TimedPress {
public:
  bool begin(PointerId id, std::uint64_t timestamp) {
    if (!capture_.begin(id)) return false;
    start_ = timestamp;
    return true;
  }
  [[nodiscard]] bool active() const { return capture_.active(); }
  std::optional<PressLength> release(PointerId id, std::uint64_t timestamp) {
    if (!capture_.release(id)) return std::nullopt;
    return timestamp - start_ >= 500 ? PressLength::Long : PressLength::Short;
  }
  void cancel() { capture_.cancel(); }
  void cancel(PointerId id) { capture_.release(id); }

private:
  PointerCapture capture_;
  std::uint64_t start_{};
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
