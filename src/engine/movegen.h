#pragma once

#include "attack_utils.h"
#include "attacks_base.h"
#include "attacks_sliders.h"
#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "game.h"
#include "move.h"
#include "notation.h"
#include "pins.h"
#include "prelude.h"
#include "rays.h"

#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace kairos::engine {

struct MoveGenFlags {
  bool CAPTURES_ONLY = false;
};

namespace detail {

// TODO[@zmeadows][P1]: check if this is a choke-point in profiling
[[nodiscard]] KAIROS_FORCE_INLINE PieceType opponent_piece_type_at(
  const Board& board, Color opponent_color, Square sq) noexcept
{
  assert(is_valid_square(sq));

  const Bitboard sq_bit = square_bitrep(sq);

  for (const PieceType piece_type : PIECE_TYPES) {
    if ((sq_bit & get_pieces(board, piece_type, opponent_color)) != 0) {
      return piece_type;
    }
  }

  assert(false && "Failed to associate square to opponent piece type. Invalid capture square.");
  return PieceType::Pawn;
}

[[nodiscard]] inline std::optional<Move> move_from_uci(const MoveBuffer& moves, std::string_view uci)
{
  for (const Move move : moves) {
    const std::string move_uci = move_to_uci(move);
    if (std::string_view{move_uci} == uci) {
      return move;
    }
  }

  return std::nullopt;
}

} // namespace detail

template <Color FRIENDLY_COLOR, MoveGenFlags FLAGS = MoveGenFlags{}, typename MoveCallback>
KAIROS_FLATTEN_CALLS void generate_moves_internal(const Game& game, MoveCallback&& callback)
{
  using enum PieceType;

  constexpr Color OPPONENT_COLOR = !FRIENDLY_COLOR;

  const Board& board = game.board;

  const Bitboard friendly_pieces  = get_occupied(board, FRIENDLY_COLOR);
  const Bitboard opponent_pieces  = get_occupied(board, OPPONENT_COLOR);
  const Bitboard occupied_squares = friendly_pieces | opponent_pieces;
  const Bitboard empty_squares    = bitboard_flipped(occupied_squares);

  const Bitboard king_bb = get_pieces(board, King, FRIENDLY_COLOR);
  assert(bitboard_popcount(king_bb) == 1);

  const Square   king_square        = bitboard_bsf(king_bb);
  const Bitboard king_attackers     = attackers(board, OPPONENT_COLOR, king_square);
  const I32      check_multiplicity = bitboard_popcount(king_attackers);

  auto opponent_piece_at = [&](Square sq) noexcept -> PieceType {
    return detail::opponent_piece_type_at(board, OPPONENT_COLOR, sq);
  };

  Bitboard capture_mask = opponent_pieces;
  Bitboard quiet_mask   = empty_squares;

  auto build_moves = [&](Square from, Bitboard to_mask, PieceType moved_piece_type) {
    assert(is_valid_square(from));

    if constexpr (!FLAGS.CAPTURES_ONLY) {
      serialize(
        to_mask & quiet_mask, [&](Square to) { callback(create_move(from, to, QUIET_FLAG, moved_piece_type)); });
    }

    serialize(to_mask & capture_mask, [&](Square to) {
      callback(create_capture_move(from, to, CAPTURE_FLAG, moved_piece_type, opponent_piece_at(to)));
    });
  };

  // TODO[@zmeadows][P0]: test USE_QUAD_FILL = true
  constexpr AttackedFlags ATTACKED_FLAGS = {
    .ATTACKING_COLOR = OPPONENT_COLOR,
    .REMOVE_KING     = true,
    .USE_QUAD_FILL   = false,
  };

  const Bitboard king_danger_squares = attacked<ATTACKED_FLAGS>(board);
  const Bitboard safe_king_moves     = king_attacks(king_square) & ~king_danger_squares;
  build_moves(king_square, safe_king_moves, King);

  if (check_multiplicity > 1) [[unlikely]] {
    return;
  }

  if (check_multiplicity == 1) [[unlikely]] {
    capture_mask = king_attackers;

    const Square checker_square = bitboard_bsf(king_attackers);
    if (is_slider(opponent_piece_at(checker_square))) {
      quiet_mask &= ray_between_squares(king_square, checker_square);
    }
    else {
      quiet_mask = BITBOARD_EMPTY;
    }
  }

  const Pins pins = find_pins(board, FRIENDLY_COLOR);

  const Bitboard pinned                   = pins.pinned();
  const Bitboard unpinned                 = ~pinned;
  const Bitboard pinned_only_diagonally   = pinned & ~pins.orthogonal;
  const Bitboard pinned_only_orthogonally = pinned & ~pins.diagonal;

  const Bitboard friendly_knights = get_pieces(board, Knight, FRIENDLY_COLOR);
  serialize(friendly_knights & unpinned, [&](Square from) { build_moves(from, knight_attacks(from), Knight); });

  const Bitboard friendly_bishops = get_pieces(board, Bishop, FRIENDLY_COLOR);
  serialize(friendly_bishops & unpinned,
    [&](Square from) { build_moves(from, bishop_attacks(from, occupied_squares), Bishop); });

  serialize(friendly_bishops & pins.diagonal,
    [&](Square from) { build_moves(from, bishop_attacks(from, occupied_squares) & pins.constraint(from), Bishop); });

  const Bitboard friendly_rooks = get_pieces(board, Rook, FRIENDLY_COLOR);
  serialize(
    friendly_rooks & unpinned, [&](Square from) { build_moves(from, rook_attacks(from, occupied_squares), Rook); });

  serialize(friendly_rooks & pins.orthogonal,
    [&](Square from) { build_moves(from, rook_attacks(from, occupied_squares) & pins.constraint(from), Rook); });

  const Bitboard friendly_queens = get_pieces(board, Queen, FRIENDLY_COLOR);
  serialize(
    friendly_queens & unpinned, [&](Square from) { build_moves(from, queen_attacks(from, occupied_squares), Queen); });

  serialize(friendly_queens & pinned_only_diagonally,
    [&](Square from) { build_moves(from, queen_attacks(from, occupied_squares) & pins.constraint(from), Queen); });

  serialize(friendly_queens & pinned_only_orthogonally,
    [&](Square from) { build_moves(from, queen_attacks(from, occupied_squares) & pins.constraint(from), Queen); });

  constexpr I32 PAWN_MOVE_DELTA = FRIENDLY_COLOR == Color::White ? 8 : -8;
  constexpr I32 PROMOTION_RANK  = FRIENDLY_COLOR == Color::White ? 8 : 1;

  const Bitboard friendly_pawns = get_pieces(board, Pawn, FRIENDLY_COLOR);

  Bitboard attacking_pawns_mask = BITBOARD_EMPTY;

  if constexpr (FRIENDLY_COLOR == Color::White) {
    attacking_pawns_mask =
      bitboard_shifted(capture_mask, Direction::SouthWest) | bitboard_shifted(capture_mask, Direction::SouthEast);
  }
  else {
    attacking_pawns_mask =
      bitboard_shifted(capture_mask, Direction::NorthWest) | bitboard_shifted(capture_mask, Direction::NorthEast);
  }

  attacking_pawns_mask &= friendly_pawns;

  if constexpr (!FLAGS.CAPTURES_ONLY) {
    Bitboard singly_advanced_pawns = BITBOARD_EMPTY;
    Bitboard doubly_advanced_pawns = BITBOARD_EMPTY;

    if constexpr (FRIENDLY_COLOR == Color::White) {
      singly_advanced_pawns = empty_squares & bitboard_shifted(friendly_pawns & unpinned, Direction::North);

      doubly_advanced_pawns = bitboard_shifted(singly_advanced_pawns, Direction::North) & FOURTH_RANK & quiet_mask;
    }
    else {
      singly_advanced_pawns = empty_squares & bitboard_shifted(friendly_pawns & unpinned, Direction::South);

      doubly_advanced_pawns = bitboard_shifted(singly_advanced_pawns, Direction::South) & FIFTH_RANK & quiet_mask;
    }

    singly_advanced_pawns &= quiet_mask;

    serialize(singly_advanced_pawns, [&](Square to) {
      const Square from = to - PAWN_MOVE_DELTA;

      if (rank_of(to) == PROMOTION_RANK) [[unlikely]] {
        callback(create_move(from, to, KNIGHT_PROMO_FLAG, Pawn));
        callback(create_move(from, to, BISHOP_PROMO_FLAG, Pawn));
        callback(create_move(from, to, ROOK_PROMO_FLAG, Pawn));
        callback(create_move(from, to, QUEEN_PROMO_FLAG, Pawn));
      }
      else [[likely]] {
        callback(create_move(from, to, QUIET_FLAG, Pawn));
      }
    });

    serialize(doubly_advanced_pawns, [&](Square to) {
      const Square from = to - (2 * PAWN_MOVE_DELTA);
      callback(create_move(from, to, DOUBLE_PAWN_PUSH_FLAG, Pawn));
    });

    if constexpr (FRIENDLY_COLOR == Color::White) {
      singly_advanced_pawns =
        empty_squares & bitboard_shifted(friendly_pawns & pinned_only_orthogonally, Direction::North);

      doubly_advanced_pawns = bitboard_shifted(singly_advanced_pawns, Direction::North) & FOURTH_RANK & quiet_mask;
    }
    else {
      singly_advanced_pawns =
        empty_squares & bitboard_shifted(friendly_pawns & pinned_only_orthogonally, Direction::South);

      doubly_advanced_pawns = bitboard_shifted(singly_advanced_pawns, Direction::South) & FIFTH_RANK & quiet_mask;
    }

    singly_advanced_pawns &= quiet_mask;

    serialize(singly_advanced_pawns, [&](Square to) {
      const Square from = to - PAWN_MOVE_DELTA;
      if ((square_bitrep(to) & pins.constraint(from)) != 0) {
        callback(create_move(from, to, QUIET_FLAG, Pawn));
      }
    });

    serialize(doubly_advanced_pawns, [&](Square to) {
      const Square from = to - (2 * PAWN_MOVE_DELTA);
      if ((square_bitrep(to) & pins.constraint(from)) != 0) {
        callback(create_move(from, to, DOUBLE_PAWN_PUSH_FLAG, Pawn));
      }
    });
  }

  auto do_pawn_capture = [&](Square from, Square to) {
    const PieceType captured_ptype = opponent_piece_at(to);

    if (rank_of(to) == PROMOTION_RANK) [[unlikely]] {
      callback(create_capture_move(from, to, KNIGHT_PROMO_CAPTURE_FLAG, Pawn, captured_ptype));
      callback(create_capture_move(from, to, BISHOP_PROMO_CAPTURE_FLAG, Pawn, captured_ptype));
      callback(create_capture_move(from, to, ROOK_PROMO_CAPTURE_FLAG, Pawn, captured_ptype));
      callback(create_capture_move(from, to, QUEEN_PROMO_CAPTURE_FLAG, Pawn, captured_ptype));
    }
    else [[likely]] {
      callback(create_capture_move(from, to, CAPTURE_FLAG, Pawn, captured_ptype));
    }
  };

  const Bitboard unpinned_pawns_that_can_capture = friendly_pawns & unpinned & attacking_pawns_mask;
  serialize(unpinned_pawns_that_can_capture, [&](Square from) {
    const Bitboard pawn_attack_pattern = pawn_attacks(from, FRIENDLY_COLOR);
    serialize(pawn_attack_pattern & capture_mask, [&](Square to) { do_pawn_capture(from, to); });
  });

  const Bitboard diagonally_pinned_pawns_that_can_capture =
    friendly_pawns & pinned_only_diagonally & attacking_pawns_mask;

  serialize(diagonally_pinned_pawns_that_can_capture, [&](Square from) {
    const Bitboard pawn_attack_pattern = pawn_attacks(from, FRIENDLY_COLOR);
    const Bitboard constraint          = pins.constraint(from);

    serialize(pawn_attack_pattern & capture_mask, [&](Square to) {
      if ((square_bitrep(to) & constraint) != 0) [[likely]] {
        do_pawn_capture(from, to);
      }
    });
  });

  if (game.ep_square.has_value()) [[unlikely]] {
    const Square   to     = *game.ep_square;
    const Bitboard to_bit = square_bitrep(to);

    Bitboard from_bits = BITBOARD_EMPTY;
    if constexpr (FRIENDLY_COLOR == Color::White) {
      from_bits = bitboard_shifted(to_bit, Direction::SouthWest) | bitboard_shifted(to_bit, Direction::SouthEast);
    }
    else {
      from_bits = bitboard_shifted(to_bit, Direction::NorthWest) | bitboard_shifted(to_bit, Direction::NorthEast);
    }

    serialize(from_bits & friendly_pawns, [&](Square from) {
      assert(is_valid_square(from));

      const Bitboard from_to_bit = square_bitrep(from) | to_bit;

      Square captured_sq;
      if constexpr (FRIENDLY_COLOR == Color::White) {
        captured_sq = to - 8;
      }
      else {
        captured_sq = to + 8;
      }

      const Bitboard captured_bit = square_bitrep(captured_sq);
      assert((captured_bit & get_pieces(game.board, Pawn, OPPONENT_COLOR)) != 0);

      Board board_copy{};
      std::memcpy(&board_copy[0], &game.board[0], sizeof(Board));

      get_pieces_mut(board_copy, Pawn, FRIENDLY_COLOR) ^= from_to_bit;
      get_occupied_mut(board_copy, FRIENDLY_COLOR) ^= from_to_bit;
      get_pieces_mut(board_copy, Pawn, OPPONENT_COLOR) ^= captured_bit;
      get_occupied_mut(board_copy, OPPONENT_COLOR) ^= captured_bit;

      const Bitboard ep_king_attackers = attackers(board_copy, OPPONENT_COLOR, king_square);
      if (bitboard_is_empty(ep_king_attackers)) {
        callback(create_capture_move(from, to, EP_CAPTURE_FLAG, Pawn, Pawn));
      }
    });
  }

  if constexpr (!FLAGS.CAPTURES_ONLY) {
    const CastlingRights friendly_castle_rights =
      FRIENDLY_COLOR == Color::White ? CASTLE_RIGHTS_WHITE_BOTH : CASTLE_RIGHTS_BLACK_BOTH;

    const bool castle_possible = check_multiplicity == 0 && ((game.castling_rights & friendly_castle_rights) != 0);

    if (castle_possible) [[unlikely]] {
      bool can_kingside_castle  = false;
      bool can_queenside_castle = false;

      if constexpr (FRIENDLY_COLOR == Color::White) {
        can_kingside_castle = (game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) != 0 &&
                              bitboard_is_empty(occupied_squares & WHITE_KINGSIDE_CASTLE_PATH) &&
                              bitboard_is_empty(king_danger_squares & WHITE_KINGSIDE_CASTLE_PATH);

        can_queenside_castle = (game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) != 0 &&
                               bitboard_is_empty(occupied_squares & WHITE_QUEENSIDE_CASTLE_PATH) &&
                               bitboard_is_empty(king_danger_squares & WHITE_QUEENSIDE_CASTLE_SAFETY_REQ);

        if (can_kingside_castle) [[unlikely]] {
          callback(create_move(king_square, G1, KING_CASTLE_FLAG, King));
        }

        if (can_queenside_castle) [[unlikely]] {
          callback(create_move(king_square, C1, QUEEN_CASTLE_FLAG, King));
        }
      }
      else {
        can_kingside_castle = (game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) != 0 &&
                              bitboard_is_empty(occupied_squares & BLACK_KINGSIDE_CASTLE_PATH) &&
                              bitboard_is_empty(king_danger_squares & BLACK_KINGSIDE_CASTLE_PATH);

        can_queenside_castle = (game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) != 0 &&
                               bitboard_is_empty(occupied_squares & BLACK_QUEENSIDE_CASTLE_PATH) &&
                               bitboard_is_empty(king_danger_squares & BLACK_QUEENSIDE_CASTLE_SAFETY_REQ);

        if (can_kingside_castle) [[unlikely]] {
          callback(create_move(king_square, G8, KING_CASTLE_FLAG, King));
        }

        if (can_queenside_castle) [[unlikely]] {
          callback(create_move(king_square, C8, QUEEN_CASTLE_FLAG, King));
        }
      }
    }
  }
}

template <Color FRIENDLY_COLOR, MoveGenFlags FLAGS = MoveGenFlags{}>
KAIROS_FORCE_INLINE void generate_moves_internal(const Game& game, MoveBuffer& moves)
{
  moves.clear();
  generate_moves_internal<FRIENDLY_COLOR, FLAGS>(game, [&](Move move) { moves.append(move); });
}

template <MoveGenFlags FLAGS = MoveGenFlags{}>
KAIROS_FORCE_INLINE void generate_moves(const Game& game, MoveBuffer& moves)
{
  if (game.to_move == Color::White) {
    generate_moves_internal<Color::White, FLAGS>(game, moves);
  }
  else {
    generate_moves_internal<Color::Black, FLAGS>(game, moves);
  }
}

template <MoveGenFlags FLAGS = MoveGenFlags{}, typename MoveCallback>
KAIROS_FORCE_INLINE void generate_moves(const Game& game, MoveCallback&& callback)
{
  if (game.to_move == Color::White) {
    generate_moves_internal<Color::White, FLAGS>(game, std::forward<MoveCallback>(callback));
  }
  else {
    generate_moves_internal<Color::Black, FLAGS>(game, std::forward<MoveCallback>(callback));
  }
}

inline void debug_print_movegen(const Game& game)
{
  MoveBuffer moves;
  generate_moves(game, moves);

  for (const Move move : moves) {
    const std::string uci = move_to_uci(move);
    std::puts(uci.c_str());
  }
}

template <bool UPDATE_HASH = true>
bool make_moves_uci(
  Game& game, std::vector<std::string>::const_iterator moves_begin, std::vector<std::string>::const_iterator moves_end)
{
  MoveBuffer moves;

  for (auto it = moves_begin; it != moves_end; ++it) {
    generate_moves(game, moves);

    const std::optional<Move> move = detail::move_from_uci(moves, *it);
    if (!move.has_value()) {
      return false;
    }

    make_move<UPDATE_HASH>(game, *move);
  }

  return true;
}

} // namespace kairos::engine
