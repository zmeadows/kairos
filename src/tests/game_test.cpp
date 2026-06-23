#include "game.h"

#include <doctest/doctest.h>

namespace kairos::engine {
namespace {

void put_piece(Game& game, PieceType piece_type, Color color, Square sq) noexcept
{
  const Bitboard bit = square_bitrep(sq);

  get_pieces_mut(game.board, piece_type, color) |= bit;
  get_occupied_mut(game.board, color) |= bit;
}

void check_piece_at(const Game& game, Square sq, Color color, PieceType piece_type)
{
  const std::optional<Piece> piece = get_piece_at(game.board, sq);

  REQUIRE(piece.has_value());
  CHECK(piece->color == color);
  CHECK(piece->type == piece_type);
}

void check_empty_at(const Game& game, Square sq)
{
  CHECK_FALSE(get_piece_at(game.board, sq).has_value());
}

Game make_empty_game(Color to_move = Color::White) noexcept
{
  Game game{};
  game.to_move   = to_move;
  game.fullmoves = 1;
  game.hash      = create_game_hash(game);
  return game;
}

void refresh_hash(Game& game) noexcept
{
  game.hash = create_game_hash(game);
}

void check_hash_is_current(const Game& game)
{
  CHECK(game.hash == create_game_hash(game));
}

void check_incremental_make_move_matches_recomputed(Game start, Move move)
{
  refresh_hash(start);

  Game incremental = start;
  make_move<true>(incremental, move);

  Game recomputed = start;
  make_move<false>(recomputed, move);
  refresh_hash(recomputed);

  CHECK(incremental.hash == recomputed.hash);
  CHECK(incremental == recomputed);
}

} // namespace

// =============================================================================
// Game defaults
// =============================================================================

TEST_CASE("Game default construction creates empty white-to-move state")
{
  const Game game{};

  CHECK(board_is_valid(game.board));
  CHECK(get_occupied(game.board, Color::White) == BITBOARD_EMPTY);
  CHECK(get_occupied(game.board, Color::Black) == BITBOARD_EMPTY);

  CHECK(game.hash == 0);
  CHECK_FALSE(game.ep_square.has_value());
  CHECK(game.to_move == Color::White);
  CHECK(game.fullmoves == 0);
  CHECK(game.halfmove_clock == 0);
  CHECK(game.castling_rights == 0);
}

TEST_CASE("Game defaulted equality compares full game state")
{
  Game lhs{};
  Game rhs{};

  CHECK(lhs == rhs);

  put_piece(rhs, PieceType::Knight, Color::White, G1);
  CHECK_FALSE(lhs == rhs);

  put_piece(lhs, PieceType::Knight, Color::White, G1);
  CHECK(lhs == rhs);

  rhs.to_move = Color::Black;
  CHECK_FALSE(lhs == rhs);
}

// =============================================================================
// should_hash_ep_square
// =============================================================================

TEST_CASE("should_hash_ep_square is false when there is no en-passant square")
{
  Game game = make_empty_game(Color::White);

  CHECK_FALSE(should_hash_ep_square(game));

  game.to_move = Color::Black;
  CHECK_FALSE(should_hash_ep_square(game));
}

TEST_CASE("should_hash_ep_square detects white pawns that can capture en passant")
{
  {
    Game game      = make_empty_game(Color::White);
    game.ep_square = MaybeSquare{E6};

    CHECK_FALSE(should_hash_ep_square(game));

    put_piece(game, PieceType::Pawn, Color::White, D5);
    CHECK(should_hash_ep_square(game));
  }

  {
    Game game      = make_empty_game(Color::White);
    game.ep_square = MaybeSquare{E6};

    put_piece(game, PieceType::Pawn, Color::White, F5);
    CHECK(should_hash_ep_square(game));
  }

  {
    Game game      = make_empty_game(Color::White);
    game.ep_square = MaybeSquare{H6};

    put_piece(game, PieceType::Pawn, Color::White, G5);
    CHECK(should_hash_ep_square(game));
  }
}

TEST_CASE("should_hash_ep_square ignores wrong-color pawns")
{
  Game game      = make_empty_game(Color::White);
  game.ep_square = MaybeSquare{E6};

  put_piece(game, PieceType::Pawn, Color::Black, D5);
  put_piece(game, PieceType::Pawn, Color::Black, F5);

  CHECK_FALSE(should_hash_ep_square(game));
}

TEST_CASE("should_hash_ep_square detects black pawns that can capture en passant")
{
  {
    Game game      = make_empty_game(Color::Black);
    game.ep_square = MaybeSquare{E3};

    CHECK_FALSE(should_hash_ep_square(game));

    put_piece(game, PieceType::Pawn, Color::Black, D4);
    CHECK(should_hash_ep_square(game));
  }

  {
    Game game      = make_empty_game(Color::Black);
    game.ep_square = MaybeSquare{E3};

    put_piece(game, PieceType::Pawn, Color::Black, F4);
    CHECK(should_hash_ep_square(game));
  }

  {
    Game game      = make_empty_game(Color::Black);
    game.ep_square = MaybeSquare{A3};

    put_piece(game, PieceType::Pawn, Color::Black, B4);
    CHECK(should_hash_ep_square(game));
  }
}

// =============================================================================
// create_game_hash
// =============================================================================

TEST_CASE("create_game_hash is deterministic and ignores stored hash field")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::King, Color::White, E1);
  put_piece(game, PieceType::King, Color::Black, E8);
  put_piece(game, PieceType::Knight, Color::White, G1);
  game.castling_rights = CASTLE_RIGHTS_WHITE_KINGSIDE;

  const GameHash expected = create_game_hash(game);

  game.hash = 0x123456789ABCDEF0ULL;
  CHECK(create_game_hash(game) == expected);

  game.hash = 0;
  CHECK(create_game_hash(game) == expected);
}

TEST_CASE("create_game_hash ignores halfmove and fullmove counters")
{
  Game lhs = make_empty_game(Color::White);
  put_piece(lhs, PieceType::King, Color::White, E1);
  put_piece(lhs, PieceType::King, Color::Black, E8);

  Game rhs           = lhs;
  lhs.halfmove_clock = 0;
  lhs.fullmoves      = 1;

  rhs.halfmove_clock = 87;
  rhs.fullmoves      = 301;

  CHECK(create_game_hash(lhs) == create_game_hash(rhs));
}

TEST_CASE("create_game_hash includes side to move")
{
  Game white    = make_empty_game(Color::White);
  Game black    = white;
  black.to_move = Color::Black;

  const GameHash white_hash = create_game_hash(white);
  const GameHash black_hash = create_game_hash(black);

  CHECK(black_hash == (white_hash ^ BLACK_TO_MOVE_KEY));
  CHECK(black_hash != white_hash);
}

TEST_CASE("create_game_hash includes castling rights")
{
  Game game = make_empty_game(Color::White);

  game.castling_rights = 0;
  CHECK(create_game_hash(game) == CASTLE_KEYS[0]);

  game.castling_rights = CASTLE_RIGHTS_WHITE_KINGSIDE;
  CHECK(create_game_hash(game) == CASTLE_KEYS[CASTLE_RIGHTS_WHITE_KINGSIDE]);

  game.castling_rights = CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE |
                         CASTLE_RIGHTS_BLACK_KINGSIDE | CASTLE_RIGHTS_BLACK_QUEENSIDE;

  CHECK(create_game_hash(game) == CASTLE_KEYS[15]);
}

TEST_CASE("create_game_hash matches direct Zobrist composition")
{
  Game game = make_empty_game(Color::Black);

  put_piece(game, PieceType::King, Color::White, E1);
  put_piece(game, PieceType::King, Color::Black, E8);
  put_piece(game, PieceType::Pawn, Color::Black, D4);

  game.castling_rights = CASTLE_RIGHTS_BLACK_QUEENSIDE;
  game.ep_square       = MaybeSquare{E3};

  GameHash expected = 0;
  hash_update_piece_square(expected, Color::White, PieceType::King, E1);
  hash_update_piece_square(expected, Color::Black, PieceType::King, E8);
  hash_update_piece_square(expected, Color::Black, PieceType::Pawn, D4);
  hash_update_castling_rights(expected, CASTLE_RIGHTS_BLACK_QUEENSIDE);
  hash_update_ep_square(expected, E3);
  hash_update_color_to_move(expected);

  CHECK(should_hash_ep_square(game));
  CHECK(create_game_hash(game) == expected);
}

TEST_CASE("create_game_hash hashes en-passant only when capture is available")
{
  Game no_attacker      = make_empty_game(Color::Black);
  no_attacker.ep_square = MaybeSquare{E3};

  Game with_attacker = no_attacker;
  put_piece(with_attacker, PieceType::Pawn, Color::Black, D4);

  CHECK_FALSE(should_hash_ep_square(no_attacker));
  CHECK(should_hash_ep_square(with_attacker));

  CHECK(create_game_hash(no_attacker) != create_game_hash(with_attacker));

  Game same_piece_no_ep      = with_attacker;
  same_piece_no_ep.ep_square = {};

  CHECK(create_game_hash(no_attacker) == create_game_hash(Game{no_attacker}));
  CHECK(create_game_hash(with_attacker) ==
        (create_game_hash(same_piece_no_ep) ^
          EN_PASSANT_KEYS[static_cast<std::size_t>(file_of(E3) - 1)]));
}

// =============================================================================
// make_move without incremental hash
// =============================================================================

TEST_CASE("make_move without hash updates moves a quiet piece and leaves stored hash untouched")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Knight, Color::White, G1);

  game.hash = 0xA5A5A5A5A5A5A5A5ULL;

  const Move move = create_move(G1, F3, QUIET_FLAG, PieceType::Knight);
  make_move<false>(game, move);

  check_empty_at(game, G1);
  check_piece_at(game, F3, Color::White, PieceType::Knight);

  CHECK(game.to_move == Color::Black);
  CHECK(game.fullmoves == 1);
  CHECK(game.halfmove_clock == 1);
  CHECK_FALSE(game.ep_square.has_value());

  CHECK(game.hash == 0xA5A5A5A5A5A5A5A5ULL);
}

// =============================================================================
// make_move with incremental hash
// =============================================================================

TEST_CASE("make_move with hash updates matches recomputed hash for quiet white move")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Knight, Color::White, G1);

  const Move move = create_move(G1, F3, QUIET_FLAG, PieceType::Knight);

  check_incremental_make_move_matches_recomputed(game, move);
}

TEST_CASE("make_move with hash updates increments fullmoves after black move")
{
  Game game = make_empty_game(Color::Black);
  put_piece(game, PieceType::Knight, Color::Black, G8);

  game.fullmoves = 12;
  refresh_hash(game);

  const Move move = create_move(G8, F6, QUIET_FLAG, PieceType::Knight);
  make_move<true>(game, move);

  check_empty_at(game, G8);
  check_piece_at(game, F6, Color::Black, PieceType::Knight);

  CHECK(game.to_move == Color::White);
  CHECK(game.fullmoves == 13);
  CHECK(game.halfmove_clock == 1);

  check_hash_is_current(game);
}

TEST_CASE("make_move with hash updates handles ordinary capture")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Knight, Color::White, G1);
  put_piece(game, PieceType::Bishop, Color::Black, F3);

  refresh_hash(game);

  const Move move = create_capture_move(G1, F3, CAPTURE_FLAG, PieceType::Knight, PieceType::Bishop);

  make_move<true>(game, move);

  check_empty_at(game, G1);
  check_piece_at(game, F3, Color::White, PieceType::Knight);

  CHECK(get_pieces(game.board, PieceType::Bishop, Color::Black) == BITBOARD_EMPTY);
  CHECK(get_occupied(game.board, Color::Black) == BITBOARD_EMPTY);

  CHECK(game.to_move == Color::Black);
  CHECK(game.fullmoves == 1);
  CHECK(game.halfmove_clock == 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move double pawn push sets hashable en-passant square")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Pawn, Color::White, E2);
  put_piece(game, PieceType::Pawn, Color::Black, D4);

  refresh_hash(game);

  const Move move = create_move(E2, E4, DOUBLE_PAWN_PUSH_FLAG, PieceType::Pawn);
  make_move<true>(game, move);

  check_empty_at(game, E2);
  check_piece_at(game, E4, Color::White, PieceType::Pawn);

  REQUIRE(game.ep_square.has_value());
  CHECK(*game.ep_square == E3);
  CHECK(should_hash_ep_square(game));

  CHECK(game.to_move == Color::Black);
  CHECK(game.fullmoves == 1);
  CHECK(game.halfmove_clock == 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move double pawn push does not hash non-capturable en-passant square")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Pawn, Color::White, E2);

  refresh_hash(game);

  const Move move = create_move(E2, E4, DOUBLE_PAWN_PUSH_FLAG, PieceType::Pawn);
  make_move<true>(game, move);

  REQUIRE(game.ep_square.has_value());
  CHECK(*game.ep_square == E3);
  CHECK_FALSE(should_hash_ep_square(game));

  check_hash_is_current(game);
}

TEST_CASE("make_move clears old hashable en-passant square even if moving pawn stops attacking it")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::Pawn, Color::White, D5);
  put_piece(game, PieceType::Pawn, Color::Black, E5);

  game.ep_square = MaybeSquare{E6};
  CHECK(should_hash_ep_square(game));

  refresh_hash(game);

  const Move move = create_move(D5, D6, QUIET_FLAG, PieceType::Pawn);
  make_move<true>(game, move);

  CHECK_FALSE(game.ep_square.has_value());
  CHECK(game.hash == create_game_hash(game));
}

TEST_CASE("make_move clears old non-hashable en-passant square without corrupting hash")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Knight, Color::White, G1);

  game.ep_square = MaybeSquare{E6};
  CHECK_FALSE(should_hash_ep_square(game));

  refresh_hash(game);

  const Move move = create_move(G1, F3, QUIET_FLAG, PieceType::Knight);
  make_move<true>(game, move);

  CHECK_FALSE(game.ep_square.has_value());
  check_piece_at(game, F3, Color::White, PieceType::Knight);

  CHECK(game.hash == create_game_hash(game));
}

TEST_CASE("make_move handles en-passant capture")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::Pawn, Color::White, D5);
  put_piece(game, PieceType::Pawn, Color::Black, E5);

  game.ep_square = MaybeSquare{E6};

  CHECK(should_hash_ep_square(game));

  refresh_hash(game);

  const Move move = create_capture_move(D5, E6, EP_CAPTURE_FLAG, PieceType::Pawn, PieceType::Pawn);

  make_move<true>(game, move);

  check_empty_at(game, D5);
  check_empty_at(game, E5);
  check_piece_at(game, E6, Color::White, PieceType::Pawn);

  CHECK_FALSE(game.ep_square.has_value());
  CHECK(game.to_move == Color::Black);
  CHECK(game.fullmoves == 1);
  CHECK(game.halfmove_clock == 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move handles non-capture promotion")
{
  Game game = make_empty_game(Color::White);
  put_piece(game, PieceType::Pawn, Color::White, A7);

  refresh_hash(game);

  const Move move = create_move(A7, A8, QUEEN_PROMO_FLAG, PieceType::Pawn);
  make_move<true>(game, move);

  check_empty_at(game, A7);
  check_piece_at(game, A8, Color::White, PieceType::Queen);

  CHECK(get_pieces(game.board, PieceType::Pawn, Color::White) == BITBOARD_EMPTY);
  CHECK(game.to_move == Color::Black);
  CHECK(game.halfmove_clock == 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move rook move removes matching castling right")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::Rook, Color::White, H1);
  game.castling_rights = CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE;

  refresh_hash(game);

  const Move move = create_move(H1, H2, QUIET_FLAG, PieceType::Rook);
  make_move<true>(game, move);

  check_empty_at(game, H1);
  check_piece_at(game, H2, Color::White, PieceType::Rook);

  CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) == 0);
  CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) != 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move rook capture removes opponent castling right")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::Queen, Color::White, H1);
  put_piece(game, PieceType::Rook, Color::Black, H8);

  game.castling_rights = CASTLE_RIGHTS_BLACK_KINGSIDE | CASTLE_RIGHTS_BLACK_QUEENSIDE;

  refresh_hash(game);

  const Move move = create_capture_move(H1, H8, CAPTURE_FLAG, PieceType::Queen, PieceType::Rook);

  make_move<true>(game, move);

  check_empty_at(game, H1);
  check_piece_at(game, H8, Color::White, PieceType::Queen);

  CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) == 0);
  CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) != 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move king move removes both own castling rights")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::King, Color::White, E1);

  game.castling_rights =
    CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE | CASTLE_RIGHTS_BLACK_KINGSIDE;

  refresh_hash(game);

  const Move move = create_move(E1, E2, QUIET_FLAG, PieceType::King);
  make_move<true>(game, move);

  check_empty_at(game, E1);
  check_piece_at(game, E2, Color::White, PieceType::King);

  CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) == 0);
  CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) == 0);
  CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) != 0);

  check_hash_is_current(game);
}

TEST_CASE("make_move handles white kingside castling")
{
  Game game = make_empty_game(Color::White);

  put_piece(game, PieceType::King, Color::White, E1);
  put_piece(game, PieceType::Rook, Color::White, H1);

  game.castling_rights = CASTLE_RIGHTS_WHITE_KINGSIDE | CASTLE_RIGHTS_WHITE_QUEENSIDE;

  refresh_hash(game);

  const Move move = create_move(E1, G1, KING_CASTLE_FLAG, PieceType::King);
  make_move<true>(game, move);

  check_empty_at(game, E1);
  check_empty_at(game, H1);
  check_piece_at(game, G1, Color::White, PieceType::King);
  check_piece_at(game, F1, Color::White, PieceType::Rook);

  CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_KINGSIDE) == 0);
  CHECK((game.castling_rights & CASTLE_RIGHTS_WHITE_QUEENSIDE) == 0);

  CHECK(game.to_move == Color::Black);
  CHECK(game.halfmove_clock == 1);
  CHECK(game.fullmoves == 1);

  check_hash_is_current(game);
}

TEST_CASE("make_move handles black queenside castling and increments fullmoves")
{
  Game game = make_empty_game(Color::Black);

  put_piece(game, PieceType::King, Color::Black, E8);
  put_piece(game, PieceType::Rook, Color::Black, A8);

  game.castling_rights = CASTLE_RIGHTS_BLACK_KINGSIDE | CASTLE_RIGHTS_BLACK_QUEENSIDE;

  game.fullmoves = 23;

  refresh_hash(game);

  const Move move = create_move(E8, C8, QUEEN_CASTLE_FLAG, PieceType::King);
  make_move<true>(game, move);

  check_empty_at(game, E8);
  check_empty_at(game, A8);
  check_piece_at(game, C8, Color::Black, PieceType::King);
  check_piece_at(game, D8, Color::Black, PieceType::Rook);

  CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_KINGSIDE) == 0);
  CHECK((game.castling_rights & CASTLE_RIGHTS_BLACK_QUEENSIDE) == 0);

  CHECK(game.to_move == Color::White);
  CHECK(game.halfmove_clock == 1);
  CHECK(game.fullmoves == 24);

  check_hash_is_current(game);
}

TEST_CASE("make_move incremental hash matches recomputed hash across representative moves")
{
  {
    Game game = make_empty_game(Color::White);
    put_piece(game, PieceType::Knight, Color::White, G1);

    check_incremental_make_move_matches_recomputed(
      game, create_move(G1, F3, QUIET_FLAG, PieceType::Knight));
  }

  {
    Game game = make_empty_game(Color::White);
    put_piece(game, PieceType::Knight, Color::White, G1);
    put_piece(game, PieceType::Bishop, Color::Black, F3);

    check_incremental_make_move_matches_recomputed(
      game, create_capture_move(G1, F3, CAPTURE_FLAG, PieceType::Knight, PieceType::Bishop));
  }

  {
    Game game = make_empty_game(Color::White);
    put_piece(game, PieceType::King, Color::White, E1);
    put_piece(game, PieceType::Rook, Color::White, H1);
    game.castling_rights = CASTLE_RIGHTS_WHITE_KINGSIDE;

    check_incremental_make_move_matches_recomputed(
      game, create_move(E1, G1, KING_CASTLE_FLAG, PieceType::King));
  }

  {
    Game game = make_empty_game(Color::White);
    put_piece(game, PieceType::Pawn, Color::White, A7);

    check_incremental_make_move_matches_recomputed(
      game, create_move(A7, A8, QUEEN_PROMO_FLAG, PieceType::Pawn));
  }
}

} // namespace kairos::engine
