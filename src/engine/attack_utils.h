#pragma once

#include "attacks_base.h"
#include "attacks_sliders.h"
#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "prelude.h"
#include "quad.h"

namespace kairos::engine {

// qsliders lanes are {rook_or_queen, rook_or_queen, bishop_or_queen, bishop_or_queen}.
// The lanes fill in the +1, +8, +7, and +9 shift directions respectively.
[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard quadfill_sliders1(
  QuadBitboard qsliders, Bitboard empty) noexcept
{
  const QuadBitboard qmask  = pack(NOT_H_FILE, BITBOARD_FULL, NOT_A_FILE, NOT_H_FILE);
  const QuadBitboard qshift = pack(1, 8, 7, 9);

  QuadBitboard       qflood = qsliders;
  const QuadBitboard qempty = and_qbb(pack(empty), qmask);

  qsliders = and_qbb(shl_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shl_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shl_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shl_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shl_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qflood = or_qbb(qflood, and_qbb(shl_qbb(qsliders, qshift), qempty));

  return and_qbb(shl_qbb(qflood, qshift), qmask);
}

// qsliders lanes are {rook_or_queen, rook_or_queen, bishop_or_queen, bishop_or_queen}.
// The lanes fill in the -1, -8, -7, and -9 shift directions respectively.
[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard quadfill_sliders2(
  QuadBitboard qsliders, Bitboard empty) noexcept
{
  const QuadBitboard qmask  = pack(NOT_A_FILE, BITBOARD_FULL, NOT_H_FILE, NOT_A_FILE);
  const QuadBitboard qshift = pack(1, 8, 7, 9);

  QuadBitboard       qflood = qsliders;
  const QuadBitboard qempty = and_qbb(pack(empty), qmask);

  qsliders = and_qbb(shr_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shr_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shr_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shr_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qsliders = and_qbb(shr_qbb(qsliders, qshift), qempty);
  qflood   = or_qbb(qflood, qsliders);

  qflood = or_qbb(qflood, and_qbb(shr_qbb(qsliders, qshift), qempty));

  return and_qbb(shr_qbb(qflood, qshift), qmask);
}

struct AttackedFlags {
  Color ATTACKING_COLOR = Color::White;
  bool  REMOVE_KING     = false;
  bool  USE_QUAD_FILL   = false;
};

template <AttackedFlags FLAGS = AttackedFlags{}, SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FLATTEN_CALLS Bitboard attacked(const Board& board) noexcept
{
  using enum PieceType;

  constexpr Color ATTACKING_COLOR = FLAGS.ATTACKING_COLOR;
  constexpr Color DEFENDING_COLOR = !ATTACKING_COLOR;

  Bitboard attacked_squares = BITBOARD_EMPTY;

  Bitboard all_pieces = get_occupied(board);
  if constexpr (FLAGS.REMOVE_KING) {
    all_pieces &= ~get_pieces(board, King, DEFENDING_COLOR);
  }

  const Bitboard attacking_pawns = get_pieces(board, Pawn, ATTACKING_COLOR);

  if constexpr (ATTACKING_COLOR == Color::White) {
    attacked_squares |= bitboard_shifted(attacking_pawns, Direction::NorthWest);
    attacked_squares |= bitboard_shifted(attacking_pawns, Direction::NorthEast);
  }
  else {
    attacked_squares |= bitboard_shifted(attacking_pawns, Direction::SouthWest);
    attacked_squares |= bitboard_shifted(attacking_pawns, Direction::SouthEast);
  }

  serialize(get_pieces(board, Knight, ATTACKING_COLOR),
    [&](Square sq) { attacked_squares |= knight_attacks(sq); });

  serialize(get_pieces(board, King, ATTACKING_COLOR),
    [&](Square sq) { attacked_squares |= king_attacks(sq); });

  if constexpr (FLAGS.USE_QUAD_FILL) {
    const Bitboard empty = bitboard_flipped(all_pieces);

    const Bitboard queens            = get_pieces(board, Queen, ATTACKING_COLOR);
    const Bitboard rooks_or_queens   = queens | get_pieces(board, Rook, ATTACKING_COLOR);
    const Bitboard bishops_or_queens = queens | get_pieces(board, Bishop, ATTACKING_COLOR);

    // TODO[@zmeadows][P2]: benchmark this branch
    // if ((rooks_or_queens | bishops_or_queens) != BITBOARD_EMPTY) {
    const QuadBitboard sliders =
      pack(rooks_or_queens, rooks_or_queens, bishops_or_queens, bishops_or_queens);

    QuadBitboard sliding_attacks = quadfill_sliders1(sliders, empty);
    or_eq_qbb(sliding_attacks, quadfill_sliders2(sliders, empty));

    attacked_squares |= reduce_or_qbb(sliding_attacks);
    // }
  }
  else {
    serialize(get_pieces(board, Bishop, ATTACKING_COLOR),
      [&](Square sq) { attacked_squares |= bishop_attacks<SA>(sq, all_pieces); });

    serialize(get_pieces(board, Rook, ATTACKING_COLOR),
      [&](Square sq) { attacked_squares |= rook_attacks<SA>(sq, all_pieces); });

    serialize(get_pieces(board, Queen, ATTACKING_COLOR),
      [&](Square sq) { attacked_squares |= queen_attacks<SA>(sq, all_pieces); });
  }

  return attacked_squares;
}

template <SliderAlgorithm SA = DEFAULT_SA>
[[nodiscard]] KAIROS_FLATTEN_CALLS Bitboard attackers(
  const Board& board, Color color, Square sq) noexcept
{
  using enum PieceType;

  assert(is_valid_square(sq));

  Bitboard result = BITBOARD_EMPTY;

  result |= pawn_attacks(sq, !color) & get_pieces(board, Pawn, color);
  result |= knight_attacks(sq) & get_pieces(board, Knight, color);
  result |= king_attacks(sq) & get_pieces(board, King, color);

  const Bitboard occupied = get_occupied(board);

  const Bitboard queens            = get_pieces(board, Queen, color);
  const Bitboard bishops_or_queens = queens | get_pieces(board, Bishop, color);
  result |= bishop_attacks<SA>(sq, occupied) & bishops_or_queens;

  const Bitboard rooks_or_queens = queens | get_pieces(board, Rook, color);
  result |= rook_attacks<SA>(sq, occupied) & rooks_or_queens;

  return result;
}

} // namespace kairos::engine
