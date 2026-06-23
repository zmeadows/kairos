#include "positions.h"

#include <doctest/doctest.h>

#include <array>
#include <string>
#include <string_view>

namespace kairos::engine {
namespace {

[[nodiscard]] constexpr bool has_piece(
  const Game& game, PieceType piece_type, Color color, Square sq) noexcept
{
  return (get_pieces(game.board, piece_type, color) & square_bitrep(sq)) != 0;
}

[[nodiscard]] constexpr I32 count_pieces(
  const Game& game, PieceType piece_type, Color color) noexcept
{
  return bitboard_popcount_constexpr(get_pieces(game.board, piece_type, color));
}

[[nodiscard]] constexpr I32 count_pieces(const Game& game, Color color) noexcept
{
  return bitboard_popcount_constexpr(get_occupied(game.board, color));
}

[[nodiscard]] constexpr bool position_invariants_hold(const Game& game) noexcept
{
  return board_is_valid(game.board) && game.hash == create_game_hash(game);
}

struct ExpectedPosition {
  std::string_view name;
  const Game*      game;
  std::string_view normalized_fen;
  Color            to_move;
  CastlingRights   castling_rights;
  U8               halfmove_clock;
  U16              fullmoves;
  I32              white_piece_count;
  I32              black_piece_count;
};

inline constexpr std::array<ExpectedPosition, 6> EXPECTED_POSITIONS = {{
  {
    .name              = "STARTING_POSITION",
    .game              = &STARTING_POSITION,
    .normalized_fen    = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    .to_move           = Color::White,
    .castling_rights   = CASTLE_RIGHTS_WHITE_BOTH | CASTLE_RIGHTS_BLACK_BOTH,
    .halfmove_clock    = 0,
    .fullmoves         = 1,
    .white_piece_count = 16,
    .black_piece_count = 16,
  },
  {
    .name              = "KIWIPETE",
    .game              = &KIWIPETE,
    .normalized_fen    = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
    .to_move           = Color::White,
    .castling_rights   = CASTLE_RIGHTS_WHITE_BOTH | CASTLE_RIGHTS_BLACK_BOTH,
    .halfmove_clock    = 0,
    .fullmoves         = 1,
    .white_piece_count = 16,
    .black_piece_count = 16,
  },
  {
    .name              = "ROOK_PAWN_END_GAME",
    .game              = &ROOK_PAWN_END_GAME,
    .normalized_fen    = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    .to_move           = Color::White,
    .castling_rights   = 0,
    .halfmove_clock    = 0,
    .fullmoves         = 1,
    .white_piece_count = 5,
    .black_piece_count = 5,
  },
  {
    .name              = "POSITION_FOUR",
    .game              = &POSITION_FOUR,
    .normalized_fen    = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
    .to_move           = Color::White,
    .castling_rights   = CASTLE_RIGHTS_BLACK_BOTH,
    .halfmove_clock    = 0,
    .fullmoves         = 1,
    .white_piece_count = 16,
    .black_piece_count = 15,
  },
  {
    .name              = "BUG_CATCHER",
    .game              = &BUG_CATCHER,
    .normalized_fen    = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
    .to_move           = Color::White,
    .castling_rights   = CASTLE_RIGHTS_WHITE_BOTH,
    .halfmove_clock    = 1,
    .fullmoves         = 8,
    .white_piece_count = 14,
    .black_piece_count = 14,
  },
  {
    .name              = "STEVEN_EDWARDS",
    .game              = &STEVEN_EDWARDS,
    .normalized_fen    = "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
    .to_move           = Color::White,
    .castling_rights   = 0,
    .halfmove_clock    = 0,
    .fullmoves         = 10,
    .white_piece_count = 16,
    .black_piece_count = 16,
  },
}};

} // namespace

static_assert(position_invariants_hold(STARTING_POSITION));
static_assert(position_invariants_hold(KIWIPETE));
static_assert(position_invariants_hold(ROOK_PAWN_END_GAME));
static_assert(position_invariants_hold(POSITION_FOUR));
static_assert(position_invariants_hold(BUG_CATCHER));
static_assert(position_invariants_hold(STEVEN_EDWARDS));

static_assert(has_piece(STARTING_POSITION, PieceType::King, Color::White, E1));
static_assert(has_piece(STARTING_POSITION, PieceType::Queen, Color::White, D1));
static_assert(has_piece(STARTING_POSITION, PieceType::King, Color::Black, E8));
static_assert(has_piece(STARTING_POSITION, PieceType::Queen, Color::Black, D8));
static_assert(count_pieces(STARTING_POSITION, Color::White) == 16);
static_assert(count_pieces(STARTING_POSITION, Color::Black) == 16);

// =============================================================================
// Named position constants
// =============================================================================

TEST_CASE("positions constants have valid boards and current hashes")
{
  for (const ExpectedPosition& position : EXPECTED_POSITIONS) {
    CAPTURE(position.name);

    CHECK(board_is_valid(position.game->board));
    CHECK(position.game->hash == create_game_hash(*position.game));
    CHECK_FALSE(position.game->ep_square.has_value());
  }
}

TEST_CASE("positions constants preserve expected metadata and material counts")
{
  for (const ExpectedPosition& position : EXPECTED_POSITIONS) {
    CAPTURE(position.name);

    CHECK(position.game->to_move == position.to_move);
    CHECK(position.game->castling_rights == position.castling_rights);
    CHECK(position.game->halfmove_clock == position.halfmove_clock);
    CHECK(position.game->fullmoves == position.fullmoves);
    CHECK(count_pieces(*position.game, Color::White) == position.white_piece_count);
    CHECK(count_pieces(*position.game, Color::Black) == position.black_piece_count);
  }
}

TEST_CASE("positions constants round-trip to normalized FEN strings")
{
  for (const ExpectedPosition& position : EXPECTED_POSITIONS) {
    CAPTURE(position.name);

    CHECK(game_to_fen(*position.game) == std::string{position.normalized_fen});
  }
}

TEST_CASE("STARTING_POSITION has the expected full initial material layout")
{
  CHECK(count_pieces(STARTING_POSITION, PieceType::Pawn, Color::White) == 8);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Knight, Color::White) == 2);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Bishop, Color::White) == 2);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Rook, Color::White) == 2);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Queen, Color::White) == 1);
  CHECK(count_pieces(STARTING_POSITION, PieceType::King, Color::White) == 1);

  CHECK(count_pieces(STARTING_POSITION, PieceType::Pawn, Color::Black) == 8);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Knight, Color::Black) == 2);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Bishop, Color::Black) == 2);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Rook, Color::Black) == 2);
  CHECK(count_pieces(STARTING_POSITION, PieceType::Queen, Color::Black) == 1);
  CHECK(count_pieces(STARTING_POSITION, PieceType::King, Color::Black) == 1);

  CHECK(has_piece(STARTING_POSITION, PieceType::Rook, Color::White, A1));
  CHECK(has_piece(STARTING_POSITION, PieceType::Knight, Color::White, B1));
  CHECK(has_piece(STARTING_POSITION, PieceType::Bishop, Color::White, C1));
  CHECK(has_piece(STARTING_POSITION, PieceType::Queen, Color::White, D1));
  CHECK(has_piece(STARTING_POSITION, PieceType::King, Color::White, E1));
  CHECK(has_piece(STARTING_POSITION, PieceType::Bishop, Color::White, F1));
  CHECK(has_piece(STARTING_POSITION, PieceType::Knight, Color::White, G1));
  CHECK(has_piece(STARTING_POSITION, PieceType::Rook, Color::White, H1));

  CHECK(has_piece(STARTING_POSITION, PieceType::Rook, Color::Black, A8));
  CHECK(has_piece(STARTING_POSITION, PieceType::Knight, Color::Black, B8));
  CHECK(has_piece(STARTING_POSITION, PieceType::Bishop, Color::Black, C8));
  CHECK(has_piece(STARTING_POSITION, PieceType::Queen, Color::Black, D8));
  CHECK(has_piece(STARTING_POSITION, PieceType::King, Color::Black, E8));
  CHECK(has_piece(STARTING_POSITION, PieceType::Bishop, Color::Black, F8));
  CHECK(has_piece(STARTING_POSITION, PieceType::Knight, Color::Black, G8));
  CHECK(has_piece(STARTING_POSITION, PieceType::Rook, Color::Black, H8));
}

TEST_CASE("KIWIPETE preserves castling pieces and distinctive tactical pieces")
{
  CHECK(KIWIPETE.castling_rights == (CASTLE_RIGHTS_WHITE_BOTH | CASTLE_RIGHTS_BLACK_BOTH));

  CHECK(has_piece(KIWIPETE, PieceType::King, Color::White, E1));
  CHECK(has_piece(KIWIPETE, PieceType::Rook, Color::White, A1));
  CHECK(has_piece(KIWIPETE, PieceType::Rook, Color::White, H1));

  CHECK(has_piece(KIWIPETE, PieceType::King, Color::Black, E8));
  CHECK(has_piece(KIWIPETE, PieceType::Rook, Color::Black, A8));
  CHECK(has_piece(KIWIPETE, PieceType::Rook, Color::Black, H8));

  CHECK(has_piece(KIWIPETE, PieceType::Queen, Color::White, F3));
  CHECK(has_piece(KIWIPETE, PieceType::Knight, Color::White, E5));
  CHECK(has_piece(KIWIPETE, PieceType::Bishop, Color::Black, A6));
  CHECK(has_piece(KIWIPETE, PieceType::Queen, Color::Black, E7));
  CHECK(has_piece(KIWIPETE, PieceType::Pawn, Color::Black, H3));
}

TEST_CASE("ROOK_PAWN_END_GAME preserves sparse material")
{
  CHECK(count_pieces(ROOK_PAWN_END_GAME, Color::White) == 5);
  CHECK(count_pieces(ROOK_PAWN_END_GAME, Color::Black) == 5);

  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::King, Color::White, A5));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Rook, Color::White, B4));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Pawn, Color::White, B5));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Pawn, Color::White, E2));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Pawn, Color::White, G2));

  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::King, Color::Black, H4));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Rook, Color::Black, H5));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Pawn, Color::Black, C7));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Pawn, Color::Black, D6));
  CHECK(has_piece(ROOK_PAWN_END_GAME, PieceType::Pawn, Color::Black, F4));
}

TEST_CASE("POSITION_FOUR preserves asymmetric material and black-only castling rights")
{
  CHECK(POSITION_FOUR.castling_rights == CASTLE_RIGHTS_BLACK_BOTH);
  CHECK(count_pieces(POSITION_FOUR, Color::White) == 16);
  CHECK(count_pieces(POSITION_FOUR, Color::Black) == 15);

  CHECK(has_piece(POSITION_FOUR, PieceType::King, Color::White, G1));
  CHECK(has_piece(POSITION_FOUR, PieceType::Queen, Color::White, D1));
  CHECK(has_piece(POSITION_FOUR, PieceType::Pawn, Color::White, A7));
  CHECK(has_piece(POSITION_FOUR, PieceType::Knight, Color::White, H6));

  CHECK(has_piece(POSITION_FOUR, PieceType::King, Color::Black, E8));
  CHECK(has_piece(POSITION_FOUR, PieceType::Rook, Color::Black, A8));
  CHECK(has_piece(POSITION_FOUR, PieceType::Rook, Color::Black, H8));
  CHECK(has_piece(POSITION_FOUR, PieceType::Queen, Color::Black, A3));
  CHECK(has_piece(POSITION_FOUR, PieceType::Pawn, Color::Black, B2));
}

TEST_CASE("BUG_CATCHER preserves promoted-rank tension and move counters")
{
  CHECK(BUG_CATCHER.castling_rights == CASTLE_RIGHTS_WHITE_BOTH);
  CHECK(BUG_CATCHER.halfmove_clock == 1);
  CHECK(BUG_CATCHER.fullmoves == 8);

  CHECK(has_piece(BUG_CATCHER, PieceType::King, Color::White, E1));
  CHECK(has_piece(BUG_CATCHER, PieceType::Queen, Color::White, D1));
  CHECK(has_piece(BUG_CATCHER, PieceType::Pawn, Color::White, D7));
  CHECK(has_piece(BUG_CATCHER, PieceType::Bishop, Color::White, C4));

  CHECK(has_piece(BUG_CATCHER, PieceType::King, Color::Black, F8));
  CHECK(has_piece(BUG_CATCHER, PieceType::Queen, Color::Black, D8));
  CHECK(has_piece(BUG_CATCHER, PieceType::Bishop, Color::Black, E7));
  CHECK(has_piece(BUG_CATCHER, PieceType::Knight, Color::Black, F2));
}

TEST_CASE("STEVEN_EDWARDS preserves developed middlegame piece placement")
{
  CHECK(STEVEN_EDWARDS.castling_rights == 0);
  CHECK(STEVEN_EDWARDS.fullmoves == 10);

  CHECK(has_piece(STEVEN_EDWARDS, PieceType::King, Color::White, G1));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Rook, Color::White, A1));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Rook, Color::White, F1));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Bishop, Color::White, C4));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Bishop, Color::White, G5));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Queen, Color::White, E2));

  CHECK(has_piece(STEVEN_EDWARDS, PieceType::King, Color::Black, G8));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Rook, Color::Black, A8));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Rook, Color::Black, F8));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Bishop, Color::Black, C5));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Bishop, Color::Black, G4));
  CHECK(has_piece(STEVEN_EDWARDS, PieceType::Queen, Color::Black, E7));
}

} // namespace kairos::engine
