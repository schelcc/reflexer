#include "reflexer/hashing.hpp"
#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <functional>
#include <reflexer/map.hpp>
#include <reflexer/set.hpp>

#include <cstddef>
#include <cstdint>
#include <print>
#include <random>
#include <set>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace {

constexpr std::size_t INSERT_COUNT = 10000;

template <typename Container>
void print_stats(std::string_view name, Container const &container) {
  auto const &stats = container.stats();
  std::println("{}: collisions={}, max_probe_distance={}, "
               "avg_probe_distance={:.3f}, times_rehashed={}, probes={}",
               name, stats.collisions, stats.max_probe_distance,
               stats.avg_probe_distance(), stats.times_rehashed,
               stats.probe_count);
}

} // namespace

template <std::size_t I>
using LinearSet =
    Reflexer::Set<std::size_t, Reflexer::BasicHasher, Reflexer::LinearProbe<I>>;

using QuadSet =
    Reflexer::Set<std::size_t, Reflexer::BasicHasher, Reflexer::QuadraticProbe>;

// This test only logs statistics; it intentionally makes no
// assertions about their values. The seed is fixed so a run can be
// reproduced exactly.
TEST_CASE("Log hashing stats for random Set and Map inserts", "[hash-stats]") {
  // auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
  auto seed = 42;
  std::mt19937 rng(seed);
  std::uniform_int_distribution<std::size_t> dist;

  Reflexer::Set<std::size_t> set1;
  Reflexer::Set<std::size_t, std::hash<std::size_t>> set2;
  Reflexer::Map<std::size_t, std::size_t> map1;

  for (std::size_t i = 0; i < INSERT_COUNT; ++i) {
    std::size_t const value = dist(rng);
    set1.insert(value);
    set2.insert(value);
    map1.insert(value, value);
  }

  // std::println("seed={}", seed);
  // print_stats("Set, BasicHasher", set1);
  // print_stats("Set, std::hash", set2);
}

TEST_CASE("Comparing stats across probe types", "[hash-stats]") {
  // auto seed = 42;
  // std::mt19937 rng(seed);
  std::mt19937 rng;
  std::uniform_int_distribution<std::size_t> dist;

  LinearSet<1> lin_1;
  LinearSet<3> lin_3;
  LinearSet<5> lin_5;
  LinearSet<7> lin_7;
  QuadSet quad;

  for (std::size_t i = 0; i < INSERT_COUNT; ++i) {
    std::size_t const val = dist(rng);
    lin_1.insert(val);
    lin_3.insert(val);
    lin_5.insert(val);
    lin_7.insert(val);
    quad.insert(val);
  }

  print_stats("Linear, Step=1", lin_1);
  print_stats("Linear, Step=3", lin_3);
  print_stats("Linear, Step=5", lin_5);
  print_stats("Linear, Step=7", lin_7);
  print_stats("Quad", quad);
}

TEST_CASE("Quadratic probe covers the table before cycling", "[hash-stats]") {
  using Probe = Reflexer::QuadraticProbe;

  // The containers size their tables as powers of two. A probe sequence must
  // reach every slot before it repeats; otherwise, if all reachable slots are
  // occupied, the probe loop in Set/Map never terminates.
  for (std::size_t const table_size : {4, 8, 16, 32, 64}) {
    std::vector<bool> visited(table_size, false);
    std::size_t distinct_slots = 0;

    for (std::size_t i = 0; i < table_size; ++i) {
      std::size_t const slot = Probe{}(std::size_t{0}, i, table_size);
      if (!visited[slot]) {
        visited[slot] = true;
        ++distinct_slots;
      }
    }

    INFO("table size = " << table_size
                         << ", distinct slots probed = " << distinct_slots);
    CHECK(distinct_slots == table_size);
  }
}

/*
TEST_CASE("Try to force probe cycle", "[hash-stats]") {
  Reflexer::Set<std::size_t> set1;
  Reflexer::Set<std::size_t, Reflexer::BasicHasher,
                Reflexer::LinearProbe<std::size_t, Reflexer::BasicHasher, 3>>
      set2;
  Reflexer::Set<std::size_t, Reflexer::BasicHasher,
                Reflexer::LinearProbe<std::size_t, Reflexer::BasicHasher, 5>>
      set3;
  Reflexer::Set<std::size_t, Reflexer::BasicHasher,
                Reflexer::QuadraticProbe<std::size_t, Reflexer::BasicHasher>>
      set4;

  // Try to fill up on the same index
  for (std::size_t i = 0; i < INSERT_COUNT; ++i) {
    set1.insert(i * set1.max_size());
    set2.insert(i * set2.max_size());
    set3.insert(i * set3.max_size());
    set4.insert(i * set3.max_size());
  }

  print_stats("Linear, Step=1", set1);
  print_stats("Linear, Step=3", set2);
  print_stats("Linear, Step=5", set3);
  print_stats("Quadratic", set4);
}
*/
