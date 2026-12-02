#include <catch2/catch_test_macros.hpp>
#include "mobile/pagination.hpp"
#include "mobile/selection.hpp"
using namespace fl::mobile;
TEST_CASE("Pagination rejects movement outside the collection") {
  Pagination pages;
  REQUIRE_FALSE(pages.next());
  pages.refresh(15, 7);
  REQUIRE(pages.visible()==7);
  REQUIRE_FALSE(pages.previous());
  REQUIRE(pages.next());
  REQUIRE(pages.next());
  REQUIRE(pages.visible()==1);
  REQUIRE_FALSE(pages.next());
  pages.refresh(2, 7);
  REQUIRE(pages.page()==0);
  REQUIRE(pages.visible()==2);
  REQUIRE_FALSE(pages.previous());
  pages.reset();
  REQUIRE(pages.visible()==0);
}
TEST_CASE("Selection uses stable identity and clears invalidated entries") {
  Selection<int> selected;
  REQUIRE_FALSE(selected.value());
  selected.choose(42);
  REQUIRE(selected.value()==42);
  selected.validate([](int id){return id==42;});
  REQUIRE(selected.value()==42);
  selected.choose(7);
  selected.validate([](int id){return id==42;});
  REQUIRE_FALSE(selected.value());
}
