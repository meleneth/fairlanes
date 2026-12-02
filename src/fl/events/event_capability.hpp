#pragma once

#include <concepts>
#include <utility>

namespace fl::events {

template <class Bus, class... Allowed>
class EventPublisher {
public:
  EventPublisher() = default;
  explicit EventPublisher(Bus& bus) : bus_(&bus) {}

  template <class Event>
    requires (std::same_as<Event, Allowed> || ...)
  void publish(Event event) const {
    if (bus_) bus_->emit(typename Bus::Variant{std::move(event)});
  }

private:
  Bus* bus_{};
};

template <class Bus, class... Allowed>
class EventObserver {
public:
  EventObserver() = default;
  explicit EventObserver(Bus& bus) : bus_(&bus) {}

  template <class Event, class Listener>
    requires (std::same_as<Event, Allowed> || ...)
  auto subscribe(Listener&& listener) const -> typename Bus::template Subscription<Event> {
    if (!bus_) return {};
    return bus_->template subscribe<Event>(std::forward<Listener>(listener));
  }

private:
  Bus* bus_{};
};

} // namespace fl::events
