#pragma once

#include "compiler.h"
#include "game.h"
#include "log.h"
#include "move.h"

#include <array>
#include <cassert>
#include <concepts>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace kairos::engine::internal {

template <std::unsigned_integral T>
[[nodiscard]] constexpr bool parse_uint(std::string_view text, T& out) noexcept
{
  if (text.empty()) {
    return false;
  }

  U64 value = 0;

  for (const char ch : text) {
    if (ch < '0' || ch > '9') {
      return false;
    }

    value = (value * 10) + static_cast<U64>(ch - '0');

    if (value > static_cast<U64>(std::numeric_limits<T>::max())) {
      return false;
    }
  }

  out = static_cast<T>(value);
  return true;
}

inline constexpr char DIGITS[] = "0123456789"; // NOLINT

[[nodiscard]] constexpr KAIROS_FORCE_INLINE char digit_char(std::size_t value) noexcept
{
  assert(value <= 9);
  return DIGITS[value];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_ascii_upper(char c) noexcept
{
  return c >= 'A' && c <= 'Z';
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE char ascii_tolower(char c) noexcept
{
  if (c >= 'A' && c <= 'Z') {
    return static_cast<char>(c + ('a' - 'A'));
  }

  return c;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE char ascii_toupper(char c) noexcept
{
  if (c >= 'a' && c <= 'z') {
    return static_cast<char>(c - ('a' - 'A'));
  }

  return c;
}

inline constexpr std::array<std::array<char, 3>, 64> SQUARE_NAMES = [] {
  std::array<std::array<char, 3>, 64> names{};

  for (Square sq = 0; sq < 64; ++sq) {
    const I32 rank = sq >> 3;
    const I32 file = sq & 7;

    names[static_cast<std::size_t>(sq)] = {
      static_cast<char>('h' - file),
      static_cast<char>('1' + rank),
      '\0',
    };
  }

  return names;
}();

struct FenFields {
  std::array<std::string_view, 6> fields{};
  std::size_t                     count = 0;

  [[nodiscard]] constexpr std::string_view operator[](std::size_t idx) const noexcept
  {
    assert(idx < count);
    return fields[idx];
  }

  [[nodiscard]] constexpr bool valid_field_count() const noexcept
  {
    return count == 4 || count == 6;
  }
};

[[nodiscard]] constexpr FenFields split_fen_fields_strict(std::string_view fen) noexcept
{
  FenFields result{};

  if (fen.empty()) {
    return result;
  }

  while (true) {
    const std::size_t pos = fen.find(' ');

    const std::string_view field = pos == std::string_view::npos ? fen : fen.substr(0, pos);

    if (field.empty()) {
      result.count = result.fields.size() + 1;
      return result;
    }

    if (result.count >= result.fields.size()) {
      result.count = result.fields.size() + 1;
      return result;
    }

    result.fields[result.count] = field;
    ++result.count;

    if (pos == std::string_view::npos) {
      break;
    }

    fen.remove_prefix(pos + 1);
  }

  return result;
}

[[nodiscard]] constexpr bool is_fen_piece_char(char c) noexcept
{
  switch (c) {
    case 'P':
    case 'N':
    case 'B':
    case 'R':
    case 'Q':
    case 'K':
    case 'p':
    case 'n':
    case 'b':
    case 'r':
    case 'q':
    case 'k':
      return true;
    default:
      return false;
  }
}

[[nodiscard]] constexpr PieceType fen_piece_type(char c) noexcept
{
  switch (ascii_tolower(c)) {
    case 'p':
      return PieceType::Pawn;
    case 'n':
      return PieceType::Knight;
    case 'b':
      return PieceType::Bishop;
    case 'r':
      return PieceType::Rook;
    case 'q':
      return PieceType::Queen;
    case 'k':
      return PieceType::King;
    default:
      assert(false);
      return PieceType::Pawn;
  }
}

} // namespace kairos::engine::internal

namespace kairos::engine {

[[nodiscard]] constexpr KAIROS_FORCE_INLINE std::string_view square_to_algebraic(Square sq) noexcept
{
  assert(is_valid_square(sq));

  const auto& name = internal::SQUARE_NAMES[static_cast<std::size_t>(sq)];
  return std::string_view{name.data(), 2};
}

[[nodiscard]] constexpr MaybeSquare square_from_algebraic(std::string_view alg) noexcept
{
  if (alg.size() != 2) [[unlikely]] {
    return {};
  }

  const char file_ch = alg[0];
  const char rank_ch = alg[1];

  if (file_ch < 'a' || file_ch > 'h') [[unlikely]] {
    return {};
  }

  if (rank_ch < '1' || rank_ch > '8') [[unlikely]] {
    return {};
  }

  const I32 file = 'h' - file_ch; // h=0, g=1, ..., a=7
  const I32 rank = rank_ch - '1'; // 1=0, 2=1, ..., 8=7

  const Square sq = (rank * 8) + file;

  assert(is_valid_square(sq));
  return MaybeSquare{sq};
}

// TODO[@zmeadows][P0]: decide error handling strategy
[[nodiscard]] constexpr std::optional<Game> game_from_fen(std::string_view fen_str) noexcept
{
  if (fen_str.length() == 0) [[unlikely]] {
    KAIROS_LOG_WARN("Passed empty FEN string to Game::create.");
    return {};
  }
  else if (fen_str.length() > 92) [[unlikely]] {
    KAIROS_LOG_WARN("Passed invalid FEN string that was too long to Game::create.");
    return {};
  }

  const internal::FenFields fen = internal::split_fen_fields_strict(fen_str);
  // We consider a FEN string valid even if it doesn't specify half and/or full move counts,
  // in which case they are set to 0 and 1 respectively, as at the start of a game.
  if (!fen.valid_field_count()) {
    KAIROS_LOG_WARN("Invalid FEN string with wrong number of whitespaces");
    return {};
  }

  Game game{};

  {
    I32 rank = 7;
    I32 file = 0;

    for (const char ch : fen[0]) {
      if (ch == '/') {
        if (file != 8 || rank == 0) [[unlikely]] {
          KAIROS_LOG_WARN("Invalid FEN board rank layout.");
          return {};
        }

        --rank;
        file = 0;
        continue;
      }

      if (ch >= '1' && ch <= '8') {
        file += ch - '0';

        if (file > 8) [[unlikely]] {
          KAIROS_LOG_WARN("Invalid FEN board rank width.");
          return {};
        }

        continue;
      }

      if (!internal::is_fen_piece_char(ch)) [[unlikely]] {
        KAIROS_LOG_WARN("Invalid FEN piece character.");
        return {};
      }

      if (file >= 8) [[unlikely]] {
        KAIROS_LOG_WARN("Invalid FEN board rank width.");
        return {};
      }

      const Color     color      = internal::is_ascii_upper(ch) ? Color::White : Color::Black;
      const PieceType piece_type = internal::fen_piece_type(ch);
      const Square    sq         = (rank * 8) + (7 - file);

      const Bitboard bit = square_bitrep(sq);
      get_pieces_mut(game.board, piece_type, color) |= bit;
      get_occupied_mut(game.board, color) |= bit;

      ++file;
    }

    if (rank != 0 || file != 8) [[unlikely]] {
      KAIROS_LOG_WARN("Invalid FEN board layout.");
      return {};
    }
  }

  {
    std::string_view fen_color = fen[1];

    if (fen_color.length() != 1) [[unlikely]] {
      KAIROS_LOG_WARN("Invalid FEN color string length (should be 1).");
      return {};
    }

    switch (fen_color[0]) {
      case 'w': {
        game.to_move = Color::White;
        break;
      }
      case 'b': {
        game.to_move = Color::Black;
        break;
      }
      default:
        [[unlikely]]
        {
          KAIROS_LOG_WARN("Invalid FEN color string value (should be w or b).");
          return {};
        }
    }
  }

  {
    std::string_view fen_castle = fen[2];

    if (fen_castle == "-") {
      game.castling_rights = 0;
    }
    else if (fen_castle.empty() || fen_castle.size() > 4) [[unlikely]] {
      KAIROS_LOG_WARN("Invalid FEN castling rights length.");
      return {};
    }
    else {
      CastlingRights rights = 0;

      for (const char ch : fen_castle) {
        CastlingRights bit = 0;

        switch (ch) {
          case 'K':
            bit = CASTLE_RIGHTS_WHITE_KINGSIDE;
            break;
          case 'Q':
            bit = CASTLE_RIGHTS_WHITE_QUEENSIDE;
            break;
          case 'k':
            bit = CASTLE_RIGHTS_BLACK_KINGSIDE;
            break;
          case 'q':
            bit = CASTLE_RIGHTS_BLACK_QUEENSIDE;
            break;
          default:
            KAIROS_LOG_WARN("Invalid FEN castling rights.");
            return {};
        }

        if ((rights & bit) != 0) [[unlikely]] {
          KAIROS_LOG_WARN("Duplicate FEN castling right.");
          return {};
        }

        rights |= bit;
      }

      game.castling_rights = rights;
    }
  }

  {
    auto fen_ep = fen[3];

    if (fen_ep != "-") [[unlikely]] {
      if (fen_ep.length() != 2) {
        KAIROS_LOG_WARN("Invalid FEN en passant target square string.");
        return {};
      }

      if (MaybeSquare sq = square_from_algebraic(fen_ep); sq.has_value()) {
        const Square ep_sq = *sq;
        const I32    rank  = rank_of(ep_sq);

        if (game.to_move == Color::White && rank != 6) {
          return {};
        }

        if (game.to_move == Color::Black && rank != 3) {
          return {};
        }

        game.ep_square = sq;
      }
      else {
        KAIROS_LOG_WARN("Couldn't convert en-passant target square.");
        return {};
      }
    }
  }

  if (fen.count >= 5) [[likely]] {
    if (!internal::parse_uint(fen[4], game.halfmove_clock)) {
      KAIROS_LOG_WARN("Invalid half move clock");
      return {};
    }
  }
  else [[unlikely]] {
    game.halfmove_clock = 0;
  }

  if (fen.count >= 6) [[likely]] {
    if (!internal::parse_uint(fen[5], game.fullmoves) || game.fullmoves == 0) {
      KAIROS_LOG_WARN("Invalid full move clock");
      return {};
    }
  }
  else [[unlikely]] {
    game.fullmoves = 1;
  }

  game.hash = create_game_hash(game);

  return game;
}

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
