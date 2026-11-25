#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

namespace Reflexer {

template <typename T> struct Deque {
  template <typename... Ts>
    requires std::is_constructible_v<T, Ts...>
  constexpr void enqueue_back(Ts &&...ts) {
    _vec.emplace_back(std::forward<Ts>(ts)...);
  }

  template <typename... Ts>
    requires std::is_constructible_v<T, Ts...>
  constexpr void enqueue_front(Ts &&...ts) {
    _vec.emplace(_vec.begin(), std::forward<Ts>(ts)...);
  }

  constexpr T dequeue_back() {
    auto tmp = _vec.back();
    _vec.pop_back();
    return tmp;
  }

  constexpr T dequeue_front() {
    auto tmp = _vec.front();
    _vec.erase(_vec.begin());
    return tmp;
  }

  [[nodiscard]] constexpr bool empty() const noexcept { return _vec.empty(); }
  [[nodiscard]] constexpr size_t size() const noexcept { return _vec.size(); }
  [[nodiscard]] constexpr T back() noexcept { return _vec.back(); }
  [[nodiscard]] constexpr T front() noexcept { return _vec.front(); }

private:
  std::vector<T> _vec{};
};

}; // namespace Reflexer
