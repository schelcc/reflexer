#pragma once

#include <compare>
#include <cstddef>
#include <memory>
#include <meta>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace Reflexer {

/** @brief Iterator type which wraps the iterator of a vector of
 * std::optional<T>, skipping over any empty indices upon increment/decrement.
 */
template <typename T> struct SkippingIterator {
  // Required to hold onto start/end iterators so we can safely deref the vec
  // iterator to check optional engagement
  using Iter = std::vector<std::optional<T>>::iterator;

  constexpr SkippingIterator(Iter &&it, Iter const &start_it,
                             Iter const &end_it)
      : _it(std::move(it)), _start_it(start_it), _end_it(end_it) {}

  constexpr SkippingIterator &operator+=(int const amt) {
    const int step = (amt < 0) ? -1 : 1;
    int steps = 0;
    while (steps < amt) {
      do {
        _it += step;
      } while ((_it < _end_it) && !_it->has_value());
      steps++;
    }
    return *this;
  }
  constexpr SkippingIterator &operator-=(int const amt) {
    return operator+=(-amt);
  }

  constexpr SkippingIterator &operator--() { return *this -= 1; }
  constexpr SkippingIterator operator--(int) {
    auto ret = *this;
    *this -= 1;
    return ret;
  }

  /* required by weakly_incrementable */
  using difference_type = std::ptrdiff_t;
  constexpr SkippingIterator &operator++() { return *this += 1; }
  constexpr SkippingIterator operator++(int) {
    auto ret = *this;
    *this += 1;
    return ret;
  }

  /* required by indirectly_readable */
  using value_type = T;
  constexpr auto &&operator*(this auto &&self) {
    static constexpr std::string_view loc_str = std::define_static_string(
        std::meta::display_string_of(^^decltype(self)) +
        std::string(" dereference caused empty optional access"));

    try {
      return std::forward_like<decltype(self)>(self._it)->value();
    } catch (std::bad_optional_access) {
      throw std::runtime_error(std::string(loc_str));
    }
  }

  /* required by WeakEqualityComparable (expositional concept, required I is
   * equality comparable with itself) */
  [[nodiscard]] constexpr bool operator==(SkippingIterator const &o) const {
    return _it == o._it;
  }
  [[nodiscard]] constexpr bool operator!=(SkippingIterator const &o) const {
    return _it != o._it;
  }
  [[nodiscard]] std::weak_ordering constexpr
  operator<=>(SkippingIterator const &o) const {
    return _it <=> o._it;
  }

  constexpr SkippingIterator operator+(int const amt) {
    auto ret = *this;
    ret._it += amt;
    return ret;
  }
  constexpr SkippingIterator operator-(int const amt) { return *this + -amt; }

  /* required by semiregular */
  constexpr SkippingIterator() = default;
  constexpr SkippingIterator(SkippingIterator const &) = default;
  constexpr SkippingIterator &operator=(SkippingIterator const i) {
    _it = i._it;
    _end_it = i._end_it;
    _start_it = i._start_it;
  };
  constexpr SkippingIterator(SkippingIterator &&) = default;
  constexpr SkippingIterator &operator=(SkippingIterator &&) = default;

private:
  [[nodiscard]] constexpr bool inrange_below() const noexcept {
    return (_it >= _start_it);
  }
  [[nodiscard]] constexpr bool inrange_above() const noexcept {
    return (_it < _end_it);
  }

  const Iter _start_it;
  const Iter _end_it;
  Iter _it;
};
template <typename T> struct ConstSkippingIterator {
  // Required to hold onto start/end iterators so we can safely deref the vec
  // iterator to check optional engagement
  using Iter = std::vector<std::optional<T>>::const_iterator;

  constexpr ConstSkippingIterator(Iter &&it, Iter const &start_it,
                                  Iter const &end_it)
      : _it(std::move(it)), _start_it(start_it), _end_it(end_it) {}

  constexpr ConstSkippingIterator &operator+=(int const amt) {
    const int step = (amt < 0) ? -1 : 1;
    int steps = 0;
    while (steps < amt) {
      do {
        _it += step;
      } while ((_it < _end_it) && !_it->has_value());
      steps++;
    }
    return *this;
  }
  constexpr ConstSkippingIterator &operator-=(int const amt) {
    return operator+=(-amt);
  }

  constexpr ConstSkippingIterator &operator--() { return *this -= 1; }
  constexpr ConstSkippingIterator operator--(int) {
    auto ret = *this;
    *this -= 1;
    return ret;
  }

  /* required by weakly_incrementable */
  using difference_type = std::ptrdiff_t;
  constexpr ConstSkippingIterator &operator++() { return *this += 1; }
  constexpr ConstSkippingIterator operator++(int) {
    auto ret = *this;
    *this += 1;
    return ret;
  }

  /* required by indirectly_readable */
  using value_type = T;
  constexpr auto &&operator*(this auto &&self) {
    static constexpr std::string_view loc_str = std::define_static_string(
        std::meta::display_string_of(^^decltype(self)) +
        std::string(" dereference caused empty optional access"));

    try {
      return std::forward_like<decltype(self)>(self._it)->value();
    } catch (std::bad_optional_access) {
      throw std::runtime_error(std::string(loc_str));
    }
  }

  /* required by WeakEqualityComparable (expositional concept, required I is
   * equality comparable with itself) */
  [[nodiscard]] constexpr bool
  operator==(ConstSkippingIterator const &o) const {
    return _it == o._it;
  }
  [[nodiscard]] constexpr bool
  operator!=(ConstSkippingIterator const &o) const {
    return _it != o._it;
  }
  [[nodiscard]] std::weak_ordering constexpr
  operator<=>(ConstSkippingIterator const &o) const {
    return _it <=> o._it;
  }

  constexpr ConstSkippingIterator operator+(int const amt) {
    auto ret = *this;
    ret._it += amt;
    return ret;
  }
  constexpr ConstSkippingIterator operator-(int const amt) {
    return *this + -amt;
  }

  /* required by semiregular */
  constexpr ConstSkippingIterator() = default;
  constexpr ConstSkippingIterator(ConstSkippingIterator const &) = default;
  constexpr ConstSkippingIterator &operator=(ConstSkippingIterator const i) {
    _it = i._it;
    _end_it = i._end_it;
    _start_it = i._start_it;
  };
  constexpr ConstSkippingIterator(ConstSkippingIterator &&) = default;
  constexpr ConstSkippingIterator &
  operator=(ConstSkippingIterator &&) = default;

private:
  [[nodiscard]] constexpr bool inrange_below() const noexcept {
    return (_it >= _start_it);
  }
  [[nodiscard]] constexpr bool inrange_above() const noexcept {
    return (_it < _end_it);
  }

  const Iter _start_it;
  const Iter _end_it;
  Iter _it;
};

}; // namespace Reflexer
