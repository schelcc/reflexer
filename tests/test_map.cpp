#include "reflexer/pair.hpp"
#include <catch2/catch_test_macros.hpp>

#include <reflexer/map.hpp>

#include <cstddef>
#include <string>

TEST_CASE("Basic map functionality for string", "[map]") {
  Reflexer::Map<std::string, std::string, std::hash<std::string>> map;

  REQUIRE(map.empty());
  map.insert("a", "A");
  REQUIRE_FALSE(map.empty());
  REQUIRE(map.size() == 1);
  REQUIRE(map.contains("a"));
  REQUIRE_FALSE(map.contains("b"));
  REQUIRE_FALSE(map.remove("b"));
  REQUIRE((*map.begin()).first == "a");
  REQUIRE((*map.begin()).second == "A");
  REQUIRE(map.remove("a"));
  REQUIRE(map.empty());
}
