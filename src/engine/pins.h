#pragma once

#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "prelude.h"

namespace kairos::engine {

struct Pins {
  Bitboard diagonal    = BITBOARD_EMPTY;
  Bitboard nondiagonal = BITBOARD_EMPTY;
  // TODO[@zmeadows][P2]: switch to std::array if no perf hit?
  Bitboard diagonal_constraints[64]{};    //NOLINT
  Bitboard nondiagonal_constraints[64]{}; // NOLINT
};

[[nodiscard]] constexpr KAIROS_FLATTEN_CALLS Pins find_pins(
  const Board& board, Color friendly_color) noexcept;

} // namespace kairos::engine
