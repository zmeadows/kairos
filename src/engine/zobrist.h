#pragma once

#include "compiler.h"
#include "prelude.h"

#include <array>
#include <cassert>
#include <cstddef>

namespace kairos::engine {

using GameHash = U64;

template <std::size_t N>
[[nodiscard]] consteval std::array<U64, N> comptime_randoms(U64 seed)
{
  std::array<U64, N> results{};

  U64 state = seed;

  for (std::size_t i = 0; i < N; ++i) {
    U64 z = (state += 0x9E3779B97F4A7C15ULL);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;

    results[i] = z ^ (z >> 31);
  }

  return results;
}

inline constexpr auto     PIECE_KEYS        = comptime_randoms<12 * 64>(0x9E3779B97F4A7C15ULL);
inline constexpr auto     CASTLE_KEYS       = comptime_randoms<16>(0xC2B2AE3D27D4EB4FULL);
inline constexpr auto     EN_PASSANT_KEYS   = comptime_randoms<8>(0x165667B19E3779F9ULL);
inline constexpr GameHash BLACK_TO_MOVE_KEY = comptime_randoms<1>(0x85EBCA77C2B2AE63ULL)[0];

KAIROS_FORCE_INLINE constexpr void hash_update_piece_square(
  GameHash& hash, Color color, PieceType ptype, Square sq) noexcept
{
  assert(is_valid_square(sq));

  const std::size_t pidx = static_cast<std::size_t>(ptype) * 128;
  const std::size_t cidx = static_cast<std::size_t>(color) * 64;

  hash ^= PIECE_KEYS[pidx + cidx + static_cast<std::size_t>(sq)];
}

KAIROS_FORCE_INLINE constexpr void hash_update_castling_rights(
  GameHash& hash, CastlingRights rights) noexcept
{
  assert(rights < 16);

  hash ^= CASTLE_KEYS[static_cast<std::size_t>(rights)];
}

KAIROS_FORCE_INLINE constexpr void hash_update_ep_square(GameHash& hash, Square epsq) noexcept
{
  assert(is_valid_square(epsq));

  // file_of() is one-based: A=1, ..., H=8.
  hash ^= EN_PASSANT_KEYS[static_cast<std::size_t>(file_of(epsq) - 1)];
}

KAIROS_FORCE_INLINE constexpr void hash_update_color_to_move(GameHash& hash) noexcept
{
  hash ^= BLACK_TO_MOVE_KEY;
}

} // namespace kairos::engine
