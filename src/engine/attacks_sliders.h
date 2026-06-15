#pragma once

#include "compiler.h"
#include "prelude.h"
#include "sliders_classic.h"
#include "sliders_pext.h"

namespace kairos::engine {

enum class SliderAlgorithm : U8 { Classic, PEXT };

constexpr SliderAlgorithm DEFAULT_SA = SliderAlgorithm::Classic;

template <SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FORCE_INLINE Bitboard bishop_attacks(Square sq, Bitboard occupied) noexcept
{
  if constexpr (SA == SliderAlgorithm::Classic) {
    return bishop_attacks_classic(sq, occupied);
  }
  else if constexpr (SA == SliderAlgorithm::PEXT) {
    return bishop_attacks_pext(sq, occupied);
  }
}

template <SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FORCE_INLINE Bitboard rook_attacks(Square sq, Bitboard occupied) noexcept
{
  if constexpr (SA == SliderAlgorithm::Classic) {
    return rook_attacks_classic(sq, occupied);
  }
  else if constexpr (SA == SliderAlgorithm::PEXT) {
    return rook_attacks_pext(sq, occupied);
  }
}

template <SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FORCE_INLINE Bitboard queen_attacks(Square sq, Bitboard occupied) noexcept
{
  return bishop_attacks<SA>(sq, occupied) | rook_attacks<SA>(sq, occupied);
}

template <SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FORCE_INLINE Bitboard xray_rook_attacks(
  Bitboard occ, Bitboard blockers, Square rook_square) noexcept
{
  Bitboard attacks = rook_attacks<SA>(rook_square, occ);
  blockers &= attacks;
  return attacks ^ rook_attacks<SA>(rook_square, occ ^ blockers);
}

template <SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FORCE_INLINE Bitboard xray_bishop_attacks(
  Bitboard occ, Bitboard blockers, Square bishop_square) noexcept
{
  Bitboard attacks = bishop_attacks<SA>(bishop_square, occ);
  blockers &= attacks;
  return attacks ^ bishop_attacks<SA>(bishop_square, occ ^ blockers);
}

} // namespace kairos::engine
