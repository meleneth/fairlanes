#pragma once
#include <cstdint>

namespace fl::mobile {
struct Color { std::uint8_t r, g, b; };
namespace theme {
inline constexpr Color text{240, 240, 230};
inline constexpr Color disabled{40, 44, 48};
inline constexpr Color selected{62, 104, 84};
inline constexpr Color button{40, 70, 85};
inline constexpr Color meter_track{55, 65, 67};
inline constexpr Color log_panel{23, 33, 42};
inline constexpr Color card{30, 43, 55};
inline constexpr Color hostile{173, 91, 78};
inline constexpr Color friendly{83, 155, 122};
inline constexpr Color health{112, 190, 117};
inline constexpr Color charge{100, 175, 230};
inline constexpr Color eligible{30, 64, 55};
inline constexpr Color icon{220, 230, 235};
inline constexpr Color background{17, 26, 34};
inline constexpr float glyph_width = 8;
inline constexpr float log_row_height = 14;
inline constexpr float preview_row_height = 12;
inline constexpr float screen_padding = 8;
inline constexpr float component_gap = 4;
inline constexpr float compact_gap = 2;
inline constexpr float button_text_x = 6;
inline constexpr float button_text_y = 8;
inline constexpr float combatant_height = 53;
inline constexpr float combatant_min_width = 48;
inline constexpr float heading_height = 16;
}
}
