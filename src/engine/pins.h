#pragma once

#include "attacks_sliders.h"
#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "prelude.h"
#include "rays.h"

namespace kairos::engine {

struct Pins {
  Bitboard diagonal   = BITBOARD_EMPTY;
  Bitboard orthogonal = BITBOARD_EMPTY;

  // constraint_by_square[sq] is meaningful only if sq is in diagonal|orthogonal.
  Bitboard constraint_by_square[64]{}; // NOLINT(modernize-avoid-c-arrays)

  [[nodiscard]] KAIROS_FORCE_INLINE Bitboard pinned() const noexcept
  {
    return diagonal | orthogonal;
  }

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

[[nodiscard]] KAIROS_FLATTEN_CALLS Pins find_pins(const Board& board, Color friendly_color) noexcept
{
  using enum PieceType;

  Pins pins{};

  const Color    opponent_color   = !friendly_color;
  const Bitboard friendly_pieces  = get_occupied(board, friendly_color);
  const Bitboard occupied_squares = get_occupied(board);

  const Bitboard king_bb = get_pieces(board, King, friendly_color);
  assert(bitboard_popcount(king_bb) == 1);

  const Square king_square = bitboard_bsf(king_bb);

  {
    const Bitboard op_rq =
      get_pieces(board, Rook, opponent_color) | get_pieces(board, Queen, opponent_color);

    const Bitboard pinners =
      xray_rook_attacks(occupied_squares, friendly_pieces, king_square) & op_rq;

    serialize(pinners, [&](Square pinner_square) {
      const Bitboard constraint = ray_between_squares(king_square, pinner_square);
      const Bitboard pinned_bit = constraint & friendly_pieces;

      assert(bitboard_popcount(pinned_bit) == 1);

      const Square pinned_square = bitboard_bsf(pinned_bit);

      pins.constraint_by_square[static_cast<std::size_t>(pinned_square)] = constraint;
      pins.orthogonal |= pinned_bit;
    });
  }

  {
    const Bitboard op_bq =
      get_pieces(board, Bishop, opponent_color) | get_pieces(board, Queen, opponent_color);

    const Bitboard pinners =
      xray_bishop_attacks(occupied_squares, friendly_pieces, king_square) & op_bq;

    serialize(pinners, [&](Square pinner_square) {
      const Bitboard constraint = ray_between_squares(king_square, pinner_square);
      const Bitboard pinned_bit = constraint & friendly_pieces;

      assert(bitboard_popcount(pinned_bit) == 1);

      const Square pinned_square = bitboard_bsf(pinned_bit);

      pins.constraint_by_square[static_cast<std::size_t>(pinned_square)] = constraint;
      pins.diagonal |= pinned_bit;
    });
  }

  return pins;
}

} // namespace kairos::engine
