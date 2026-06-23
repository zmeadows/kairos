#include "notation.h"

namespace kairos::engine {

[[nodiscard]] std::string game_to_fen(const Game& game)
{
  std::string fen;
  fen.reserve(92);

  int empty_tally = 0;

  for (Square sq = 63; sq >= 0; --sq) {
    const bool wrapped_across_row = sq % 8 == 7;

    const std::optional<Piece> maybe_piece = get_piece_at(game.board, sq);

    if ((maybe_piece.has_value() || wrapped_across_row) && empty_tally > 0) {
      assert(empty_tally >= 1 && empty_tally <= 8);
      fen.push_back(internal::digit_char(empty_tally));
      empty_tally = 0;
    }

    if (wrapped_across_row && sq < 63) {
      fen.push_back('/');
    }

    if (maybe_piece.has_value()) {
      const Piece& piece = *maybe_piece;

      char letter;
      switch (piece.type) {
        case PieceType::Pawn: {
          letter = 'p';
          break;
        }
        case PieceType::Knight: {
          letter = 'n';
          break;
        }
        case PieceType::Bishop: {
          letter = 'b';
          break;
        }
        case PieceType::Rook: {
          letter = 'r';
          break;
        }
        case PieceType::Queen: {
          letter = 'q';
          break;
        }
        case PieceType::King: {
          letter = 'k';
          break;
        }
      }

      if (piece.color == Color::White) {
        letter = internal::ascii_toupper(letter);
      }

      fen.push_back(letter);
    }
    else {
      empty_tally++;
    }
  }

  if (empty_tally > 0) {
    assert(empty_tally >= 1 && empty_tally <= 8);
    fen.push_back(internal::digit_char(empty_tally));
  }

  if (game.to_move == Color::White) {
    fen += " w ";
  }
  else {
    fen += " b ";
  }

  if (game.castling_rights == 0) {
    fen += "- ";
  }
  else {
    if ((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) != 0) {
      fen.push_back('K');
    }
    if ((game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) != 0) {
      fen.push_back('Q');
    }
    if ((game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) != 0) {
      fen.push_back('k');
    }
    if ((game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) != 0) {
      fen.push_back('q');
    }
    fen.push_back(' ');
  }

  if (game.ep_square.has_value()) {
    fen += square_to_algebraic(*(game.ep_square));
  }
  else {
    fen.push_back('-');
  }

  fen.push_back(' ');
  fen += std::to_string(game.halfmove_clock);
  fen.push_back(' ');
  fen += std::to_string(game.fullmoves);

  return fen;
}

[[nodiscard]] std::string move_to_uci(Move m)
{
  const Square from = move_from_square(m);
  const Square to   = move_to_square(m);

  std::string alg_str;
  alg_str.reserve(5);

  alg_str += square_to_algebraic(from);
  alg_str += square_to_algebraic(to);

  switch (move_flag(m)) {
    case KNIGHT_PROMO_FLAG:
    case KNIGHT_PROMO_CAPTURE_FLAG:
      alg_str.push_back('n');
      break;
    case QUEEN_PROMO_FLAG:
    case QUEEN_PROMO_CAPTURE_FLAG:
      alg_str.push_back('q');
      break;
    case ROOK_PROMO_FLAG:
    case ROOK_PROMO_CAPTURE_FLAG:
      alg_str.push_back('r');
      break;
    case BISHOP_PROMO_FLAG:
    case BISHOP_PROMO_CAPTURE_FLAG:
      alg_str.push_back('b');
      break;
    default:
      break;
  }

  return alg_str;
}

} // namespace kairos::engine
