#pragma once

#include <cstddef>

namespace Reflexer {

static constexpr std::size_t HASH_PROBE_STEP = 1;
static constexpr std::size_t HASH_PROBE_POWER = 2;
static constexpr std::size_t HASH_INITIAL_SIZE = 16;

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
