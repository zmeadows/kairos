#pragma once

#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "prelude.h"

namespace kairos::engine {

struct Pins {
  Bitboard diagonal   = BITBOARD_EMPTY;
  Bitboard orthogonal = BITBOARD_EMPTY;

  // constraint_by_square[sq] is meaningful only if sq is in diagonal|orthogonal.
  Bitboard constraint_by_square[64]{}; // NOLINT(modernize-avoid-c-arrays)

  [[nodiscard]] KAIROS_FORCE_INLINE Bitboard pinned() const noexcept { return diagonal | orthogonal; }

  [[nodiscard]] KAIROS_FORCE_INLINE bool is_pinned(Square sq) const noexcept
  {
    return (pinned() & square_bitrep(sq)) != 0;
  }

  [[nodiscard]] KAIROS_FORCE_INLINE Bitboard constraint(Square sq) const noexcept
  {
    assert(is_valid_square(sq));
    return constraint_by_square[static_cast<std::size_t>(sq)];
  }
};

[[nodiscard]] KAIROS_FLATTEN_CALLS Pins find_pins(const Board& board, Color friendly_color) noexcept;

} // namespace kairos::engine
