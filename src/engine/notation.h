#pragma once

#include "game.h"
#include "log.h"

#include <array>
#include <cassert>
#include <charconv>
#include <concepts>
#include <optional>
#include <string_view>

namespace kairos::engine {

// =============================================================================
// Square algebraic notation
// =============================================================================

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

[[nodiscard]] constexpr KAIROS_FORCE_INLINE std::string_view square_to_algebraic(Square sq) noexcept
{
  assert(is_valid_square(sq));

  const auto& name = SQUARE_NAMES[static_cast<std::size_t>(sq)];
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

struct FenFields {
  std::array<std::string_view, 6> fields{};
  std::size_t                     count = 0;

  [[nodiscard]] constexpr std::string_view operator[](std::size_t idx) const noexcept
  {
    assert(idx < count);
    return fields[idx];
  }

  [[nodiscard]] constexpr bool has_fullmove_fields() const noexcept { return count == 6; }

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

template <std::integral T>
[[nodiscard]] constexpr bool parse_int(std::string_view text, T& out) noexcept
{
  T value{};

  const char* first = text.data();
  const char* last  = text.data() + text.size();

  const auto [ptr, ec] = std::from_chars(first, last, value, 10);

  if (ec != std::errc{} || ptr != last) {
    return false;
  }

  out = value;
  return true;
}

[[nodiscard]] constexpr bool is_ascii_alpha(char c) noexcept
{
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

[[nodiscard]] constexpr bool is_ascii_digit(char c) noexcept
{
  return c >= '0' && c <= '9';
}

[[nodiscard]] constexpr bool is_ascii_lower(char c) noexcept
{
  return c >= 'a' && c <= 'z';
}

[[nodiscard]] constexpr bool is_ascii_upper(char c) noexcept
{
  return c >= 'A' && c <= 'Z';
}

[[nodiscard]] constexpr char ascii_tolower(char c) noexcept
{
  if (c >= 'A' && c <= 'Z') {
    return static_cast<char>(c + ('a' - 'A'));
  }

  return c;
}

[[nodiscard]] constexpr char ascii_toupper(char c) noexcept
{
  if (c >= 'a' && c <= 'z') {
    return static_cast<char>(c - ('a' - 'A'));
  }

  return c;
}

[[nodiscard]] constexpr std::optional<Game> game_from_fen(std::string_view fen) noexcept
{
  if (fen.length() == 0) [[unlikely]] {
    KAIROS_LOG_WARN("Passed empty FEN string to Game::create.");
    return {};
  }
  else if (fen.length() > 92) [[unlikely]] {
    KAIROS_LOG_WARN("Passed invalid FEN string that was too long to Game::create.");
    return {};
  }

  const FenFields fen_pieces = split_fen_fields_strict(fen);
  // We consider a FEN string valid even if it doesn't specify half and/or full move counts,
  // in which case they are set to 0 and 1 respectively, as at the start of a game.
  if (!fen_pieces.valid_field_count()) {
    KAIROS_LOG_WARN("Invalid FEN string with wrong number of whitespaces");
    return {};
  }

  Game game;

  Square current_square   = 63;
  auto   decrement_square = [&](Square n) -> void {
    if (current_square >= n) [[likely]] {
      current_square -= n;
    }
    else [[unlikely]] {
      current_square = 0;
    }
  };

  auto add_piece = [&](PieceType ptype, Color col) {
    const Bitboard bitrep = square_bitrep(current_square);
    get_pieces_mut(game.board, ptype, col) |= bitrep;
    get_occupied_mut(game.board, col) |= bitrep;
    decrement_square(1);
  };

  using enum PieceType;

  // Piece Locations
  for (const char ch : fen_pieces[0]) {
    if (is_ascii_alpha(ch)) {
      const Color col = (is_ascii_upper(ch)) ? Color::White : Color::Black;
      switch (ascii_tolower(ch)) {
        case 'p': {
          add_piece(Pawn, col);
          break;
        }
        case 'n': {
          add_piece(Knight, col);
          break;
        }
        case 'b': {
          add_piece(Bishop, col);
          break;
        }
        case 'r': {
          add_piece(Rook, col);
          break;
        }
        case 'q': {
          add_piece(Queen, col);
          break;
        }
        case 'k': {
          add_piece(King, col);
          break;
        }
        default: {
          KAIROS_LOG_WARN("invalid FEN string");
          return {};
        }
      }
    }
    else if (is_ascii_digit(ch)) {
      decrement_square(static_cast<Square>(ch) - static_cast<Square>('0'));
    }
    else if (ch == '/') {
      continue;
    }
    else [[unlikely]] {
      KAIROS_LOG_WARN("Invalid character encountered in FEN board representation.");
      return {};
    }
  }

  std::string_view fen_color = fen_pieces[1];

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

  std::string_view fen_castle = fen_pieces[2];

  if (fen_castle == "-") {
    game.castling_rights = 0;
  }
  else {
    for (const char ch : fen_castle) {
      switch (ch) {
        case 'K': {
          game.castling_rights |= CASTLE_RIGHTS_WHITE_KINGSIDE;
          break;
        }
        case 'Q': {
          game.castling_rights |= CASTLE_RIGHTS_WHITE_QUEENSIDE;
          break;
        }
        case 'k': {
          game.castling_rights |= CASTLE_RIGHTS_BLACK_KINGSIDE;
          break;
        }
        case 'q': {
          game.castling_rights |= CASTLE_RIGHTS_BLACK_QUEENSIDE;
          break;
        }
        default:
          [[unlikely]]
          {
            KAIROS_LOG_WARN("Invalid FEN castling rights string (should be combination of K,Q,k,q "
                            "characters).");
            return {};
          }
      }
    }
  }

  auto fen_ep = fen_pieces[3];

  if (fen_ep != "-") [[unlikely]] {
    if (fen_ep.length() != 2) {
      KAIROS_LOG_WARN("Invalid FEN en passant target square string.");
      return {};
    }

    if (MaybeSquare sq = square_from_algebraic(fen_ep); sq.has_value()) {
      game.ep_square = sq;
    }
    else {
      KAIROS_LOG_WARN("Couldn't convert En Passant target square from algebraic notation.");
      return {};
    }
  }

  if (fen_pieces.count >= 5) [[likely]] {
    if (!parse_int(fen_pieces[4], game.halfmove_clock)) {
      KAIROS_LOG_WARN("Invalid half move clock");
      return {};
    }
  }
  else [[unlikely]] {
    game.halfmove_clock = 0;
  }

  if (fen_pieces.count >= 6) [[likely]] {
    if (!parse_int(fen_pieces[5], game.fullmoves) || game.fullmoves == 0) {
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

[[nodiscard]] std::string game_to_fen(const Game& game) noexcept
{
  std::string fen;
  fen.reserve(92);

  int empty_tally = 0;

  for (Square sq = 63; sq >= 0; sq--) {
    const bool wrapped_across_row = sq % 8 == 7;

    const std::optional<Piece> maybe_piece = get_piece_at(game.board, sq);

    if ((maybe_piece.has_value() || wrapped_across_row) && empty_tally > 0) {
      assert(empty_tally >= 1 && empty_tally <= 8);
      fen.push_back(static_cast<char>('0' + empty_tally));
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
        letter = ascii_toupper(letter);
      }

      fen.push_back(letter);
    }
    else {
      empty_tally++;
    }
  }

  if (empty_tally > 0) {
    assert(empty_tally >= 1 && empty_tally <= 8);
    fen.push_back(static_cast<char>('0' + empty_tally));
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

} // namespace kairos::engine
