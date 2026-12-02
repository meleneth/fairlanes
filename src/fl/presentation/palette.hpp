#pragma once
#include <array>
#include <cstddef>
#include "fl/presentation/rgb_color.hpp"

namespace fl::presentation {
inline constexpr std::array palette{
      RgbColor{16, 18, 28},    RgbColor{44, 30, 49},    RgbColor{107, 38, 67},
      RgbColor{172, 40, 71},   RgbColor{236, 39, 63},   RgbColor{148, 73, 58},
      RgbColor{222, 93, 58},   RgbColor{233, 133, 55},  RgbColor{243, 168, 51},
      RgbColor{77, 53, 51},    RgbColor{110, 76, 48},   RgbColor{162, 109, 63},
      RgbColor{206, 146, 72},  RgbColor{218, 177, 99},  RgbColor{232, 210, 130},
      RgbColor{247, 243, 183}, RgbColor{30, 64, 68},    RgbColor{0, 101, 84},
      RgbColor{38, 133, 76},   RgbColor{90, 181, 82},   RgbColor{157, 230, 78},
      RgbColor{0, 139, 139},   RgbColor{98, 164, 119},  RgbColor{166, 203, 150},
      RgbColor{211, 238, 211}, RgbColor{62, 59, 101},   RgbColor{56, 89, 179},
      RgbColor{51, 136, 222},  RgbColor{54, 197, 244},  RgbColor{109, 234, 214},
      RgbColor{94, 91, 140},   RgbColor{140, 120, 165}, RgbColor{176, 167, 184},
      RgbColor{222, 206, 237}, RgbColor{154, 77, 118},  RgbColor{200, 120, 175},
      RgbColor{204, 153, 255}, RgbColor{250, 110, 121}, RgbColor{255, 162, 172},
      RgbColor{255, 209, 213}, RgbColor{246, 232, 224}, RgbColor{255, 255, 255},
};
[[nodiscard]] constexpr RgbColor color_at(std::size_t index) {
  return palette.at(index);
}
} // namespace fl::presentation
