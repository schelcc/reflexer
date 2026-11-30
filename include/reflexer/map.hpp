#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "hashing.hpp"
#include "iter.hpp"
#include "pair.hpp"

namespace Reflexer {

/** @brief A basic open-addressed map usable at compile time.
 *
 * @tparam K The type of the map's keys.
 * @tparam V The type of the map's values.
 * @tparam Hasher The hashing method used. Satisfies `IsHasher<K>` concept.
 * @tparam ProbeMethod The probing method used. Satisfies `IsProbe` concept.
 */
template <typename K, typename V, typename Hasher = BasicHasher,
          typename ProbeMethod = LinearProbe<1>>
  requires(IsHasher<Hasher, K> && IsProbeMethod<ProbeMethod> &&
           std::is_nothrow_move_assignable_v<Pair<K, V>> &&
           std::is_nothrow_move_constructible_v<Pair<K, V>>)
struct Map {
  /** @brief Inserts the value into the table with the given key. Requires that
   * the key is not already present. */
  template <typename U, typename S> constexpr void insert(U &&u, S &&s) {
    maybe_rehash();
    std::size_t idx = find_open(u);
    Pair<K, V> p{std::forward<U>(u), std::forward<S>(s)};
    _table[idx].emplace(std::move(p));
    _filled_slots.emplace_back(idx);
  }

  /** @brief Construct the value in-place at the given key. Requires that the
   * key is not already present. */
  template <typename U, typename S> constexpr void emplace(U &&u, S &&s) {
    insert(std::forward<U>(u), std::forward<S>(s));
  }

  /** @brief Updates the key with the given value. Requires that the key is
   * present in the table, throwing if not. */
  template <typename S> constexpr void update(K const &k, S &&s) {
    std::optional<std::size_t> idx = find(k);
    if (!idx.has_value())
      throw std::invalid_argument("Key not in table");
    _table[idx].value().second = std::forward<S>(s);
  }

  /** @brief Either updates or inserts the value in the table according to
   * whether the key was already present or not. Returns boolean indicating
   * whether the key was inserted. */
  template <typename U, typename S>
  constexpr bool insert_or_update(U &&u, S &&s) {
    auto pos = find(u);
    if (!pos.has_value()) {
      std::size_t idx = pos.error();
      if (maybe_rehash())
        idx = find_open(u);

      _table[idx].emplace(std::forward<U>(u), std::forward<S>(s));
      _filled_slots.emplace_back(idx);
      return true;
    } else {
      std::size_t idx = pos.value();
      _table[idx].value().second = std::forward<S>(s);
      return false;
    }
    std::unreachable();
  }

  /** @brief Insert the value into the table only if the key is not already
   * present. Does not touch the value if the key is present. Returns boolean
   * indicating whether the value was added to the table. */
  template <typename U, typename W> constexpr bool try_insert(U &&u, W &&w) {
    auto pos = find(u);
    if (!pos.has_value()) {
      std::size_t idx = pos.error();

      if (maybe_rehash())
        idx = find_open(u);

      _table[idx].emplace(std::forward<U>(u), std::forward<W>(w));
      _filled_slots.emplace_back(idx);
      return true;
    }
    return false;
  }

  /** @brief Remove the entry for the given key, doing nothing if the key is not
   * present. Returns a boolean indicating whether the key was removed from the
   * table. */
  constexpr bool remove(K const &k) noexcept {
    auto pos = find(k);
    if (pos.has_value()) {
      std::size_t idx = pos.value();
      _table[idx] = std::nullopt;
      _elements--;
      _load_factor =
          static_cast<double>(_elements) / static_cast<double>(_table.size());
      return true;
    }
    return false;
  }

  /** @brief Remove all entries from the table. */
  constexpr void clear() noexcept {
    _elements = 0;
    _load_factor = 0;
    _table = std::vector<std::optional<K>>(_table.size(), std::nullopt);
  }

  /** @brief Return a reference to the value at the key, if the key is present
   * in the table. */
  constexpr std::optional<V &> at(K const &k) noexcept {
    auto pos = find(k);
    if (pos.has_value())
      return _table[pos.value()].value().second;
    else
      return std::nullopt;
  }

  /** @brief Retrieve a reference to the value at the key, throwing if the key
   * is not present in the table. */
  constexpr V &at_throwing(K const &k) {
    auto pos = find(k);
    if (pos.has_value())
      return _table[pos.value()].value().second;
    else
      throw std::invalid_argument("Key is not present in the table");
  }

  /** @brief Return whether the given key is present in the table. */
  constexpr bool contains(K const &k) const noexcept {
    return find(k).has_value();
  }

  /** @brief Return the number of elements present in the table. */
  constexpr std::size_t size() const noexcept { return _elements; }

  /** @brief Return the table's current load factor. */
  constexpr double load_factor() const noexcept { return _load_factor; }

#ifdef TRACK_HASH_STATS
  /** @brief Return the hashing statistics collected so far. */
  [[nodiscard]] constexpr HashStats const &stats() const noexcept {
    return _stats;
  }
#endif

  /** @brief Return whether the table is empty. */
  constexpr bool empty() const noexcept { return _elements == 0; }

  constexpr SkippingIterator<Pair<K, V>> begin() {
    if (empty())
      return SkippingIterator<Pair<K, V>>(_table.end(), _table.begin(),
                                          _table.end());

    auto it = _table.begin();
    while ((it < _table.end()) && !it->has_value())
      it++;
    return SkippingIterator<Pair<K, V>>(std::move(it), _table.begin(),
                                        _table.end());
  }
  constexpr ConstSkippingIterator<Pair<K, V>> begin() const {
    if (empty())
      return ConstSkippingIterator<Pair<K, V>>(_table.cend(), _table.cbegin(),
                                               _table.cend());

    auto it = _table.cbegin();
    while ((it < _table.cend()) && !it->has_value())
      it++;
    return ConstSkippingIterator<Pair<K, V>>(std::move(it), _table.cbegin(),
                                             _table.cend());
  }

  constexpr SkippingIterator<Pair<K, V>> end() {
    return {_table.end(), _table.begin(), _table.end()};
  }
  constexpr ConstSkippingIterator<Pair<K, V>> end() const {
    return {_table.cend(), _table.cbegin(), _table.cend()};
  }

private:
  /** @brief Calculate the index for the given element with the given probe
   * offset. */
  constexpr std::size_t probed_hash(std::size_t const hash,
                                    std::size_t const probe) const noexcept {
    return ProbeMethod{}(hash, probe, _table.size());
  }

  /** @brief Find the given key, or the first open slot at which it could be
   * placed. Returns an expected which contains an index in both states. If the
   * expected is in the error state, the index represents the place at which the
   * key could be placed, otherwise it represents the index of that element in
   * the table. */
  constexpr std::expected<std::size_t, std::size_t> find(K const &k) const {
    const std::size_t hash = Hasher{}(k);
    std::size_t probe = 0;
    std::size_t idx = probed_hash(hash, probe);
#ifdef TRACK_HASH_STATS
    bool home_collision = false;
#endif
    while (_table[idx].has_value()) {
      if (_table[idx].value().first == k) {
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

  /** @brief Finds the first open slot for the given key. */
  constexpr std::size_t find_open(K const &k) const {
    const std::size_t hash = Hasher{}(k);
    std::size_t probe = 0;

    while (_table[probed_hash(hash, probe)].has_value())
      probe++;

#ifdef TRACK_HASH_STATS
    _stats.record(probe, probe > 0);
#endif

    return probed_hash(hash, probe);
  }

  /** @brief Update the number of elements and load factor, rehashing the table
   * if the load factor exceeds the configured threshold. Returns a boolean
   * indicating whether the table was rehashed. */
  constexpr bool maybe_rehash() {
    _elements++;
    _load_factor =
        static_cast<double>(_elements) / static_cast<double>(_table.size());
    if (_load_factor >= LOAD_FACTOR_THRESH) {
      rehash();
      return true;
    } else
      return false;
  }

  /** @brief Resize and rehash the table. Invalidates all previous indices. */
  constexpr void rehash() {
#ifdef TRACK_HASH_STATS
    ++_stats.times_rehashed;
#endif

    auto tmp_table = std::move(_table);

    _table = std::vector<std::optional<Pair<K, V>>>(tmp_table.size() * 2,
                                                    std::nullopt);
    _load_factor /= 2.0;

    for (std::size_t const idx : _filled_slots) {
      auto entry = std::move(tmp_table.at(idx).value());
      _table[find_open(entry.first)].emplace(std::move(entry));
    }

    _filled_slots.clear();

    // for (auto &&k : std::move(tmp_table))
    //   if (k.has_value())
    //     _table[find_open(k.value().first)].emplace(std::move(k.value()));
  }

#ifdef TRACK_HASH_STATS
  mutable HashStats _stats{};
#endif

  std::size_t _elements = 0;
  double _load_factor = 0;

  std::vector<std::size_t> _filled_slots{};
  std::vector<std::optional<Pair<K, V>>> _table =
      std::vector<std::optional<Pair<K, V>>>(4, std::nullopt);
};

}; // namespace Reflexer
