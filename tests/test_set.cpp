#include "reflexer/pair.hpp"
#include <catch2/catch_test_macros.hpp>

#include <reflexer/map.hpp>
#include <reflexer/set.hpp>

#include <cstddef>
#include <string>

TEST_CASE("Set stores size_t values", "[set]") {
  Reflexer::Set<std::size_t> set;

  REQUIRE(set.empty());
  REQUIRE(set.insert(1));
  REQUIRE_FALSE(set.insert(1));
  REQUIRE(set.size() == 1);
  REQUIRE(set.contains(1));
  REQUIRE_FALSE(set.contains(2));
  REQUIRE(set.remove(1));
  REQUIRE(set.empty());
}
