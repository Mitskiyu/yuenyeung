#ifndef YUENYEUNG_BASE_TYPES_H
#define YUENYEUNG_BASE_TYPES_H

#include <cassert>
#include <cstddef>
#include <cstdint>

using usize = std::size_t;
using u8    = std::uint8_t;
using u16   = std::uint16_t;
using u32   = std::uint32_t;
using u64   = std::uint64_t;
using i32   = std::int32_t;
using i64   = std::int64_t;
using f32   = float;
using f64   = double;

constexpr u64 KiB(u64 n) {
  return n << 10;
}
constexpr u64 MiB(u64 n) {
  return n << 20;
}
constexpr u64 GiB(u64 n) {
  return n << 30;
}

constexpr u64 align_up(u64 n, u64 p) {
  assert(p != 0 && (p & (p - 1)) == 0);
  return (n + p - 1) & ~(p - 1);
}

constexpr u64 align_down(u64 n, u64 p) {
  assert(p != 0 && (p & (p - 1)) == 0);
  return (n & ~(p - 1));
}

#endif
