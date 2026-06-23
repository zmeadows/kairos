#pragma once

#include "bitboard.h"
#include "board.h"
#include "compiler.h"
#include "maybe.h"
#include "move.h"
#include "prelude.h"
#include "zobrist.h"

namespace kairos::engine {

struct Game {
  Board          board           = {BITBOARD_EMPTY};
  GameHash       hash            = 0;
  MaybeSquare    ep_square       = {}; // NOLINT
  Color          to_move         = Color::White;
  U16            fullmoves       = 0;
  U8             halfmove_clock  = 0;
  CastlingRights castling_rights = 0;

  bool operator==(const Game&) const = default;
};

static_assert(std::is_trivially_copyable_v<Game>);

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool should_hash_ep_square(const Game& game) noexcept
{
  if (!game.ep_square.has_value()) {
    return false;
  }

  const Square ep_sq = *game.ep_square;

  if (game.to_move == Color::White) {
    const Bitboard white_pawns = get_pieces(game.board, PieceType::Pawn, Color::White);
    const Bitboard attackers   = bitboard_shifted(square_bitrep(ep_sq), Direction::SouthEast) |
                                 bitboard_shifted(square_bitrep(ep_sq), Direction::SouthWest);

    return (white_pawns & attackers) != 0;
  }

  const Bitboard black_pawns = get_pieces(game.board, PieceType::Pawn, Color::Black);
  const Bitboard attackers   = bitboard_shifted(square_bitrep(ep_sq), Direction::NorthEast) |
                               bitboard_shifted(square_bitrep(ep_sq), Direction::NorthWest);

  return (black_pawns & attackers) != 0;
}

[[nodiscard]] constexpr GameHash create_game_hash(const Game& game) noexcept
{
  GameHash hash = 0;

  for (const Color color : COLORS) {
    for (const PieceType piece_type : PIECE_TYPES) {
      const Bitboard pieces = get_pieces(game.board, piece_type, color);

      for (Square sq = 0; sq < 64; ++sq) {
        if ((pieces & square_bitrep(sq)) != 0) {
          hash_update_piece_square(hash, color, piece_type, sq);
        }
      }
    }
  }

  hash_update_castling_rights(hash, game.castling_rights);

  if (should_hash_ep_square(game)) {
    hash_update_ep_square(hash, *game.ep_square);
  }

  if (game.to_move == Color::Black) {
    hash_update_color_to_move(hash);
  }

  return hash;
}

template <Color MOVING_COLOR, bool UPDATE_HASH>
void KAIROS_FLATTEN_CALLS make_move_internal(Game& game, Move move)
{
  using enum PieceType;

  // TODO[@zmeadows][P2]: only define these constants at the scope required?
  const U32    flag    = move_flag(move);
  const Square from_sq = move_from_square(move);
  const Square to_sq   = move_to_square(move);

  const Bitboard from_bit    = square_bitrep(from_sq);
  const Bitboard to_bit      = square_bitrep(to_sq);
  const Bitboard from_to_bit = from_bit | to_bit;

  const PieceType moved_ptype = moved_piece_type(move);

  [[maybe_unused]] const bool old_ep_square_hashable = should_hash_ep_square(game);

  auto cancel_castling_rights = [&](CastlingRights to_remove) {
    if constexpr (UPDATE_HASH) {
      hash_update_castling_rights(game.hash, game.castling_rights);
    }

    remove_castling_rights(game.castling_rights, to_remove);

    if constexpr (UPDATE_HASH) {
      hash_update_castling_rights(game.hash, game.castling_rights);
    }
  };

  if constexpr (UPDATE_HASH) {
    hash_update_piece_square(game.hash, MOVING_COLOR, moved_ptype, from_sq);
    hash_update_piece_square(game.hash, MOVING_COLOR, moved_ptype, to_sq);
  }

  get_pieces_mut(game.board, moved_ptype, MOVING_COLOR) ^= from_to_bit;
  get_occupied_mut(game.board, MOVING_COLOR) ^= from_to_bit;

  const bool is_capture = flag & 0b0100;
  if (is_capture) [[unlikely]] {
    const PieceType captured_ptype = captured_piece_type(move);

    Bitboard captured_bit;
    Square   captured_sq;

    if (flag != EP_CAPTURE_FLAG) [[likely]] {
      captured_bit = to_bit;
      captured_sq  = to_sq;
    }
    else {
      assert(game.ep_square.has_value() && "En Passant capture move attempted when Game has no ep_square.");

      if constexpr (MOVING_COLOR == Color::White) {
        captured_sq = (*game.ep_square) - 8;
      }
      else { // MOVING_COLOR == Color::Black
        captured_sq = (*game.ep_square) + 8;
      }
      captured_bit = square_bitrep(captured_sq);
    }

    get_pieces_mut(game.board, captured_ptype, !MOVING_COLOR) ^= captured_bit;
    get_occupied_mut(game.board, !MOVING_COLOR) ^= captured_bit;
    if constexpr (UPDATE_HASH) {
      hash_update_piece_square(game.hash, !MOVING_COLOR, captured_ptype, captured_sq);
    }

    // remove castling rights if rook captured
    if (captured_ptype == Rook) [[unlikely]] {
      if constexpr (MOVING_COLOR == Color::White) {
        if (to_sq == 56) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_BLACK_KINGSIDE);
        }
        else if (to_sq == 63) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_BLACK_QUEENSIDE);
        }
      }
      else { // MOVING_COLOR == Color::Black
        if (to_sq == 0) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_WHITE_KINGSIDE);
        }
        else if (to_sq == 7) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_WHITE_QUEENSIDE);
        }
      }
    }
  }

  // handle special cases, e.g. castling
  switch (moved_ptype) {
    case Pawn: {
      if (flag == DOUBLE_PAWN_PUSH_FLAG) {
        if constexpr (UPDATE_HASH) {
          if (old_ep_square_hashable) {
            hash_update_ep_square(game.hash, *game.ep_square);
          }
        }

        if constexpr (MOVING_COLOR == Color::White) {
          game.ep_square = to_sq - 8;
        }
        else {
          game.ep_square = to_sq + 8;
        }
      }
      else if (move_is_pawn_promotion(move)) [[unlikely]] {
        get_pieces_mut(game.board, Pawn, MOVING_COLOR) ^= to_bit;
        if constexpr (UPDATE_HASH) {
          hash_update_piece_square(game.hash, MOVING_COLOR, Pawn, to_sq);
        }

        if (flag == KNIGHT_PROMO_FLAG || flag == KNIGHT_PROMO_CAPTURE_FLAG) {
          get_pieces_mut(game.board, Knight, MOVING_COLOR) |= to_bit;
          if constexpr (UPDATE_HASH) {
            hash_update_piece_square(game.hash, MOVING_COLOR, Knight, to_sq);
          }
        }
        else if (flag == BISHOP_PROMO_FLAG || flag == BISHOP_PROMO_CAPTURE_FLAG) {
          get_pieces_mut(game.board, Bishop, MOVING_COLOR) |= to_bit;
          if constexpr (UPDATE_HASH) {
            hash_update_piece_square(game.hash, MOVING_COLOR, Bishop, to_sq);
          }
        }
        else if (flag == ROOK_PROMO_FLAG || flag == ROOK_PROMO_CAPTURE_FLAG) {
          get_pieces_mut(game.board, Rook, MOVING_COLOR) |= to_bit;
          if constexpr (UPDATE_HASH) {
            hash_update_piece_square(game.hash, MOVING_COLOR, Rook, to_sq);
          }
        }
        else if (flag == QUEEN_PROMO_FLAG || flag == QUEEN_PROMO_CAPTURE_FLAG) {
          get_pieces_mut(game.board, Queen, MOVING_COLOR) |= to_bit;
          if constexpr (UPDATE_HASH) {
            hash_update_piece_square(game.hash, MOVING_COLOR, Queen, to_sq);
          }
        }
      }

      break;
    }

    case Rook: {
      if constexpr (MOVING_COLOR == Color::White) {
        if (from_sq == H1) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_WHITE_KINGSIDE);
        }
        else if (from_sq == A1) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_WHITE_QUEENSIDE);
        }
      }
      else { // MOVING_COLOR == Color::Black
        if (from_sq == H8) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_BLACK_KINGSIDE);
        }
        else if (from_sq == A8) [[unlikely]] {
          cancel_castling_rights(CASTLE_RIGHTS_BLACK_QUEENSIDE);
        }
      }

      break;
    }

    case King: {
      if constexpr (MOVING_COLOR == Color::White) {
        cancel_castling_rights(CASTLE_RIGHTS_WHITE_KINGSIDE);
        cancel_castling_rights(CASTLE_RIGHTS_WHITE_QUEENSIDE);
      }
      else {
        cancel_castling_rights(CASTLE_RIGHTS_BLACK_KINGSIDE);
        cancel_castling_rights(CASTLE_RIGHTS_BLACK_QUEENSIDE);
      }

      if (flag == KING_CASTLE_FLAG || flag == QUEEN_CASTLE_FLAG) [[unlikely]] {
        Square rook_from_sq;
        Square rook_to_sq;

        if constexpr (MOVING_COLOR == Color::White) {
          if (flag == KING_CASTLE_FLAG) [[unlikely]] {
            assert(from_sq == E1);
            rook_from_sq = H1;
            rook_to_sq   = F1;
          }
          else if (flag == QUEEN_CASTLE_FLAG) [[unlikely]] {
            assert(from_sq == E1);
            rook_from_sq = A1;
            rook_to_sq   = D1;
          }
        }
        else {
          if (flag == KING_CASTLE_FLAG) [[unlikely]] {
            assert(from_sq == E8);
            rook_from_sq = H8;
            rook_to_sq   = F8;
          }
          else if (flag == QUEEN_CASTLE_FLAG) [[unlikely]] {
            assert(from_sq == E8);
            rook_from_sq = A8;
            rook_to_sq   = D8;
          }
        }

        const Bitboard rook_bit = square_bitrep(rook_from_sq) | square_bitrep(rook_to_sq);

        get_pieces_mut(game.board, Rook, MOVING_COLOR) ^= rook_bit;
        get_occupied_mut(game.board, MOVING_COLOR) ^= rook_bit;

        if constexpr (UPDATE_HASH) {
          hash_update_piece_square(game.hash, MOVING_COLOR, Rook, rook_from_sq);
          hash_update_piece_square(game.hash, MOVING_COLOR, Rook, rook_to_sq);
        }
      }

      break;
    }

    default: {
      break;
    }
  }

  if (game.ep_square.has_value() && flag != DOUBLE_PAWN_PUSH_FLAG) {
    if constexpr (UPDATE_HASH) {
      if (old_ep_square_hashable) {
        hash_update_ep_square(game.hash, *game.ep_square);
      }
    }

    game.ep_square.clear();
  }

  if (is_capture || moved_ptype == Pawn) {
    game.halfmove_clock = 0;
  }
  else {
    game.halfmove_clock++;
  }

  if constexpr (MOVING_COLOR == Color::Black) {
    game.fullmoves++;
  }

  game.to_move = !game.to_move;
  if constexpr (UPDATE_HASH) {
    hash_update_color_to_move(game.hash);

    if (flag == DOUBLE_PAWN_PUSH_FLAG && should_hash_ep_square(game)) {
      hash_update_ep_square(game.hash, *game.ep_square);
    }
  }
}

template <bool UPDATE_HASH>
KAIROS_FORCE_INLINE void make_move(Game& game, Move move)
{
  if (game.to_move == Color::White) {
    make_move_internal<Color::White, UPDATE_HASH>(game, move);
  }
  else {
    make_move_internal<Color::Black, UPDATE_HASH>(game, move);
  }
}

} // namespace kairos::engine
