#pragma once

#include "bitboard.h"
#include "prelude.h"

#include <array>
#include <cassert>
#include <cstddef>

namespace kairos::engine {

// =============================================================================
// Base attack tables
// =============================================================================

using BaseAttackTable = std::array<Bitboard, 64>;
using PawnAttackTable = std::array<Bitboard, static_cast<size_t>(2 * 64)>;

// =============================================================================
// Attack generation helpers
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard knight_attacks_from_bit(Bitboard bb) noexcept
{
  const Bitboard north = bitboard_shifted(bb, Direction::North);
  const Bitboard south = bitboard_shifted(bb, Direction::South);
  const Bitboard east  = bitboard_shifted(bb, Direction::East);
  const Bitboard west  = bitboard_shifted(bb, Direction::West);

  const Bitboard north_north = bitboard_shifted(north, Direction::North);
  const Bitboard south_south = bitboard_shifted(south, Direction::South);
  const Bitboard east_east   = bitboard_shifted(east, Direction::East);
  const Bitboard west_west   = bitboard_shifted(west, Direction::West);

  return bitboard_shifted(north_north, Direction::East) |
         bitboard_shifted(north_north, Direction::West) |
         bitboard_shifted(south_south, Direction::East) |
         bitboard_shifted(south_south, Direction::West) |
         bitboard_shifted(east_east, Direction::North) |
         bitboard_shifted(east_east, Direction::South) |
         bitboard_shifted(west_west, Direction::North) |
         bitboard_shifted(west_west, Direction::South);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard king_attacks_from_bit(Bitboard bb) noexcept
{
  return bitboard_shifted(bb, Direction::North) | bitboard_shifted(bb, Direction::South) |
         bitboard_shifted(bb, Direction::East) | bitboard_shifted(bb, Direction::West) |
         bitboard_shifted(bb, Direction::NorthEast) | bitboard_shifted(bb, Direction::NorthWest) |
         bitboard_shifted(bb, Direction::SouthEast) | bitboard_shifted(bb, Direction::SouthWest);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard pawn_attacks_from_bit(
  Bitboard bb, Color color) noexcept
{
  switch (color) {
    case Color::White:
      return bitboard_shifted(bb, Direction::NorthEast) |
             bitboard_shifted(bb, Direction::NorthWest);

    case Color::Black:
      return bitboard_shifted(bb, Direction::SouthEast) |
             bitboard_shifted(bb, Direction::SouthWest);
  }

  return BITBOARD_EMPTY;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE std::size_t pawn_attack_index(
  Square sq, Color color) noexcept
{
  return (static_cast<std::size_t>(color) * 64) + static_cast<std::size_t>(sq);
}

// =============================================================================
// Tables
// =============================================================================

inline constexpr BaseAttackTable KNIGHT_ATTACKS = [] {
  BaseAttackTable table{};

  for (Square sq = 0; sq < 64; ++sq) {
    table[static_cast<std::size_t>(sq)] = knight_attacks_from_bit(square_bitrep(sq));
  }

  return table;
}();

inline constexpr BaseAttackTable KING_ATTACKS = [] {
  BaseAttackTable table{};

  for (Square sq = 0; sq < 64; ++sq) {
    table[static_cast<std::size_t>(sq)] = king_attacks_from_bit(square_bitrep(sq));
  }

  return table;
}();

inline constexpr PawnAttackTable PAWN_ATTACKS = [] {
  PawnAttackTable table{};

  for (const Color color : COLORS) {
    for (Square sq = 0; sq < 64; ++sq) {
      table[pawn_attack_index(sq, color)] = pawn_attacks_from_bit(square_bitrep(sq), color);
    }
  }

  return table;
}();

// =============================================================================
// Accessors
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard knight_attacks(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return KNIGHT_ATTACKS[static_cast<std::size_t>(sq)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard king_attacks(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return KING_ATTACKS[static_cast<std::size_t>(sq)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard pawn_attacks(Square sq, Color color) noexcept
{
  assert(is_valid_square(sq));
  return PAWN_ATTACKS[pawn_attack_index(sq, color)];
}

} // namespace kairos::engine
