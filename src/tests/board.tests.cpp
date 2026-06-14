#include "board.h"

#include <doctest/doctest.h>

#include <optional>

namespace kairos::engine {

namespace {

constexpr void init_sample_valid_board(Board& board) noexcept
{
  clear_board(board);

  put_piece(board, PieceType::King, Color::White, E1);
  put_piece(board, PieceType::King, Color::Black, E8);

  put_piece(board, PieceType::Queen, Color::White, D1);
  put_piece(board, PieceType::Rook, Color::White, A1);
  put_piece(board, PieceType::Bishop, Color::White, C4);
  put_piece(board, PieceType::Knight, Color::Black, F6);
  put_piece(board, PieceType::Pawn, Color::Black, H7);
}

static_assert(PIECE_TYPE_COUNT == 6);
static_assert(COLOR_COUNT == 2);
static_assert(BOARD_PIECE_BB_COUNT == 12);
static_assert(BOARD_WHITE_OCC_IDX == 12);
static_assert(BOARD_BLACK_OCC_IDX == 13);
static_assert(BOARD_SIZE == 14);

static_assert(board_piece_index(PieceType::Pawn, Color::White) == 0);
static_assert(board_piece_index(PieceType::Pawn, Color::Black) == 1);
static_assert(board_piece_index(PieceType::Knight, Color::White) == 2);
static_assert(board_piece_index(PieceType::Knight, Color::Black) == 3);
static_assert(board_piece_index(PieceType::Bishop, Color::White) == 4);
static_assert(board_piece_index(PieceType::Bishop, Color::Black) == 5);
static_assert(board_piece_index(PieceType::Rook, Color::White) == 6);
static_assert(board_piece_index(PieceType::Rook, Color::Black) == 7);
static_assert(board_piece_index(PieceType::Queen, Color::White) == 8);
static_assert(board_piece_index(PieceType::Queen, Color::Black) == 9);
static_assert(board_piece_index(PieceType::King, Color::White) == 10);
static_assert(board_piece_index(PieceType::King, Color::Black) == 11);

static_assert(board_occupied_index(Color::White) == BOARD_WHITE_OCC_IDX);
static_assert(board_occupied_index(Color::Black) == BOARD_BLACK_OCC_IDX);

} // namespace

DOCTEST_TEST_CASE("board layout constants match expected raw-array layout")
{
  DOCTEST_CHECK(PIECE_TYPE_COUNT == 6);
  DOCTEST_CHECK(COLOR_COUNT == 2);
  DOCTEST_CHECK(BOARD_PIECE_BB_COUNT == 12);
  DOCTEST_CHECK(BOARD_WHITE_OCC_IDX == 12);
  DOCTEST_CHECK(BOARD_BLACK_OCC_IDX == 13);
  DOCTEST_CHECK(BOARD_SIZE == 14);

  DOCTEST_CHECK(sizeof(Board) == sizeof(Bitboard) * BOARD_SIZE);
  DOCTEST_CHECK(alignof(Board) == alignof(Bitboard));
}

DOCTEST_TEST_CASE("board_piece_index maps piece type and color to expected slots")
{
  DOCTEST_CHECK(board_piece_index(PieceType::Pawn, Color::White) == 0);
  DOCTEST_CHECK(board_piece_index(PieceType::Pawn, Color::Black) == 1);

  DOCTEST_CHECK(board_piece_index(PieceType::Knight, Color::White) == 2);
  DOCTEST_CHECK(board_piece_index(PieceType::Knight, Color::Black) == 3);

  DOCTEST_CHECK(board_piece_index(PieceType::Bishop, Color::White) == 4);
  DOCTEST_CHECK(board_piece_index(PieceType::Bishop, Color::Black) == 5);

  DOCTEST_CHECK(board_piece_index(PieceType::Rook, Color::White) == 6);
  DOCTEST_CHECK(board_piece_index(PieceType::Rook, Color::Black) == 7);

  DOCTEST_CHECK(board_piece_index(PieceType::Queen, Color::White) == 8);
  DOCTEST_CHECK(board_piece_index(PieceType::Queen, Color::Black) == 9);

  DOCTEST_CHECK(board_piece_index(PieceType::King, Color::White) == 10);
  DOCTEST_CHECK(board_piece_index(PieceType::King, Color::Black) == 11);
}

DOCTEST_TEST_CASE("board_occupied_index maps colors to occupied slots")
{
  DOCTEST_CHECK(board_occupied_index(Color::White) == BOARD_WHITE_OCC_IDX);
  DOCTEST_CHECK(board_occupied_index(Color::Black) == BOARD_BLACK_OCC_IDX);
}

DOCTEST_TEST_CASE("empty board has no pieces and is valid")
{
  Board board{};

  DOCTEST_CHECK(get_occupied(board, Color::White) == BITBOARD_EMPTY);
  DOCTEST_CHECK(get_occupied(board, Color::Black) == BITBOARD_EMPTY);
  DOCTEST_CHECK(get_occupied(board) == BITBOARD_EMPTY);
  DOCTEST_CHECK(get_unoccupied(board) == BITBOARD_FULL);

  for (const PieceType piece_type : PIECE_TYPES) {
    DOCTEST_CHECK(get_pieces(board, piece_type, Color::White) == BITBOARD_EMPTY);
    DOCTEST_CHECK(get_pieces(board, piece_type, Color::Black) == BITBOARD_EMPTY);
  }

  DOCTEST_CHECK(board_is_valid(board));
}

DOCTEST_TEST_CASE("mutable piece accessors modify expected board slots")
{
  Board board{};

  get_pieces_mut(board, PieceType::Knight, Color::White) = square_bitrep(F3);
  get_pieces_mut(board, PieceType::Queen, Color::Black)  = square_bitrep(D8);

  DOCTEST_CHECK(get_pieces(board, PieceType::Knight, Color::White) == square_bitrep(F3));
  DOCTEST_CHECK(get_pieces(board, PieceType::Queen, Color::Black) == square_bitrep(D8));

  DOCTEST_CHECK(board[board_piece_index(PieceType::Knight, Color::White)] == square_bitrep(F3));
  DOCTEST_CHECK(board[board_piece_index(PieceType::Queen, Color::Black)] == square_bitrep(D8));
}

DOCTEST_TEST_CASE("mutable occupied accessors modify expected board slots")
{
  Board board{};

  get_occupied_mut(board, Color::White) = square_bitrep(E1) | square_bitrep(A1);
  get_occupied_mut(board, Color::Black) = square_bitrep(E8) | square_bitrep(H8);

  DOCTEST_CHECK(get_occupied(board, Color::White) == (square_bitrep(E1) | square_bitrep(A1)));
  DOCTEST_CHECK(get_occupied(board, Color::Black) == (square_bitrep(E8) | square_bitrep(H8)));

  DOCTEST_CHECK(get_occupied(board) ==
                (square_bitrep(E1) | square_bitrep(A1) | square_bitrep(E8) | square_bitrep(H8)));

  DOCTEST_CHECK(board[BOARD_WHITE_OCC_IDX] == (square_bitrep(E1) | square_bitrep(A1)));
  DOCTEST_CHECK(board[BOARD_BLACK_OCC_IDX] == (square_bitrep(E8) | square_bitrep(H8)));
}

DOCTEST_TEST_CASE("recompute_occupied reconstructs occupancy from piece bitboards")
{
  Board board{};

  get_pieces_mut(board, PieceType::King, Color::White)  = square_bitrep(E1);
  get_pieces_mut(board, PieceType::Queen, Color::White) = square_bitrep(D1);
  get_pieces_mut(board, PieceType::Rook, Color::White)  = square_bitrep(A1) | square_bitrep(H1);

  get_pieces_mut(board, PieceType::King, Color::Black) = square_bitrep(E8);
  get_pieces_mut(board, PieceType::Pawn, Color::Black) = square_bitrep(A7) | square_bitrep(H7);

  DOCTEST_CHECK(recompute_occupied(board, Color::White) ==
                (square_bitrep(E1) | square_bitrep(D1) | square_bitrep(A1) | square_bitrep(H1)));

  DOCTEST_CHECK(recompute_occupied(board, Color::Black) ==
                (square_bitrep(E8) | square_bitrep(A7) | square_bitrep(H7)));
}

DOCTEST_TEST_CASE("board_is_valid accepts synchronized piece and occupancy bitboards")
{
  Board board{};
  init_sample_valid_board(board);

  DOCTEST_CHECK(board_is_valid(board));

  DOCTEST_CHECK(get_occupied(board, Color::White) == recompute_occupied(board, Color::White));

  DOCTEST_CHECK(get_occupied(board, Color::Black) == recompute_occupied(board, Color::Black));
}

DOCTEST_TEST_CASE("board_is_valid rejects stale white occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  get_occupied_mut(board, Color::White) &= ~square_bitrep(D1);

  DOCTEST_CHECK_FALSE(board_is_valid(board));
}

DOCTEST_TEST_CASE("board_is_valid rejects stale black occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  get_occupied_mut(board, Color::Black) |= square_bitrep(A8);

  DOCTEST_CHECK_FALSE(board_is_valid(board));
}

DOCTEST_TEST_CASE("board_is_valid rejects overlapping white and black occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  get_occupied_mut(board, Color::Black) |= square_bitrep(E1);

  DOCTEST_CHECK_FALSE(board_is_valid(board));
}

DOCTEST_TEST_CASE("square occupancy queries reflect combined occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  DOCTEST_CHECK(has_piece_at(board, E1));
  DOCTEST_CHECK(has_piece_at(board, E8));
  DOCTEST_CHECK(has_piece_at(board, D1));
  DOCTEST_CHECK(has_piece_at(board, F6));
  DOCTEST_CHECK(has_piece_at(board, H7));

  DOCTEST_CHECK_FALSE(is_empty_at(board, E1));
  DOCTEST_CHECK_FALSE(is_empty_at(board, F6));

  DOCTEST_CHECK(is_empty_at(board, H1));
  DOCTEST_CHECK(is_empty_at(board, A8));

  DOCTEST_CHECK_FALSE(has_piece_at(board, H1));
  DOCTEST_CHECK_FALSE(has_piece_at(board, A8));
}

DOCTEST_TEST_CASE("get_piece_at returns empty for empty squares")
{
  Board board{};
  init_sample_valid_board(board);

  const std::optional<Piece> piece = get_piece_at(board, H1);

  DOCTEST_CHECK_FALSE(piece.has_value());
}

DOCTEST_TEST_CASE("get_piece_at returns white pieces")
{
  Board board{};
  init_sample_valid_board(board);

  const std::optional<Piece> king = get_piece_at(board, E1);
  DOCTEST_REQUIRE(king.has_value());
  DOCTEST_CHECK(king->color == Color::White);
  DOCTEST_CHECK(king->type == PieceType::King);

  const std::optional<Piece> queen = get_piece_at(board, D1);
  DOCTEST_REQUIRE(queen.has_value());
  DOCTEST_CHECK(queen->color == Color::White);
  DOCTEST_CHECK(queen->type == PieceType::Queen);

  const std::optional<Piece> bishop = get_piece_at(board, C4);
  DOCTEST_REQUIRE(bishop.has_value());
  DOCTEST_CHECK(bishop->color == Color::White);
  DOCTEST_CHECK(bishop->type == PieceType::Bishop);
}

DOCTEST_TEST_CASE("get_piece_at returns black pieces")
{
  Board board{};
  init_sample_valid_board(board);

  const std::optional<Piece> king = get_piece_at(board, E8);
  DOCTEST_REQUIRE(king.has_value());
  DOCTEST_CHECK(king->color == Color::Black);
  DOCTEST_CHECK(king->type == PieceType::King);

  const std::optional<Piece> knight = get_piece_at(board, F6);
  DOCTEST_REQUIRE(knight.has_value());
  DOCTEST_CHECK(knight->color == Color::Black);
  DOCTEST_CHECK(knight->type == PieceType::Knight);

  const std::optional<Piece> pawn = get_piece_at(board, H7);
  DOCTEST_REQUIRE(pawn.has_value());
  DOCTEST_CHECK(pawn->color == Color::Black);
  DOCTEST_CHECK(pawn->type == PieceType::Pawn);
}

DOCTEST_TEST_CASE("get_piece_at prefers occupancy color before piece type scan")
{
  Board board{};

  // Inconsistent but intentional for this behavior test:
  // white occupancy says E4 is white, while both white queen and black queen
  // piece bitboards contain E4. get_piece_at should classify by occupancy first.
  get_pieces_mut(board, PieceType::Queen, Color::White) = square_bitrep(E4);
  get_pieces_mut(board, PieceType::Queen, Color::Black) = square_bitrep(E4);
  get_occupied_mut(board, Color::White)                 = square_bitrep(E4);

  const std::optional<Piece> piece = get_piece_at(board, E4);

  DOCTEST_REQUIRE(piece.has_value());
  DOCTEST_CHECK(piece->color == Color::White);
  DOCTEST_CHECK(piece->type == PieceType::Queen);
}

} // namespace kairos::engine
