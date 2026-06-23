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

TEST_CASE("board layout constants match expected raw-array layout")
{
  CHECK(PIECE_TYPE_COUNT == 6);
  CHECK(COLOR_COUNT == 2);
  CHECK(BOARD_PIECE_BB_COUNT == 12);
  CHECK(BOARD_WHITE_OCC_IDX == 12);
  CHECK(BOARD_BLACK_OCC_IDX == 13);
  CHECK(BOARD_SIZE == 14);

  CHECK(sizeof(Board) == sizeof(Bitboard) * BOARD_SIZE);
  CHECK(alignof(Board) == alignof(Bitboard));
}

TEST_CASE("board_piece_index maps piece type and color to expected slots")
{
  CHECK(board_piece_index(PieceType::Pawn, Color::White) == 0);
  CHECK(board_piece_index(PieceType::Pawn, Color::Black) == 1);

  CHECK(board_piece_index(PieceType::Knight, Color::White) == 2);
  CHECK(board_piece_index(PieceType::Knight, Color::Black) == 3);

  CHECK(board_piece_index(PieceType::Bishop, Color::White) == 4);
  CHECK(board_piece_index(PieceType::Bishop, Color::Black) == 5);

  CHECK(board_piece_index(PieceType::Rook, Color::White) == 6);
  CHECK(board_piece_index(PieceType::Rook, Color::Black) == 7);

  CHECK(board_piece_index(PieceType::Queen, Color::White) == 8);
  CHECK(board_piece_index(PieceType::Queen, Color::Black) == 9);

  CHECK(board_piece_index(PieceType::King, Color::White) == 10);
  CHECK(board_piece_index(PieceType::King, Color::Black) == 11);
}

TEST_CASE("board_occupied_index maps colors to occupied slots")
{
  CHECK(board_occupied_index(Color::White) == BOARD_WHITE_OCC_IDX);
  CHECK(board_occupied_index(Color::Black) == BOARD_BLACK_OCC_IDX);
}

TEST_CASE("empty board has no pieces and is valid")
{
  Board board{};

  CHECK(get_occupied(board, Color::White) == BITBOARD_EMPTY);
  CHECK(get_occupied(board, Color::Black) == BITBOARD_EMPTY);
  CHECK(get_occupied(board) == BITBOARD_EMPTY);
  CHECK(get_unoccupied(board) == BITBOARD_FULL);

  for (const PieceType piece_type : PIECE_TYPES) {
    CHECK(get_pieces(board, piece_type, Color::White) == BITBOARD_EMPTY);
    CHECK(get_pieces(board, piece_type, Color::Black) == BITBOARD_EMPTY);
  }

  CHECK(board_is_valid(board));
}

TEST_CASE("mutable piece accessors modify expected board slots")
{
  Board board{};

  get_pieces_mut(board, PieceType::Knight, Color::White) = square_bitrep(F3);
  get_pieces_mut(board, PieceType::Queen, Color::Black)  = square_bitrep(D8);

  CHECK(get_pieces(board, PieceType::Knight, Color::White) == square_bitrep(F3));
  CHECK(get_pieces(board, PieceType::Queen, Color::Black) == square_bitrep(D8));

  CHECK(board[board_piece_index(PieceType::Knight, Color::White)] == square_bitrep(F3));
  CHECK(board[board_piece_index(PieceType::Queen, Color::Black)] == square_bitrep(D8));
}

TEST_CASE("mutable occupied accessors modify expected board slots")
{
  Board board{};

  get_occupied_mut(board, Color::White) = square_bitrep(E1) | square_bitrep(A1);
  get_occupied_mut(board, Color::Black) = square_bitrep(E8) | square_bitrep(H8);

  CHECK(get_occupied(board, Color::White) == (square_bitrep(E1) | square_bitrep(A1)));
  CHECK(get_occupied(board, Color::Black) == (square_bitrep(E8) | square_bitrep(H8)));

  CHECK(get_occupied(board) ==
                (square_bitrep(E1) | square_bitrep(A1) | square_bitrep(E8) | square_bitrep(H8)));

  CHECK(board[BOARD_WHITE_OCC_IDX] == (square_bitrep(E1) | square_bitrep(A1)));
  CHECK(board[BOARD_BLACK_OCC_IDX] == (square_bitrep(E8) | square_bitrep(H8)));
}

TEST_CASE("recompute_occupied reconstructs occupancy from piece bitboards")
{
  Board board{};

  get_pieces_mut(board, PieceType::King, Color::White)  = square_bitrep(E1);
  get_pieces_mut(board, PieceType::Queen, Color::White) = square_bitrep(D1);
  get_pieces_mut(board, PieceType::Rook, Color::White)  = square_bitrep(A1) | square_bitrep(H1);

  get_pieces_mut(board, PieceType::King, Color::Black) = square_bitrep(E8);
  get_pieces_mut(board, PieceType::Pawn, Color::Black) = square_bitrep(A7) | square_bitrep(H7);

  CHECK(recompute_occupied(board, Color::White) ==
                (square_bitrep(E1) | square_bitrep(D1) | square_bitrep(A1) | square_bitrep(H1)));

  CHECK(recompute_occupied(board, Color::Black) ==
                (square_bitrep(E8) | square_bitrep(A7) | square_bitrep(H7)));
}

TEST_CASE("board_is_valid accepts synchronized piece and occupancy bitboards")
{
  Board board{};
  init_sample_valid_board(board);

  CHECK(board_is_valid(board));

  CHECK(get_occupied(board, Color::White) == recompute_occupied(board, Color::White));

  CHECK(get_occupied(board, Color::Black) == recompute_occupied(board, Color::Black));
}

TEST_CASE("board_is_valid rejects stale white occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  get_occupied_mut(board, Color::White) &= ~square_bitrep(D1);

  DOCTEST_CHECK_FALSE(board_is_valid(board));
}

TEST_CASE("board_is_valid rejects stale black occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  get_occupied_mut(board, Color::Black) |= square_bitrep(A8);

  DOCTEST_CHECK_FALSE(board_is_valid(board));
}

TEST_CASE("board_is_valid rejects overlapping white and black occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  get_occupied_mut(board, Color::Black) |= square_bitrep(E1);

  DOCTEST_CHECK_FALSE(board_is_valid(board));
}

TEST_CASE("square occupancy queries reflect combined occupancy")
{
  Board board{};
  init_sample_valid_board(board);

  CHECK(has_piece_at(board, E1));
  CHECK(has_piece_at(board, E8));
  CHECK(has_piece_at(board, D1));
  CHECK(has_piece_at(board, F6));
  CHECK(has_piece_at(board, H7));

  DOCTEST_CHECK_FALSE(is_empty_at(board, E1));
  DOCTEST_CHECK_FALSE(is_empty_at(board, F6));

  CHECK(is_empty_at(board, H1));
  CHECK(is_empty_at(board, A8));

  DOCTEST_CHECK_FALSE(has_piece_at(board, H1));
  DOCTEST_CHECK_FALSE(has_piece_at(board, A8));
}

TEST_CASE("get_piece_at returns empty for empty squares")
{
  Board board{};
  init_sample_valid_board(board);

  const std::optional<Piece> piece = get_piece_at(board, H1);

  DOCTEST_CHECK_FALSE(piece.has_value());
}

TEST_CASE("get_piece_at returns white pieces")
{
  Board board{};
  init_sample_valid_board(board);

  const std::optional<Piece> king = get_piece_at(board, E1);
  REQUIRE(king.has_value());
  CHECK(king->color == Color::White);
  CHECK(king->type == PieceType::King);

  const std::optional<Piece> queen = get_piece_at(board, D1);
  REQUIRE(queen.has_value());
  CHECK(queen->color == Color::White);
  CHECK(queen->type == PieceType::Queen);

  const std::optional<Piece> bishop = get_piece_at(board, C4);
  REQUIRE(bishop.has_value());
  CHECK(bishop->color == Color::White);
  CHECK(bishop->type == PieceType::Bishop);
}

TEST_CASE("get_piece_at returns black pieces")
{
  Board board{};
  init_sample_valid_board(board);

  const std::optional<Piece> king = get_piece_at(board, E8);
  REQUIRE(king.has_value());
  CHECK(king->color == Color::Black);
  CHECK(king->type == PieceType::King);

  const std::optional<Piece> knight = get_piece_at(board, F6);
  REQUIRE(knight.has_value());
  CHECK(knight->color == Color::Black);
  CHECK(knight->type == PieceType::Knight);

  const std::optional<Piece> pawn = get_piece_at(board, H7);
  REQUIRE(pawn.has_value());
  CHECK(pawn->color == Color::Black);
  CHECK(pawn->type == PieceType::Pawn);
}

TEST_CASE("get_piece_at prefers occupancy color before piece type scan")
{
  Board board{};

  // Inconsistent but intentional for this behavior test:
  // white occupancy says E4 is white, while both white queen and black queen
  // piece bitboards contain E4. get_piece_at should classify by occupancy first.
  get_pieces_mut(board, PieceType::Queen, Color::White) = square_bitrep(E4);
  get_pieces_mut(board, PieceType::Queen, Color::Black) = square_bitrep(E4);
  get_occupied_mut(board, Color::White)                 = square_bitrep(E4);

  const std::optional<Piece> piece = get_piece_at(board, E4);

  REQUIRE(piece.has_value());
  CHECK(piece->color == Color::White);
  CHECK(piece->type == PieceType::Queen);
}

} // namespace kairos::engine
