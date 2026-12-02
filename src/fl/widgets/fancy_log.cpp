#include <algorithm>
#include <array>
#include <cstddef>
#include <entt/entity/handle.hpp>
#include <utility>

#include "fancy_log.hpp"
#include "fl/presentation/log_markup.hpp"
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/lospec500.hpp"
#include "fmt/format.h"

namespace fl::widgets {
using namespace ftxui;

FancyLog::FancyLog() : FancyLog(Options{}) {}

std::string FancyLog::name_tag_for(entt::handle target) {
  return model_->name_tag_for(target);
}

FancyLog::FancyLog(Options opt)
    : owned_model_(std::make_unique<fl::presentation::CombatLog>(opt.max_entries)),
      model_(owned_model_.get()), opts(opt) {
  initialize_styles();
}

FancyLog::FancyLog(fl::presentation::CombatLog& model)
    : model_(&model), opts{} {
  initialize_styles();
}

void FancyLog::initialize_styles() {
  style_map = {{"player_name", fl::lospec500::at(22)},
               {"cloth_player_name", fl::lospec500::at(29)},
               {"leather_player_name", fl::lospec500::at(15)},
               {"plate_player_name", fl::lospec500::at(36)},
               {"enemy_name", fl::lospec500::at(34)},
               {"xp", fl::lospec500::at(29)},
               {"level", fl::lospec500::at(15)},
               {"error", fl::lospec500::at(4)},
               {"warn", fl::lospec500::at(6)},
               {"ability", fl::lospec500::at(21)},
               {"ok", fl::lospec500::at(19)},
               {"orange", fl::lospec500::at(8)},
               {"green", fl::lospec500::at(21)},
               {"blue", fl::lospec500::at(29)},
               {"yellow", fl::lospec500::at(15)},
               {"red", fl::lospec500::at(37)},
               {"bravo", fl::lospec500::at(29)},
               {"hint", dim},
               {"black", fl::lospec500::at(0)}};
  for (std::size_t i = 0; i < fl::lospec500::raw_colors().size(); ++i) {
    style_map.emplace("palette_" + std::to_string(i), fl::lospec500::at(i));
  }
}

// ---- append ---------------------------------------------------------------

void FancyLog::append_markup(std::string_view utf8_line) {
  model_->append_markup(utf8_line);
  sync_cursor();
}

void FancyLog::append_plain(std::string_view utf8) {
  model_->append_plain(utf8);
  sync_cursor();
}

// ---- styles ---------------------------------------------------------------

void FancyLog::style(std::string tag, Decorator deco) {
  style_map[std::move(tag)] = deco;
}

void FancyLog::styles(StyleMap map) {
  style_map = std::move(map);
}

void FancyLog::clear_styles() {
  style_map.clear();
}

// ---- housekeeping ---------------------------------------------------------

void FancyLog::clear() {
  model_->clear();
}

// ---- sizing / scrolling ---------------------------------------------------

void FancyLog::set_max_rows(int rows) {
  opts.max_rows = std::max(0, rows);
}

int FancyLog::max_rows() const {
  return opts.max_rows;
}

void FancyLog::set_max_entries(size_t n) {
  model_->set_max_entries(n);
}

size_t FancyLog::max_entries() const {
  return model_->max_entries();
}

void FancyLog::set_autoscroll(bool v) {
  opts.autoscroll = v;
}

bool FancyLog::autoscroll() const {
  return opts.autoscroll;
}

size_t FancyLog::size() const {
  return model_->size();
}

bool FancyLog::empty() const {
  return model_->empty();
}

// ---- ComponentBase --------------------------------------------------------

ftxui::Element FancyLog::Render() {
  cursor_ = std::clamp(cursor_, 0, std::max(0, static_cast<int>(model_->size()) - 1));

  if (opts.autoscroll) sync_cursor();
  Elements lines;
  lines.reserve(model_->size());
  for (const auto& entry : model_->entries()) {
    lines.push_back(entry.markup ? parse_markup(entry.text) : text(entry.text));
  }
  if (!lines.empty()) {
    lines[static_cast<std::size_t>(cursor_)] =
        lines[static_cast<std::size_t>(cursor_)] | focusPosition(0, cursor_);
    if (focused_) {
      lines[static_cast<std::size_t>(cursor_)] =
          lines[static_cast<std::size_t>(cursor_)] | inverted;
    }
  }

  Element content = vbox(std::move(lines));

  if (opts.autoscroll) {
    content = content | focusPositionRelative(0.0f, 1.0f);
  }

  content = content | yframe | vscroll_indicator;

  return content | flex;
}

bool FancyLog::OnEvent(ftxui::Event event) {
  if (model_->empty()) {
    cursor_ = 0;
    return false;
  }

  const int max_cursor = static_cast<int>(model_->size()) - 1;

  if (event == ftxui::Event::ArrowDown || event == ftxui::Event::Character("j")) {
    opts.autoscroll = false;
    cursor_ = std::min(cursor_ + 1, max_cursor);
    return true;
  }

  if (event == ftxui::Event::ArrowUp || event == ftxui::Event::Character("k")) {
    opts.autoscroll = false;
    cursor_ = std::max(cursor_ - 1, 0);
    return true;
  }

  if (event == ftxui::Event::PageDown) {
    opts.autoscroll = false;
    cursor_ = std::min(cursor_ + 8, max_cursor);
    return true;
  }

  if (event == ftxui::Event::PageUp) {
    opts.autoscroll = false;
    cursor_ = std::max(cursor_ - 8, 0);
    return true;
  }

  if (event == ftxui::Event::End) {
    opts.autoscroll = true;
    cursor_ = max_cursor;
    return true;
  }

  if (event == ftxui::Event::Home) {
    opts.autoscroll = false;
    cursor_ = 0;
    return true;
  }

  return false;
}

void FancyLog::set_focused(bool focused) noexcept {
  focused_ = focused;
}

// ---- internals ------------------------------------------------------------

Element FancyLog::parse_markup(std::string_view s) const {
  Elements parts;
  for (const auto& span : fl::presentation::parse_log_markup(s)) {
    auto element = text(span.text);
    if (auto it = style_map.find(span.tag); it != style_map.end()) {
      element = element | it->second;
    }
    parts.push_back(std::move(element));
  }
  if (parts.empty()) return text("");
  if (parts.size() == 1) return std::move(parts.front());
  return hbox(std::move(parts));
}

void FancyLog::sync_cursor() {
  if (opts.autoscroll) cursor_ = std::max(0, static_cast<int>(model_->size()) - 1);
}

} // namespace fl::widgets
