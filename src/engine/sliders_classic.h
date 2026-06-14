#pragma once

#include "rays.h"

namespace kairos::engine {

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard bishop_attacks_classic(
  Square sq, Bitboard occupied) noexcept
{
  return get_ray_attacks<Direction::NorthEast>(sq, occupied) |
         get_ray_attacks<Direction::SouthEast>(sq, occupied) |
         get_ray_attacks<Direction::NorthWest>(sq, occupied) |
         get_ray_attacks<Direction::SouthWest>(sq, occupied);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard rook_attacks_classic(
  Square sq, Bitboard occupied) noexcept
{
  return get_ray_attacks<Direction::North>(sq, occupied) |
         get_ray_attacks<Direction::South>(sq, occupied) |
         get_ray_attacks<Direction::East>(sq, occupied) |
         get_ray_attacks<Direction::West>(sq, occupied);
}

} // namespace kairos::engine
