#pragma once

#include "bitboard.h"

namespace kairos::engine {

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard bishop_attacks_pext(
  Square /*unused*/, Bitboard /*unused*/) noexcept
{
  return BITBOARD_EMPTY;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard rook_attacks_pext(
  Square /*unused*/, Bitboard /*unused*/) noexcept
{
  return BITBOARD_EMPTY;
}

} // namespace kairos::engine
