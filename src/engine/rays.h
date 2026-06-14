#pragma once

#include "bitboard.h"
#include "prelude.h"

#include <array>
#include <cassert>
#include <cstddef>

namespace kairos::engine {

// =============================================================================
// Ray tables
// =============================================================================

using RayTable                = std::array<Bitboard, static_cast<std::size_t>(8 * 64)>;
using RaysBetweenSquaresTable = std::array<Bitboard, static_cast<std::size_t>(64 * 64)>;

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_positive_direction(Direction dir) noexcept
{
  switch (dir) {
    case Direction::North:
    case Direction::West:
    case Direction::NorthEast:
    case Direction::NorthWest:
      return true;

    case Direction::South:
    case Direction::East:
    case Direction::SouthEast:
    case Direction::SouthWest:
      return false;
  }

  return false;
}

inline constexpr RayTable RAY_TABLE = [] {
  RayTable table{};

  constexpr auto ray_from_square = [](Square sq, Direction dir) {
    assert(is_valid_square(sq));

    Bitboard ray = 0;
    Bitboard bb  = square_bitrep(sq);

    while (true) {
      bb = bitboard_shifted(bb, dir);

      if (bb == 0) {
        break;
      }

      ray |= bb;
    }

    return ray;
  };

  for (std::size_t dir = 0; dir < 8; ++dir) {
    const auto direction = static_cast<Direction>(dir);

    for (Square sq = 0; sq < 64; ++sq) {
      table[(dir * 64) + static_cast<std::size_t>(sq)] = ray_from_square(sq, direction);
    }
  }

  return table;
}();

template <Direction DIR, bool USE_CONSTEXPR_SCAN = false>
[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard get_ray_attacks(
  Square sq, Bitboard occupied) noexcept // NOLINT
{
  assert(is_valid_square(sq));

  constexpr auto dir_idx = static_cast<std::size_t>(DIR) * 64;

  Bitboard attacks = RAY_TABLE[dir_idx + static_cast<std::size_t>(sq)];
  occupied &= attacks;

  if constexpr (is_positive_direction(DIR)) {
    if (occupied != 0) [[likely]] {
      Square blocker;
      if constexpr (USE_CONSTEXPR_SCAN) {
        blocker = bitboard_bsf_constexpr(occupied);
      }
      else {
        blocker = bitboard_bsf(occupied);
      }
      attacks ^= RAY_TABLE[dir_idx + static_cast<std::size_t>(blocker)];
    }
  }
  else {
    if (occupied != 0) [[likely]] {
      Square blocker;
      if constexpr (USE_CONSTEXPR_SCAN) {
        blocker = bitboard_bsr_constexpr(occupied);
      }
      else {
        blocker = bitboard_bsr(occupied);
      }
      attacks ^= RAY_TABLE[dir_idx + static_cast<std::size_t>(blocker)];
    }
  }

  return attacks;
}

template <bool USE_CONSTEXPR_SCAN = false>
[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard get_ray_attacks(
  Square sq, Bitboard occupied, Direction dir) noexcept
{
  switch (dir) {
    case Direction::North:
      return get_ray_attacks<Direction::North, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::South:
      return get_ray_attacks<Direction::South, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::East:
      return get_ray_attacks<Direction::East, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::West:
      return get_ray_attacks<Direction::West, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::NorthEast:
      return get_ray_attacks<Direction::NorthEast, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::NorthWest:
      return get_ray_attacks<Direction::NorthWest, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::SouthEast:
      return get_ray_attacks<Direction::SouthEast, USE_CONSTEXPR_SCAN>(sq, occupied);
    case Direction::SouthWest:
      return get_ray_attacks<Direction::SouthWest, USE_CONSTEXPR_SCAN>(sq, occupied);
  }

  return BITBOARD_EMPTY;
}

// =============================================================================
// Rays between squares
// =============================================================================

inline constexpr RaysBetweenSquaresTable RAYS_BETWEEN_SQUARES = [] {
  RaysBetweenSquaresTable rays{};

  std::size_t idx = 0;

  for (Square a = 0; a < 64; ++a) {
    for (Square b = 0; b < 64; ++b) {
      const Bitboard b_bit = square_bitrep(b);

      rays[idx] = BITBOARD_EMPTY;

      for (std::size_t dir = 0; dir < 8; ++dir) {
        const auto     direction = static_cast<Direction>(dir);
        const Bitboard ray       = get_ray_attacks<true>(a, b_bit, direction);

        if ((ray & b_bit) != 0) {
          rays[idx] = ray;
          break;
        }
      }

      ++idx;
    }
  }

  return rays;
}();

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard ray_between_squares(
  Square a, Square b) noexcept
{
  assert(is_valid_square(a));
  assert(is_valid_square(b));

  return RAYS_BETWEEN_SQUARES[(static_cast<std::size_t>(a) * 64) + static_cast<std::size_t>(b)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard ray_between_squares_exclusive(
  Square a, Square b) noexcept
{
  return ray_between_squares(a, b) & ~square_bitrep(b);
}

} // namespace kairos::engine
