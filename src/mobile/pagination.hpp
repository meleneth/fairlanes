#pragma once
#include <algorithm>
#include <cstddef>
#include <boost/sml.hpp>

namespace fl::mobile {
namespace paging {
namespace sml = boost::sml;
struct Empty {};
struct First {};
struct Later {};
struct Refresh { std::size_t count; std::size_t size; };
struct Next {};
struct Previous {};
struct Reset {};
struct Data {
  std::size_t page{}, count{}, size{1};
  [[nodiscard]] std::size_t last() const noexcept { return count ? (count-1)/size : 0; }
};
struct Table {
  auto operator()() const {
    using namespace sml;
    const auto empty = [](const Refresh& e) { return e.count == 0; };
    const auto first = [](const Refresh& e, const Data& d) {
      return e.count != 0 && (d.page == 0 || e.count <= std::max(std::size_t{1}, e.size));
    };
    const auto update = [](const Refresh& e, Data& d) {
      d.count=e.count; d.size=std::max(std::size_t{1},e.size);
      d.page=std::min(d.page,d.last());
    };
    const auto next = [](const Data& d) { return d.page < d.last(); };
    const auto increment = [](Data& d) { ++d.page; };
    const auto decrement = [](Data& d) { --d.page; };
    const auto second = [](const Data& d) { return d.page == 1; };
    const auto beyond = [](const Data& d) { return d.page > 1; };
    const auto reset = [](Data& d) { d.page=0; d.count=0; };
    return make_transition_table(
      *state<Empty> + event<Refresh>[empty] / update,
      state<Empty> + event<Refresh>[!empty] / update = state<First>,
      state<First> + event<Refresh>[empty] / update = state<Empty>,
      state<First> + event<Refresh>[!empty] / update,
      state<Later> + event<Refresh>[empty] / update = state<Empty>,
      state<Later> + event<Refresh>[first] / update = state<First>,
      state<Later> + event<Refresh>[!empty && !first] / update,
      state<First> + event<Next>[next] / increment = state<Later>,
      state<Later> + event<Next>[next] / increment,
      state<Later> + event<Previous>[second] / decrement = state<First>,
      state<Later> + event<Previous>[beyond] / decrement,
      state<Empty> + event<Reset> / reset,
      state<First> + event<Reset> / reset = state<Empty>,
      state<Later> + event<Reset> / reset = state<Empty>
    );
  }
};
}
class Pagination {
public:
  Pagination() : machine_{data_} {}
  Pagination(const Pagination&) = delete;
  Pagination& operator=(const Pagination&) = delete;
  void refresh(std::size_t count, std::size_t size) { machine_.process_event(paging::Refresh{count,size}); }
  void reset() { machine_.process_event(paging::Reset{}); }
  bool next() { return machine_.process_event(paging::Next{}); }
  bool previous() { return machine_.process_event(paging::Previous{}); }
  [[nodiscard]] std::size_t page() const noexcept { return data_.page; }
  [[nodiscard]] std::size_t first() const noexcept { return data_.page*data_.size; }
  [[nodiscard]] std::size_t visible() const noexcept { return std::min(data_.size,data_.count-first()); }
  [[nodiscard]] bool has_next() const noexcept { return data_.page<data_.last(); }
  [[nodiscard]] bool has_previous() const noexcept { return data_.page!=0; }
private:
  paging::Data data_;
  boost::sml::sm<paging::Table> machine_;
};
}
