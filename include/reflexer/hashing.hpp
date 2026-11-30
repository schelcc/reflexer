#pragma once

#include <cstddef>
#include <type_traits>

namespace Reflexer {

static constexpr std::size_t HASH_INITIAL_SIZE = 1 << 5;
static constexpr double LOAD_FACTOR_THRESH = 0.75;

template <typename T>
concept IsProbeMethod = std::is_invocable_r_v<std::size_t, T, std::size_t,
                                              std::size_t, std::size_t>;

template <typename T, typename K>
concept IsHasher = std::is_invocable_r_v<std::size_t, T, K const &>;

template <std::size_t Mult> struct LinearProbe {
  constexpr std::size_t operator()(std::size_t const hash, std::size_t const i,
                                   std::size_t const t_size) {
    return (hash + (Mult * i)) % t_size;
  }
};

struct QuadraticProbe {
  constexpr std::size_t operator()(std::size_t const hash, std::size_t const i,
                                   std::size_t const t_size) {
    return (hash + (((i + 1) * i) / 2)) % t_size;
  }
};

#ifdef TRACK_HASH_STATS
/// @brief Hashing and probing statistics collected by Set and Map.
///
/// Counters are only updated when TRACK_HASH_STATS is defined. Probing done
/// while rehashing is included; define the macro consistently across all
/// translation units that use the containers.
struct HashStats {
  /// @brief Lookups/insertions whose home slot was already occupied.
  std::size_t collisions = 0;

  /// @brief Largest number of extra probe steps used by one operation.
  std::size_t max_probe_distance = 0;

  /// @brief Sum of extra probe steps across all recorded operations.
  std::size_t total_probe_distance = 0;

  /// @brief Number of operations recorded in the probe-distance totals.
  std::size_t probe_count = 0;

  /// @brief Number of times a container has resized and rehashed.
  std::size_t times_rehashed = 0;

  /// @brief Record the probing outcome of one lookup/insert operation.
  /// @param distance Number of extra probe steps beyond the home slot.
  /// @param home_collision Whether another key occupied the home slot.
  constexpr void record(std::size_t distance, bool home_collision) noexcept {
    if (home_collision)
      ++collisions;
    total_probe_distance += distance;
    ++probe_count;
    if (distance > max_probe_distance)
      max_probe_distance = distance;
  }

  /// @brief Average number of extra probe steps per recorded operation.
  [[nodiscard]] constexpr double avg_probe_distance() const noexcept {
    return probe_count == 0 ? 0.0
                            : static_cast<double>(total_probe_distance) /
                                  static_cast<double>(probe_count);
  }
};
#endif

// https://stackoverflow.com/questions/5889238/why-is-xor-the-default-way-to-combine-hashes
constexpr std::size_t hash_combine(std::size_t const h1,
                                   std::size_t const h2) noexcept {
  return h1 ^ (h2 + 0x517cc1b727220a95 + (h1 << 6) + (h1 >> 2));
}

struct BasicHasher {
  constexpr std::size_t operator()(size_t const s) { return s; }

  constexpr std::size_t operator()(char const c) { return c; }
};

}; // namespace Reflexer
