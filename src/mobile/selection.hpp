#pragma once
#include <optional>
#include <boost/sml.hpp>
namespace fl::mobile {
namespace selection {
template<class T> struct Choose { T value; };
struct Clear {};
struct Unselected {};
struct Selected {};
template<class T> struct Table {
  auto operator()() const {
    using namespace boost::sml;
    const auto choose=[](const Choose<T>& e,std::optional<T>& value){value=e.value;};
    const auto clear=[](std::optional<T>& value){value.reset();};
    return make_transition_table(
      *state<Unselected> + event<Choose<T>> / choose = state<Selected>,
      state<Selected> + event<Choose<T>> / choose,
      state<Selected> + event<Clear> / clear = state<Unselected>
    );
  }
};
}
template<class T> class Selection {
public:
  Selection():machine_{value_}{}
  Selection(const Selection&)=delete;
  Selection& operator=(const Selection&)=delete;
  void choose(T value){machine_.process_event(selection::Choose<T>{value});}
  void clear(){machine_.process_event(selection::Clear{});}
  [[nodiscard]] const std::optional<T>& value() const noexcept{return value_;}
  template<class Predicate> void validate(Predicate valid){if(value_&&!valid(*value_))clear();}
private:
  std::optional<T> value_;
  boost::sml::sm<selection::Table<T>> machine_;
};
}
