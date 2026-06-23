#include "attack_utils.h"

#include <doctest/doctest.h>

namespace kairos::engine {

namespace {

inline constexpr AttackedFlags WHITE_SCALAR{
  .ATTACKING_COLOR = Color::White, .REMOVE_KING = false, .USE_QUAD_FILL = false};
inline constexpr AttackedFlags BLACK_SCALAR{
  .ATTACKING_COLOR = Color::Black, .REMOVE_KING = false, .USE_QUAD_FILL = false};
inline constexpr AttackedFlags WHITE_QUAD{
  .ATTACKING_COLOR = Color::White, .REMOVE_KING = false, .USE_QUAD_FILL = true};
inline constexpr AttackedFlags BLACK_QUAD{
  .ATTACKING_COLOR = Color::Black, .REMOVE_KING = false, .USE_QUAD_FILL = true};

inline constexpr AttackedFlags WHITE_SCALAR_REMOVE_KING{
  .ATTACKING_COLOR = Color::White, .REMOVE_KING = true, .USE_QUAD_FILL = false};
inline constexpr AttackedFlags BLACK_SCALAR_REMOVE_KING{
  .ATTACKING_COLOR = Color::Black, .REMOVE_KING = true, .USE_QUAD_FILL = false};
inline constexpr AttackedFlags WHITE_QUAD_REMOVE_KING{
  .ATTACKING_COLOR = Color::White, .REMOVE_KING = true, .USE_QUAD_FILL = true};
inline constexpr AttackedFlags BLACK_QUAD_REMOVE_KING{
  .ATTACKING_COLOR = Color::Black, .REMOVE_KING = true, .USE_QUAD_FILL = true};

void check_attacked_quad_matches_scalar(const Board& board)
{
  CHECK((attacked<WHITE_QUAD, SliderAlgorithm::Classic>(board) ==
         attacked<WHITE_SCALAR, SliderAlgorithm::Classic>(board)));
  CHECK((attacked<BLACK_QUAD, SliderAlgorithm::Classic>(board) ==
         attacked<BLACK_SCALAR, SliderAlgorithm::Classic>(board)));

  CHECK((attacked<WHITE_QUAD_REMOVE_KING, SliderAlgorithm::Classic>(board) ==
         attacked<WHITE_SCALAR_REMOVE_KING, SliderAlgorithm::Classic>(board)));
  CHECK((attacked<BLACK_QUAD_REMOVE_KING, SliderAlgorithm::Classic>(board) ==
         attacked<BLACK_SCALAR_REMOVE_KING, SliderAlgorithm::Classic>(board)));
}

void check_attacked_pext_matches_classic(const Board& board)
{
  init_pext_tables();
  REQUIRE(pext_tables_initialized());

  CHECK((attacked<WHITE_SCALAR, SliderAlgorithm::PEXT>(board) ==
         attacked<WHITE_SCALAR, SliderAlgorithm::Classic>(board)));
  CHECK((attacked<BLACK_SCALAR, SliderAlgorithm::PEXT>(board) ==
         attacked<BLACK_SCALAR, SliderAlgorithm::Classic>(board)));

  CHECK((attacked<WHITE_SCALAR_REMOVE_KING, SliderAlgorithm::PEXT>(board) ==
         attacked<WHITE_SCALAR_REMOVE_KING, SliderAlgorithm::Classic>(board)));
  CHECK((attacked<BLACK_SCALAR_REMOVE_KING, SliderAlgorithm::PEXT>(board) ==
         attacked<BLACK_SCALAR_REMOVE_KING, SliderAlgorithm::Classic>(board)));
}

void check_attackers_pext_matches_classic(const Board& board)
{
  init_pext_tables();
  REQUIRE(pext_tables_initialized());

  for (Square sq = 0; sq < 64; ++sq) {
    CAPTURE(sq);

    CHECK((attackers<SliderAlgorithm::PEXT>(board, Color::White, sq) ==
           attackers<SliderAlgorithm::Classic>(board, Color::White, sq)));
    CHECK((attackers<SliderAlgorithm::PEXT>(board, Color::Black, sq) ==
           attackers<SliderAlgorithm::Classic>(board, Color::Black, sq)));
  }
}

void init_empty_board(Board& board) noexcept
{
  clear_board(board);
}

} // namespace

TEST_CASE("attackers finds pawn attackers by color")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Pawn, Color::White, D3);
  put_piece(board, PieceType::Pawn, Color::White, F3);
  put_piece(board, PieceType::Pawn, Color::Black, D5);
  put_piece(board, PieceType::Pawn, Color::Black, F5);

  CHECK(attackers(board, Color::White, E4) == set_bits(D3, F3));
  CHECK(attackers(board, Color::Black, E4) == set_bits(D5, F5));
}

TEST_CASE("attackers finds knight and king attackers")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Knight, Color::White, F6);
  put_piece(board, PieceType::King, Color::White, D3);
  put_piece(board, PieceType::Knight, Color::Black, C5);
  put_piece(board, PieceType::King, Color::Black, F5);

  CHECK(attackers(board, Color::White, E4) == set_bits(F6, D3));
  CHECK(attackers(board, Color::Black, E4) == set_bits(C5, F5));
}

TEST_CASE("attackers finds unblocked slider attackers")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Bishop, Color::White, H1);
  put_piece(board, PieceType::Rook, Color::White, E8);
  put_piece(board, PieceType::Queen, Color::White, A4);

  put_piece(board, PieceType::Bishop, Color::Black, H7);
  put_piece(board, PieceType::Rook, Color::Black, E1);
  put_piece(board, PieceType::Queen, Color::Black, A8);

  CHECK(attackers(board, Color::White, E4) == set_bits(H1, E8, A4));
  CHECK(attackers(board, Color::Black, E4) == set_bits(H7, E1, A8));
}

TEST_CASE("attackers stops sliders at first blocker before target square")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Bishop, Color::White, H1);
  put_piece(board, PieceType::Rook, Color::White, E8);
  put_piece(board, PieceType::Queen, Color::White, A4);

  put_piece(board, PieceType::Pawn, Color::Black, F3);
  put_piece(board, PieceType::Pawn, Color::White, E6);
  put_piece(board, PieceType::Pawn, Color::Black, C4);

  CHECK(attackers(board, Color::White, E4) == BITBOARD_EMPTY);
}

TEST_CASE("attackers filters by requested attacking color")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Rook, Color::White, E1);
  put_piece(board, PieceType::Rook, Color::Black, E8);

  CHECK(attackers(board, Color::White, E4) == square_bitrep(E1));
  CHECK(attackers(board, Color::Black, E4) == square_bitrep(E8));
}

TEST_CASE("attacked returns exact pawn attack maps")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Pawn, Color::White, E4);
  put_piece(board, PieceType::Pawn, Color::Black, D5);

  CHECK(attacked<WHITE_SCALAR>(board) == set_bits(F5, D5));
  CHECK(attacked<BLACK_SCALAR>(board) == set_bits(E4, C4));
}

TEST_CASE("attacked returns exact knight and king attack maps")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Knight, Color::White, E4);
  put_piece(board, PieceType::King, Color::Black, D5);

  CHECK(attacked<WHITE_SCALAR>(board) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));
  CHECK(attacked<BLACK_SCALAR>(board) == set_bits(D6, D4, E5, C5, E6, C6, E4, C4));
}

TEST_CASE("attacked includes first occupied square for rook rays")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Rook, Color::White, E4);
  put_piece(board, PieceType::Pawn, Color::Black, E6);
  put_piece(board, PieceType::Pawn, Color::Black, E2);
  put_piece(board, PieceType::Pawn, Color::Black, G4);
  put_piece(board, PieceType::Pawn, Color::Black, C4);

  CHECK(attacked<WHITE_SCALAR>(board) == set_bits(E5, E6, E3, E2, F4, G4, D4, C4));
}

TEST_CASE("attacked includes first occupied square for bishop rays")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Bishop, Color::White, E4);
  put_piece(board, PieceType::Pawn, Color::Black, G6);
  put_piece(board, PieceType::Pawn, Color::Black, C6);
  put_piece(board, PieceType::Pawn, Color::Black, F3);
  put_piece(board, PieceType::Pawn, Color::Black, C2);

  CHECK(attacked<WHITE_SCALAR>(board) == set_bits(F5, G6, D5, C6, F3, D3, C2));
}

TEST_CASE("attacked remove-king flag exposes x-ray attacks through defending king")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::Rook, Color::White, E1);
  put_piece(board, PieceType::King, Color::Black, E4);

  const Bitboard without_removed_king = attacked<WHITE_SCALAR>(board);
  const Bitboard with_removed_king    = attacked<WHITE_SCALAR_REMOVE_KING>(board);

  CHECK((without_removed_king & square_bitrep(E4)) != BITBOARD_EMPTY);
  CHECK((without_removed_king & square_bitrep(E5)) == BITBOARD_EMPTY);

  CHECK((with_removed_king & square_bitrep(E4)) != BITBOARD_EMPTY);
  CHECK((with_removed_king & square_bitrep(E5)) != BITBOARD_EMPTY);
  CHECK((with_removed_king & square_bitrep(E8)) != BITBOARD_EMPTY);
}

TEST_CASE("quad-fill attacked maps match scalar attacked maps on representative boards")
{
  {
    Board board{};
    init_empty_board(board);

    put_piece(board, PieceType::King, Color::White, E1);
    put_piece(board, PieceType::Queen, Color::White, D1);
    put_piece(board, PieceType::Rook, Color::White, A1);
    put_piece(board, PieceType::Rook, Color::White, H1);
    put_piece(board, PieceType::Bishop, Color::White, C4);
    put_piece(board, PieceType::Knight, Color::White, F3);
    put_piece(board, PieceType::Pawn, Color::White, E4);
    put_piece(board, PieceType::Pawn, Color::White, D5);

    put_piece(board, PieceType::King, Color::Black, E8);
    put_piece(board, PieceType::Queen, Color::Black, D8);
    put_piece(board, PieceType::Rook, Color::Black, A8);
    put_piece(board, PieceType::Rook, Color::Black, H8);
    put_piece(board, PieceType::Bishop, Color::Black, G7);
    put_piece(board, PieceType::Knight, Color::Black, C6);
    put_piece(board, PieceType::Pawn, Color::Black, E5);
    put_piece(board, PieceType::Pawn, Color::Black, D6);

    check_attacked_quad_matches_scalar(board);
  }

  {
    Board board{};
    init_empty_board(board);

    put_piece(board, PieceType::Queen, Color::White, E4);
    put_piece(board, PieceType::Rook, Color::White, H4);
    put_piece(board, PieceType::Bishop, Color::White, B1);
    put_piece(board, PieceType::Pawn, Color::White, E6);
    put_piece(board, PieceType::Pawn, Color::White, G4);
    put_piece(board, PieceType::Pawn, Color::Black, C4);
    put_piece(board, PieceType::Pawn, Color::Black, G6);

    put_piece(board, PieceType::Queen, Color::Black, D5);
    put_piece(board, PieceType::Rook, Color::Black, A5);
    put_piece(board, PieceType::Bishop, Color::Black, H8);
    put_piece(board, PieceType::Pawn, Color::Black, D3);
    put_piece(board, PieceType::Pawn, Color::White, B5);
    put_piece(board, PieceType::Pawn, Color::White, F7);

    check_attacked_quad_matches_scalar(board);
  }

  {
    Board board{};
    init_empty_board(board);

    put_piece(board, PieceType::King, Color::White, H1);
    put_piece(board, PieceType::King, Color::Black, A8);

    check_attacked_quad_matches_scalar(board);
  }
}

TEST_CASE("PEXT scalar attacked maps match classic scalar attacked maps")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::King, Color::White, G1);
  put_piece(board, PieceType::Queen, Color::White, B3);
  put_piece(board, PieceType::Rook, Color::White, E1);
  put_piece(board, PieceType::Bishop, Color::White, H3);
  put_piece(board, PieceType::Knight, Color::White, C5);
  put_piece(board, PieceType::Pawn, Color::White, F4);
  put_piece(board, PieceType::Pawn, Color::White, A2);

  put_piece(board, PieceType::King, Color::Black, C8);
  put_piece(board, PieceType::Queen, Color::Black, G6);
  put_piece(board, PieceType::Rook, Color::Black, D8);
  put_piece(board, PieceType::Bishop, Color::Black, A7);
  put_piece(board, PieceType::Knight, Color::Black, F6);
  put_piece(board, PieceType::Pawn, Color::Black, E5);
  put_piece(board, PieceType::Pawn, Color::Black, H7);

  check_attacked_pext_matches_classic(board);
}

TEST_CASE("PEXT attackers match classic attackers for every target square")
{
  Board board{};
  init_empty_board(board);

  put_piece(board, PieceType::King, Color::White, C1);
  put_piece(board, PieceType::Queen, Color::White, E4);
  put_piece(board, PieceType::Rook, Color::White, A1);
  put_piece(board, PieceType::Bishop, Color::White, G2);
  put_piece(board, PieceType::Knight, Color::White, B5);
  put_piece(board, PieceType::Pawn, Color::White, D4);

  put_piece(board, PieceType::King, Color::Black, G8);
  put_piece(board, PieceType::Queen, Color::Black, D6);
  put_piece(board, PieceType::Rook, Color::Black, H8);
  put_piece(board, PieceType::Bishop, Color::Black, B7);
  put_piece(board, PieceType::Knight, Color::Black, F3);
  put_piece(board, PieceType::Pawn, Color::Black, E5);

  check_attackers_pext_matches_classic(board);
}

} // namespace kairos::engine
