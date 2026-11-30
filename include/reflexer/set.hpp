#pragma once

#include <bit>
#include <cassert>
#include <cstddef>
#include <expected>
#include <optional>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

#include "hashing.hpp"
#include "iter.hpp"

namespace Reflexer {

/** @brief A basic open-addressed set usable at compile time.
 *
 * @tparam K The set's type
 * @tparam Hasher The hashing method used. Satisfies `IsHasher<K>` concept.
 * @tparam ProbeMethod The probing method used. Satisfies `IsProbe` concept.
 */
template <typename K, typename Hasher = BasicHasher,
          typename ProbeMethod = LinearProbe<1>>
  requires(IsHasher<Hasher, K> && IsProbeMethod<ProbeMethod> &&
           std::is_nothrow_move_assignable_v<K> &&
           std::is_nothrow_move_constructible_v<K>)
struct Set {
  /** @brief Insert the key into the set if not already present. Returns boolean
   * indicating whether the key was added to the set. */
  template <typename U> constexpr bool insert(U &&u) {
    assert(!_keys.empty());
    auto pos = find(u);
    if (!pos.has_value()) {
      std::size_t idx = pos.error();
      if (maybe_rehash())
        idx = find_open(u);
      _keys[idx].emplace(std::forward<U>(u));
      return true;
    }
    return false;
  }

  /** @brief Insert a range of values into the set, doing nothing for any values
   * already present. */
  constexpr void insert_range(std::ranges::range auto &&r) {
    for (auto &&e : std::forward<decltype(r)>(r)) {
      insert(std::forward<decltype(e)>(e));
    }
  }

  /** @brief Remove the key from the set if it is present. Returns boolean
   * indicating whether the key was present and is now removed. */
  constexpr bool remove(K &&k) {
    auto pos = find(k);
    if (pos.has_value()) {
      std::size_t idx = pos.value();
      _keys[idx].reset();
      _elements--;
      _load_factor =
          static_cast<double>(_elements) / static_cast<double>(_keys.size());
      return true;
    }
    return false;
  }

  /** @brief Remove all entries from the set. */
  constexpr bool clear() {
    _elements = 0;
    _load_factor = 0;
    _keys = std::vector<std::optional<K>>(_keys.size(), std::nullopt);
  }

  /** @brief Determine if the set is currently empty. */
  constexpr bool empty() const noexcept { return _elements == 0; }

  /** @brief Determine if the set contains the given key. */
  constexpr bool contains(K const &k) const noexcept {
    return find(k).has_value();
  }

  /** @brief Determine the number of elements present in the set. */
  constexpr std::size_t size() const noexcept { return _elements; }

  /** @brief Determine the number of total slots in the current set. */
  constexpr std::size_t max_size() const noexcept { return _keys.size(); }

  /** @brief Determine the current load factor of the set. */
  constexpr double load_factor() const noexcept { return _load_factor; }

#ifdef TRACK_HASH_STATS
  /** @brief Return the hashing statistics collected so far. */
  [[nodiscard]] constexpr HashStats const &stats() const noexcept {
    return _stats;
  }
#endif

  constexpr SkippingIterator<K> begin() {
    auto it = _keys.begin();
    while ((it < _keys.end()) && !it->has_value())
      it++;
    return SkippingIterator<K>(std::move(it), _keys.begin(), _keys.end());
  }
  constexpr ConstSkippingIterator<K> begin() const {
    auto it = _keys.cbegin();
    while ((it < _keys.cend()) && !it->has_value())
      it++;
    return ConstSkippingIterator<K>(std::move(it), _keys.cbegin(),
                                    _keys.cend());
  }

  constexpr SkippingIterator<K> end() {
    return SkippingIterator<K>(_keys.end(), _keys.begin(), _keys.end());
  }
  constexpr ConstSkippingIterator<K> end() const {
    return ConstSkippingIterator<K>(_keys.cend(), _keys.cbegin(), _keys.cend());
  }

  template <typename... Ts>
    requires(std::is_same_v<K, std::remove_cvref_t<Ts>> && ...)
  constexpr Set(Ts &&...ts)
      : _elements(sizeof...(Ts)),
        _load_factor(static_cast<double>(sizeof...(Ts)) /
                     static_cast<double>(std::bit_ceil(sizeof...(Ts)))),
        _keys(std::bit_ceil(sizeof...(Ts)), std::nullopt) {
    (insert(std::forward<Ts>(ts)), ...);
  }

private:
  /** @brief Calculate the index for the given element with the given probe
   * offset. */
  constexpr std::size_t probed_hash(std::size_t const hash,
                                    std::size_t const probe) const noexcept {
    return ProbeMethod{}(hash, probe, _keys.size());
  }

  /** @brief Find the given key, or the first open slot at which it could be
   * placed. Returns an expected which contains an index in both states. If the
   * expected is in the error state, the index represents the place at which the
   * key could be placed, otherwise it represents the index of that element in
   * the set. */
  constexpr std::expected<std::size_t, std::size_t> find(K const &k) const {
    std::size_t const hash = Hasher{}(k);
    std::size_t probe = 0;
    std::size_t idx = probed_hash(hash, probe);

#ifdef TRACK_HASH_STATS
    bool home_collision = false;
#endif

    while (_keys[idx].has_value()) {
      if (_keys[idx].value() == k) {
#ifdef TRACK_HASH_STATS
        _stats.record(probe, home_collision);
#endif
        return idx;
      } else {
#ifdef TRACK_HASH_STATS
        if (probe == 0)
          home_collision = true;
#endif
        idx = probed_hash(hash, ++probe);
      }
    }
#ifdef TRACK_HASH_STATS
    _stats.record(probe, home_collision);
#endif
    return std::unexpected(idx);
  }

  /** @brief Find the first open slot for the given key. */
  constexpr std::size_t find_open(K const &k) const {
    const std::size_t hash = Hasher{}(k);
    std::size_t probe = 0;

    while (_keys[probed_hash(hash, probe)].has_value())
      probe++;

#ifdef TRACK_HASH_STATS
    _stats.record(probe, probe > 0);
#endif

    return probed_hash(hash, probe);
  }

  /** @brief Update the number of elements and load factor, rehashing the set if
   * the load factor exceeds the configured threshold. Returns a boolean
   * indicating whether the set was rehashed. */
  constexpr bool maybe_rehash() {
    _elements++;
    _load_factor =
        static_cast<double>(_elements) / static_cast<double>(_keys.size());
    if (_load_factor >= LOAD_FACTOR_THRESH) {
      rehash();
      return true;
    }
    return false;
  }

  /** @brief Resize and rehash the table. Invalidates all previous indices. */
  constexpr void rehash() {
#ifdef TRACK_HASH_STATS
    ++_stats.times_rehashed;
#endif

    auto tmp_keys = std::move(_keys);

    _keys = std::vector<std::optional<K>>(tmp_keys.size() * 2, std::nullopt);
    _load_factor /= 2.0;

    for (auto &&k : std::move(tmp_keys))
      if (k.has_value())
        _keys[find_open(k.value())].emplace(std::move(k.value()));
  }

#ifdef TRACK_HASH_STATS
  mutable HashStats _stats{};
#endif

  std::size_t _elements = 0;
  double _load_factor = 0;

  std::vector<std::optional<K>> _keys =
      std::vector<std::optional<K>>(4, std::nullopt);
};

}; // namespace Reflexer
