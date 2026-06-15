#pragma once

#include "attacks_sliders.h"
#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "prelude.h"
#include "rays.h"

namespace kairos::engine {

struct Pins {
  Bitboard diagonal    = BITBOARD_EMPTY;
  Bitboard nondiagonal = BITBOARD_EMPTY;
  Bitboard diagonal_constraints[64];    // NOLINT
  Bitboard nondiagonal_constraints[64]; // NOLINT
};

[[nodiscard]] constexpr KAIROS_FLATTEN_CALLS Pins find_pins(
  const Board& board, Color friendly_color) noexcept;

} // namespace kairos::engine
