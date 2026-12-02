#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace fl::mobile {
// Each registered component type has its own named instance store.
// Heap ownership keeps self-referential state machines at stable addresses.
template<class... Components>
class ComponentRegistry {
  template<class Component>
  using Store = std::map<std::string, std::unique_ptr<Component>, std::less<>>;
  std::tuple<Store<Components>...> stores_;
public:
  template<class Component, class... Args>
  Component& emplace(std::string_view id, Args&&... args) {
    if (id.empty()) throw std::invalid_argument("empty component identity");
    auto& store = std::get<Store<Component>>(stores_);
    if (store.contains(id)) throw std::logic_error("duplicate component identity");
    auto instance = std::make_unique<Component>(std::forward<Args>(args)...);
    auto& result = *instance;
    store.emplace(std::string{id}, std::move(instance));
    return result;
  }

  template<class Component>
  Component* find(std::string_view id) {
    auto& store = std::get<Store<Component>>(stores_);
    const auto it = store.find(id);
    return it == store.end() ? nullptr : it->second.get();
  }

  template<class Component>
  const Component* find(std::string_view id) const {
    const auto& store = std::get<Store<Component>>(stores_);
    const auto it = store.find(id);
    return it == store.end() ? nullptr : it->second.get();
  }
};
}
