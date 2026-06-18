#ifndef KAIROS_ENABLE_LOGGING
#  define KAIROS_ENABLE_LOGGING 0
#endif

#include "notation.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <string_view>

namespace kairos::engine {
namespace {

inline constexpr std::string_view STARTING_FEN =
  "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

inline constexpr std::string_view EMPTY_FEN = "8/8/8/8/8/8/8/8 w - - 0 1";

inline constexpr std::string_view COMPLEX_FEN =
  "r3k2r/pppq1ppp/2npbn2/3Np3/2B1P3/2N2Q2/PPP2PPP/R3K2R w KQkq - 4 10";

inline constexpr std::optional<Game> COMPTIME_STARTING_GAME = game_from_fen(STARTING_FEN);

static_assert(COMPTIME_STARTING_GAME.has_value());

inline constexpr Game COMPTIME_STARTING_POSITION = *COMPTIME_STARTING_GAME;

static_assert(COMPTIME_STARTING_POSITION.to_move == Color::White);
static_assert(COMPTIME_STARTING_POSITION.castling_rights ==
              (CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE |
                CASTLE_RIGHTS_BLACK_KINGSIDE | CASTLE_RIGHTS_BLACK_QUEENSIDE));

[[nodiscard]] Game require_game(std::string_view fen)
{
  std::optional<Game> parsed = game_from_fen(fen);
  DOCTEST_REQUIRE(parsed.has_value());
  return *parsed;
}

void check_invalid_fen(std::string_view fen)
{
  DOCTEST_CHECK_FALSE(game_from_fen(fen).has_value());
}

void check_piece(const Game& game, Square sq, Color color, PieceType type)
{
  const std::optional<Piece> piece = get_piece_at(game.board, sq);

  DOCTEST_REQUIRE(piece.has_value());
  DOCTEST_CHECK(piece->color == color);
  DOCTEST_CHECK(piece->type == type);
}

} // namespace

// =============================================================================
// Internal notation helpers
// =============================================================================

DOCTEST_TEST_CASE("notation internal digit_char maps 0 through 9")
{
  for (std::size_t i = 0; i < 10; ++i) {
    DOCTEST_CHECK(internal::digit_char(i) == static_cast<char>('0' + static_cast<int>(i)));
  }
}

DOCTEST_TEST_CASE("notation internal ascii helpers are ascii-only")
{
  static_assert(internal::is_ascii_upper('A'));
  static_assert(internal::is_ascii_upper('Z'));
  static_assert(!internal::is_ascii_upper('a'));
  static_assert(!internal::is_ascii_upper('0'));

  static_assert(internal::ascii_tolower('A') == 'a');
  static_assert(internal::ascii_tolower('Z') == 'z');
  static_assert(internal::ascii_tolower('a') == 'a');
  static_assert(internal::ascii_tolower('1') == '1');

  static_assert(internal::ascii_toupper('a') == 'A');
  static_assert(internal::ascii_toupper('z') == 'Z');
  static_assert(internal::ascii_toupper('A') == 'A');
  static_assert(internal::ascii_toupper('1') == '1');
}

DOCTEST_TEST_CASE("notation internal parse_uint parses unsigned decimal values")
{
  U32 value32 = 0;

  DOCTEST_CHECK(internal::parse_uint("0", value32));
  DOCTEST_CHECK(value32 == 0);

  DOCTEST_CHECK(internal::parse_uint("12345", value32));
  DOCTEST_CHECK(value32 == 12345);

  U8 value8 = 0;

  DOCTEST_CHECK(internal::parse_uint("255", value8));
  DOCTEST_CHECK(static_cast<int>(value8) == 255);

  DOCTEST_CHECK_FALSE(internal::parse_uint("", value32));
  DOCTEST_CHECK_FALSE(internal::parse_uint("12x", value32));
  DOCTEST_CHECK_FALSE(internal::parse_uint("-1", value32));
  DOCTEST_CHECK_FALSE(internal::parse_uint("256", value8));
}

DOCTEST_TEST_CASE("notation internal FenFields strict splitter accepts 4 or 6 fields")
{
  {
    constexpr internal::FenFields fields =
      internal::split_fen_fields_strict("8/8/8/8/8/8/8/8 w - -");

    static_assert(fields.count == 4);
    static_assert(fields.valid_field_count());
    static_assert(fields[0] == std::string_view{"8/8/8/8/8/8/8/8"});
    static_assert(fields[1] == std::string_view{"w"});
    static_assert(fields[2] == std::string_view{"-"});
    static_assert(fields[3] == std::string_view{"-"});
  }

  {
    constexpr internal::FenFields fields =
      internal::split_fen_fields_strict("8/8/8/8/8/8/8/8 b Kq e3 17 42");

    static_assert(fields.count == 6);
    static_assert(fields.valid_field_count());
    static_assert(fields[0] == std::string_view{"8/8/8/8/8/8/8/8"});
    static_assert(fields[1] == std::string_view{"b"});
    static_assert(fields[2] == std::string_view{"Kq"});
    static_assert(fields[3] == std::string_view{"e3"});
    static_assert(fields[4] == std::string_view{"17"});
    static_assert(fields[5] == std::string_view{"42"});
  }
}

DOCTEST_TEST_CASE(
  "notation internal FenFields strict splitter rejects empty fields and wrong counts")
{
  {
    constexpr internal::FenFields fields = internal::split_fen_fields_strict("");

    static_assert(fields.count == 0);
    static_assert(!fields.valid_field_count());
  }

  {
    constexpr internal::FenFields fields =
      internal::split_fen_fields_strict("8/8/8/8/8/8/8/8  w - - 0 1");

    static_assert(!fields.valid_field_count());
  }

  {
    constexpr internal::FenFields fields =
      internal::split_fen_fields_strict("8/8/8/8/8/8/8/8 w - - 0");

    static_assert(fields.count == 5);
    static_assert(!fields.valid_field_count());
  }

  {
    constexpr internal::FenFields fields =
      internal::split_fen_fields_strict("8/8/8/8/8/8/8/8 w - - 0 1 extra");

    static_assert(!fields.valid_field_count());
  }
}

DOCTEST_TEST_CASE("notation internal FEN piece helpers recognize legal FEN pieces")
{
  static_assert(internal::is_fen_piece_char('P'));
  static_assert(internal::is_fen_piece_char('N'));
  static_assert(internal::is_fen_piece_char('B'));
  static_assert(internal::is_fen_piece_char('R'));
  static_assert(internal::is_fen_piece_char('Q'));
  static_assert(internal::is_fen_piece_char('K'));

  static_assert(internal::is_fen_piece_char('p'));
  static_assert(internal::is_fen_piece_char('n'));
  static_assert(internal::is_fen_piece_char('b'));
  static_assert(internal::is_fen_piece_char('r'));
  static_assert(internal::is_fen_piece_char('q'));
  static_assert(internal::is_fen_piece_char('k'));

  static_assert(!internal::is_fen_piece_char('x'));
  static_assert(!internal::is_fen_piece_char('1'));
  static_assert(!internal::is_fen_piece_char('/'));

  static_assert(internal::fen_piece_type('P') == PieceType::Pawn);
  static_assert(internal::fen_piece_type('n') == PieceType::Knight);
  static_assert(internal::fen_piece_type('B') == PieceType::Bishop);
  static_assert(internal::fen_piece_type('r') == PieceType::Rook);
  static_assert(internal::fen_piece_type('Q') == PieceType::Queen);
  static_assert(internal::fen_piece_type('k') == PieceType::King);
}

// =============================================================================
// Square algebraic notation
// =============================================================================

DOCTEST_TEST_CASE("square_to_algebraic maps square constants")
{
  static_assert(square_to_algebraic(H1) == std::string_view{"h1"});
  static_assert(square_to_algebraic(G1) == std::string_view{"g1"});
  static_assert(square_to_algebraic(A1) == std::string_view{"a1"});

  static_assert(square_to_algebraic(H8) == std::string_view{"h8"});
  static_assert(square_to_algebraic(A8) == std::string_view{"a8"});

  static_assert(square_to_algebraic(E4) == std::string_view{"e4"});

  DOCTEST_CHECK(square_to_algebraic(H1) == std::string_view{"h1"});
  DOCTEST_CHECK(square_to_algebraic(A8) == std::string_view{"a8"});
  DOCTEST_CHECK(square_to_algebraic(E4) == std::string_view{"e4"});
}

DOCTEST_TEST_CASE("square_from_algebraic maps algebraic strings")
{
  static_assert(square_from_algebraic("h1").has_value());
  static_assert(*square_from_algebraic("h1") == H1);

  static_assert(square_from_algebraic("a1").has_value());
  static_assert(*square_from_algebraic("a1") == A1);

  static_assert(square_from_algebraic("h8").has_value());
  static_assert(*square_from_algebraic("h8") == H8);

  static_assert(square_from_algebraic("a8").has_value());
  static_assert(*square_from_algebraic("a8") == A8);

  static_assert(square_from_algebraic("e4").has_value());
  static_assert(*square_from_algebraic("e4") == E4);

  static_assert(!square_from_algebraic("").has_value());
  static_assert(!square_from_algebraic("e").has_value());
  static_assert(!square_from_algebraic("e44").has_value());
  static_assert(!square_from_algebraic("i4").has_value());
  static_assert(!square_from_algebraic("e9").has_value());
  static_assert(!square_from_algebraic("E4").has_value());
}

DOCTEST_TEST_CASE("square algebraic conversion roundtrips every square")
{
  for (Square sq = 0; sq < 64; ++sq) {
    const std::string_view algebraic = square_to_algebraic(sq);
    const MaybeSquare      parsed    = square_from_algebraic(algebraic);

    DOCTEST_REQUIRE(parsed.has_value());
    DOCTEST_CHECK(*parsed == sq);
  }
}

// =============================================================================
// FEN parsing
// =============================================================================

DOCTEST_TEST_CASE("game_from_fen parses the starting position")
{
  const Game game = require_game(STARTING_FEN);

  DOCTEST_CHECK(board_is_valid(game.board));
  DOCTEST_CHECK(game.to_move == Color::White);
  DOCTEST_CHECK(
    game.castling_rights == (CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE |
                              CASTLE_RIGHTS_BLACK_KINGSIDE | CASTLE_RIGHTS_BLACK_QUEENSIDE));
  DOCTEST_CHECK_FALSE(game.ep_square.has_value());
  DOCTEST_CHECK(game.halfmove_clock == 0);
  DOCTEST_CHECK(game.fullmoves == 1);
  DOCTEST_CHECK(game.hash == create_game_hash(game));

  DOCTEST_CHECK(bitboard_popcount(get_occupied(game.board, Color::White)) == 16);
  DOCTEST_CHECK(bitboard_popcount(get_occupied(game.board, Color::Black)) == 16);

  DOCTEST_CHECK(get_pieces(game.board, PieceType::Pawn, Color::White) ==
                set_bits(A2, B2, C2, D2, E2, F2, G2, H2));
  DOCTEST_CHECK(get_pieces(game.board, PieceType::Pawn, Color::Black) ==
                set_bits(A7, B7, C7, D7, E7, F7, G7, H7));

  check_piece(game, A1, Color::White, PieceType::Rook);
  check_piece(game, B1, Color::White, PieceType::Knight);
  check_piece(game, C1, Color::White, PieceType::Bishop);
  check_piece(game, D1, Color::White, PieceType::Queen);
  check_piece(game, E1, Color::White, PieceType::King);
  check_piece(game, F1, Color::White, PieceType::Bishop);
  check_piece(game, G1, Color::White, PieceType::Knight);
  check_piece(game, H1, Color::White, PieceType::Rook);

  check_piece(game, A8, Color::Black, PieceType::Rook);
  check_piece(game, B8, Color::Black, PieceType::Knight);
  check_piece(game, C8, Color::Black, PieceType::Bishop);
  check_piece(game, D8, Color::Black, PieceType::Queen);
  check_piece(game, E8, Color::Black, PieceType::King);
  check_piece(game, F8, Color::Black, PieceType::Bishop);
  check_piece(game, G8, Color::Black, PieceType::Knight);
  check_piece(game, H8, Color::Black, PieceType::Rook);
}

DOCTEST_TEST_CASE("game_from_fen parses an empty board")
{
  const Game game = require_game(EMPTY_FEN);

  DOCTEST_CHECK(board_is_valid(game.board));
  DOCTEST_CHECK(game.to_move == Color::White);
  DOCTEST_CHECK(game.castling_rights == 0);
  DOCTEST_CHECK_FALSE(game.ep_square.has_value());
  DOCTEST_CHECK(game.halfmove_clock == 0);
  DOCTEST_CHECK(game.fullmoves == 1);

  DOCTEST_CHECK(get_occupied(game.board, Color::White) == BITBOARD_EMPTY);
  DOCTEST_CHECK(get_occupied(game.board, Color::Black) == BITBOARD_EMPTY);
}

DOCTEST_TEST_CASE("game_from_fen accepts four-field FEN and defaults move counters")
{
  const Game game = require_game("8/8/8/8/8/8/8/8 b - -");

  DOCTEST_CHECK(game.to_move == Color::Black);
  DOCTEST_CHECK(game.castling_rights == 0);
  DOCTEST_CHECK_FALSE(game.ep_square.has_value());
  DOCTEST_CHECK(game.halfmove_clock == 0);
  DOCTEST_CHECK(game.fullmoves == 1);

  DOCTEST_CHECK(game_to_fen(game) == std::string{"8/8/8/8/8/8/8/8 b - - 0 1"});
}

DOCTEST_TEST_CASE("game_from_fen parses castling rights")
{
  {
    const Game game = require_game("8/8/8/8/8/8/8/8 w KQkq - 0 1");

    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) != 0);
    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) != 0);
    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) != 0);
    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) != 0);
  }

  {
    const Game game = require_game("8/8/8/8/8/8/8/8 w Kq - 0 1");

    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) != 0);
    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) == 0);
    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) == 0);
    DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) != 0);
  }
}

DOCTEST_TEST_CASE("game_from_fen parses en-passant target squares using side-to-move rank rules")
{
  {
    const Game game = require_game("8/8/8/8/8/8/8/8 w - e6 0 1");

    DOCTEST_REQUIRE(game.ep_square.has_value());
    DOCTEST_CHECK(*game.ep_square == E6);
  }

  {
    const Game game = require_game("8/8/8/8/8/8/8/8 b - e3 0 1");

    DOCTEST_REQUIRE(game.ep_square.has_value());
    DOCTEST_CHECK(*game.ep_square == E3);
  }

  DOCTEST_CHECK_FALSE(game_from_fen("8/8/8/8/8/8/8/8 w - e3 0 1").has_value());
  DOCTEST_CHECK_FALSE(game_from_fen("8/8/8/8/8/8/8/8 b - e6 0 1").has_value());
}

DOCTEST_TEST_CASE("game_from_fen parses complex legal-looking placement")
{
  const Game game = require_game(COMPLEX_FEN);

  DOCTEST_CHECK(board_is_valid(game.board));
  DOCTEST_CHECK(game.to_move == Color::White);
  DOCTEST_CHECK(
    game.castling_rights == (CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE |
                              CASTLE_RIGHTS_BLACK_KINGSIDE | CASTLE_RIGHTS_BLACK_QUEENSIDE));
  DOCTEST_CHECK_FALSE(game.ep_square.has_value());
  DOCTEST_CHECK(game.halfmove_clock == 4);
  DOCTEST_CHECK(game.fullmoves == 10);

  check_piece(game, E1, Color::White, PieceType::King);
  check_piece(game, E8, Color::Black, PieceType::King);
  check_piece(game, D5, Color::White, PieceType::Knight);
  check_piece(game, D7, Color::Black, PieceType::Queen);
  check_piece(game, F3, Color::White, PieceType::Queen);
  check_piece(game, F6, Color::Black, PieceType::Knight);
}

// =============================================================================
// Invalid FEN rejection
// =============================================================================

DOCTEST_TEST_CASE("game_from_fen rejects invalid field counts and whitespace")
{
  check_invalid_fen("");
  check_invalid_fen("8/8/8/8/8/8/8/8 w -");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - 0");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - 0 1 extra");
  check_invalid_fen("8/8/8/8/8/8/8/8  w - - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w  -  - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - 0 1 ");
}

DOCTEST_TEST_CASE("game_from_fen rejects invalid board layouts")
{
  check_invalid_fen("8/8/8/8/8/8/8 w - - 0 1");     // seven ranks
  check_invalid_fen("8/8/8/8/8/8/8/8/8 w - - 0 1"); // nine ranks
  check_invalid_fen("7/8/8/8/8/8/8/8 w - - 0 1");   // rank too short
  check_invalid_fen("9/8/8/8/8/8/8/8 w - - 0 1");   // invalid digit
  check_invalid_fen("0/8/8/8/8/8/8/8 w - - 0 1");   // invalid digit
  check_invalid_fen("8P/8/8/8/8/8/8/8 w - - 0 1");  // rank too wide
  check_invalid_fen("8//8/8/8/8/8/8/8 w - - 0 1");  // empty rank
  check_invalid_fen("8/8/8/8/8/8/8/ w - - 0 1");    // trailing slash
  check_invalid_fen("8/8/8/8/8/8/8/X w - - 0 1");   // invalid piece
}

DOCTEST_TEST_CASE("game_from_fen rejects invalid active color")
{
  check_invalid_fen("8/8/8/8/8/8/8/8 x - - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 white - - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 W - - 0 1");
}

DOCTEST_TEST_CASE("game_from_fen rejects invalid castling fields")
{
  check_invalid_fen("8/8/8/8/8/8/8/8 w KK - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w KQK - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w qq - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w KQkqx - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w A - 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w -K - 0 1");
}

DOCTEST_TEST_CASE("game_from_fen rejects invalid en-passant fields")
{
  check_invalid_fen("8/8/8/8/8/8/8/8 w - e 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - e33 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - i6 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - e9 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - E6 0 1");

  check_invalid_fen("8/8/8/8/8/8/8/8 w - e4 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - e3 0 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 b - e6 0 1");
}

DOCTEST_TEST_CASE("game_from_fen rejects invalid move counters")
{
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - x 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - -1 1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - 0 x");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - 0 -1");
  check_invalid_fen("8/8/8/8/8/8/8/8 w - - 0 0");
}

// =============================================================================
// FEN formatting / roundtrip
// =============================================================================

DOCTEST_TEST_CASE("game_to_fen roundtrips canonical FEN strings")
{
  {
    const Game game = require_game(STARTING_FEN);
    DOCTEST_CHECK(game_to_fen(game) == std::string{STARTING_FEN});
  }

  {
    const Game game = require_game(EMPTY_FEN);
    DOCTEST_CHECK(game_to_fen(game) == std::string{EMPTY_FEN});
  }

  {
    const Game game = require_game(COMPLEX_FEN);
    DOCTEST_CHECK(game_to_fen(game) == std::string{COMPLEX_FEN});
  }

  {
    constexpr std::string_view fen  = "8/8/8/8/8/8/8/8 w - e6 12 34";
    const Game                 game = require_game(fen);
    DOCTEST_CHECK(game_to_fen(game) == std::string{fen});
  }

  {
    constexpr std::string_view fen  = "8/8/8/8/8/8/8/8 b - e3 12 34";
    const Game                 game = require_game(fen);
    DOCTEST_CHECK(game_to_fen(game) == std::string{fen});
  }
}

DOCTEST_TEST_CASE("game_to_fen emits canonical castling-right order")
{
  const Game game = require_game("8/8/8/8/8/8/8/8 w qK - 0 1");

  DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) != 0);
  DOCTEST_CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) != 0);
  DOCTEST_CHECK(game_to_fen(game) == std::string{"8/8/8/8/8/8/8/8 w Kq - 0 1"});
}

// =============================================================================
// UCI move notation
// =============================================================================

DOCTEST_TEST_CASE("move_to_uci formats normal coordinate moves")
{
  DOCTEST_CHECK(move_to_uci(create_move(E2, E4, QUIET_FLAG, PieceType::Pawn)) == "e2e4");
  DOCTEST_CHECK(move_to_uci(create_move(G1, F3, QUIET_FLAG, PieceType::Knight)) == "g1f3");
  DOCTEST_CHECK(move_to_uci(create_move(E1, G1, KING_CASTLE_FLAG, PieceType::King)) == "e1g1");
  DOCTEST_CHECK(move_to_uci(create_move(E8, C8, QUEEN_CASTLE_FLAG, PieceType::King)) == "e8c8");
}

DOCTEST_TEST_CASE("move_to_uci formats non-capture promotions")
{
  DOCTEST_CHECK(move_to_uci(create_move(A7, A8, QUEEN_PROMO_FLAG, PieceType::Pawn)) == "a7a8q");
  DOCTEST_CHECK(move_to_uci(create_move(B7, B8, ROOK_PROMO_FLAG, PieceType::Pawn)) == "b7b8r");
  DOCTEST_CHECK(move_to_uci(create_move(C7, C8, BISHOP_PROMO_FLAG, PieceType::Pawn)) == "c7c8b");
  DOCTEST_CHECK(move_to_uci(create_move(D7, D8, KNIGHT_PROMO_FLAG, PieceType::Pawn)) == "d7d8n");
}

DOCTEST_TEST_CASE("move_to_uci formats capture promotions")
{
  DOCTEST_CHECK(
    move_to_uci(create_capture_move(
      A7, B8, QUEEN_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Knight)) == "a7b8q");

  DOCTEST_CHECK(move_to_uci(create_capture_move(
                  B7, A8, ROOK_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Rook)) == "b7a8r");

  DOCTEST_CHECK(
    move_to_uci(create_capture_move(
      C7, D8, BISHOP_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Queen)) == "c7d8b");

  DOCTEST_CHECK(
    move_to_uci(create_capture_move(
      D7, E8, KNIGHT_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Bishop)) == "d7e8n");
}

} // namespace kairos::engine
