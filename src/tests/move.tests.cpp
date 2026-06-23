#include "move.h"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>

namespace kairos::engine {

namespace {

static_assert(MAX_MOVES == 255);

static_assert(MOVE_TO_SHIFT == 0);
static_assert(MOVE_FROM_SHIFT == 6);
static_assert(MOVE_FLAG_SHIFT == 12);
static_assert(MOVE_MOVED_PTYPE_SHIFT == 16);
static_assert(MOVE_CAPTURED_PTYPE_SHIFT == 19);

static_assert(MOVE_SQUARE_MASK == 0x3F);
static_assert(MOVE_FLAG_MASK == 0xF);
static_assert(MOVE_PTYPE_MASK == 0x7);

static_assert(NULL_MOVE == Move{0});

static_assert(is_valid_move_flag(0));
static_assert(is_valid_move_flag(15));
static_assert(!is_valid_move_flag(16));

static_assert(is_valid_piece_type(PieceType::Pawn));
static_assert(is_valid_piece_type(PieceType::Knight));
static_assert(is_valid_piece_type(PieceType::Bishop));
static_assert(is_valid_piece_type(PieceType::Rook));
static_assert(is_valid_piece_type(PieceType::Queen));
static_assert(is_valid_piece_type(PieceType::King));
static_assert(!is_valid_piece_type(static_cast<PieceType>(6)));

static_assert(!flag_is_capture(QUIET_FLAG));
static_assert(!flag_is_capture(DOUBLE_PAWN_PUSH_FLAG));
static_assert(!flag_is_capture(KING_CASTLE_FLAG));
static_assert(!flag_is_capture(QUEEN_CASTLE_FLAG));
static_assert(flag_is_capture(CAPTURE_FLAG));
static_assert(flag_is_capture(EP_CAPTURE_FLAG));
static_assert(!flag_is_capture(KNIGHT_PROMO_FLAG));
static_assert(!flag_is_capture(BISHOP_PROMO_FLAG));
static_assert(!flag_is_capture(ROOK_PROMO_FLAG));
static_assert(!flag_is_capture(QUEEN_PROMO_FLAG));
static_assert(flag_is_capture(KNIGHT_PROMO_CAPTURE_FLAG));
static_assert(flag_is_capture(BISHOP_PROMO_CAPTURE_FLAG));
static_assert(flag_is_capture(ROOK_PROMO_CAPTURE_FLAG));
static_assert(flag_is_capture(QUEEN_PROMO_CAPTURE_FLAG));

static_assert(!flag_is_pawn_promotion(QUIET_FLAG));
static_assert(!flag_is_pawn_promotion(DOUBLE_PAWN_PUSH_FLAG));
static_assert(!flag_is_pawn_promotion(KING_CASTLE_FLAG));
static_assert(!flag_is_pawn_promotion(QUEEN_CASTLE_FLAG));
static_assert(!flag_is_pawn_promotion(CAPTURE_FLAG));
static_assert(!flag_is_pawn_promotion(EP_CAPTURE_FLAG));
static_assert(flag_is_pawn_promotion(KNIGHT_PROMO_FLAG));
static_assert(flag_is_pawn_promotion(BISHOP_PROMO_FLAG));
static_assert(flag_is_pawn_promotion(ROOK_PROMO_FLAG));
static_assert(flag_is_pawn_promotion(QUEEN_PROMO_FLAG));
static_assert(flag_is_pawn_promotion(KNIGHT_PROMO_CAPTURE_FLAG));
static_assert(flag_is_pawn_promotion(BISHOP_PROMO_CAPTURE_FLAG));
static_assert(flag_is_pawn_promotion(ROOK_PROMO_CAPTURE_FLAG));
static_assert(flag_is_pawn_promotion(QUEEN_PROMO_CAPTURE_FLAG));

constexpr Move QUIET_E2_E4 = create_move(E2, E4, QUIET_FLAG, PieceType::Pawn);

static_assert(move_from_square(QUIET_E2_E4) == E2);
static_assert(move_to_square(QUIET_E2_E4) == E4);
static_assert(move_flag(QUIET_E2_E4) == QUIET_FLAG);
static_assert(moved_piece_type(QUIET_E2_E4) == PieceType::Pawn);
static_assert(!move_is_capture(QUIET_E2_E4));
static_assert(!move_is_pawn_promotion(QUIET_E2_E4));

constexpr Move CAPTURE_E4_D5 =
  create_capture_move(E4, D5, CAPTURE_FLAG, PieceType::Pawn, PieceType::Knight);

static_assert(move_from_square(CAPTURE_E4_D5) == E4);
static_assert(move_to_square(CAPTURE_E4_D5) == D5);
static_assert(move_flag(CAPTURE_E4_D5) == CAPTURE_FLAG);
static_assert(moved_piece_type(CAPTURE_E4_D5) == PieceType::Pawn);
static_assert(captured_piece_type(CAPTURE_E4_D5) == PieceType::Knight);
static_assert(move_is_capture(CAPTURE_E4_D5));
static_assert(!move_is_pawn_promotion(CAPTURE_E4_D5));

} // namespace

TEST_CASE("move encoding constants are stable")
{
  CHECK(MOVE_TO_SHIFT == 0);
  CHECK(MOVE_FROM_SHIFT == 6);
  CHECK(MOVE_FLAG_SHIFT == 12);
  CHECK(MOVE_MOVED_PTYPE_SHIFT == 16);
  CHECK(MOVE_CAPTURED_PTYPE_SHIFT == 19);

  CHECK(MOVE_SQUARE_MASK == 0x3F);
  CHECK(MOVE_FLAG_MASK == 0xF);
  CHECK(MOVE_PTYPE_MASK == 0x7);

  CHECK(NULL_MOVE == Move{0});
}

TEST_CASE("move flag values are stable")
{
  CHECK(QUIET_FLAG == 0b0000);
  CHECK(DOUBLE_PAWN_PUSH_FLAG == 0b0001);
  CHECK(KING_CASTLE_FLAG == 0b0010);
  CHECK(QUEEN_CASTLE_FLAG == 0b0011);

  CHECK(CAPTURE_FLAG == 0b0100);
  CHECK(EP_CAPTURE_FLAG == 0b0101);

  CHECK(KNIGHT_PROMO_FLAG == 0b1000);
  CHECK(BISHOP_PROMO_FLAG == 0b1001);
  CHECK(ROOK_PROMO_FLAG == 0b1010);
  CHECK(QUEEN_PROMO_FLAG == 0b1011);

  CHECK(KNIGHT_PROMO_CAPTURE_FLAG == 0b1100);
  CHECK(BISHOP_PROMO_CAPTURE_FLAG == 0b1101);
  CHECK(ROOK_PROMO_CAPTURE_FLAG == 0b1110);
  CHECK(QUEEN_PROMO_CAPTURE_FLAG == 0b1111);
}

TEST_CASE("is_valid_move_flag accepts only four-bit flags")
{
  for (U32 flag = 0; flag <= 15; ++flag) {
    CHECK(is_valid_move_flag(flag));
  }

  DOCTEST_CHECK_FALSE(is_valid_move_flag(16));
  DOCTEST_CHECK_FALSE(is_valid_move_flag(17));
  DOCTEST_CHECK_FALSE(is_valid_move_flag(255));
}

TEST_CASE("is_valid_piece_type accepts only defined piece types")
{
  CHECK(is_valid_piece_type(PieceType::Pawn));
  CHECK(is_valid_piece_type(PieceType::Knight));
  CHECK(is_valid_piece_type(PieceType::Bishop));
  CHECK(is_valid_piece_type(PieceType::Rook));
  CHECK(is_valid_piece_type(PieceType::Queen));
  CHECK(is_valid_piece_type(PieceType::King));

  DOCTEST_CHECK_FALSE(is_valid_piece_type(static_cast<PieceType>(6)));
  DOCTEST_CHECK_FALSE(is_valid_piece_type(static_cast<PieceType>(7)));
}

TEST_CASE("flag_is_capture identifies capture flags")
{
  DOCTEST_CHECK_FALSE(flag_is_capture(QUIET_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_capture(DOUBLE_PAWN_PUSH_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_capture(KING_CASTLE_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_capture(QUEEN_CASTLE_FLAG));

  CHECK(flag_is_capture(CAPTURE_FLAG));
  CHECK(flag_is_capture(EP_CAPTURE_FLAG));

  DOCTEST_CHECK_FALSE(flag_is_capture(KNIGHT_PROMO_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_capture(BISHOP_PROMO_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_capture(ROOK_PROMO_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_capture(QUEEN_PROMO_FLAG));

  CHECK(flag_is_capture(KNIGHT_PROMO_CAPTURE_FLAG));
  CHECK(flag_is_capture(BISHOP_PROMO_CAPTURE_FLAG));
  CHECK(flag_is_capture(ROOK_PROMO_CAPTURE_FLAG));
  CHECK(flag_is_capture(QUEEN_PROMO_CAPTURE_FLAG));
}

TEST_CASE("flag_is_pawn_promotion identifies promotion flags")
{
  DOCTEST_CHECK_FALSE(flag_is_pawn_promotion(QUIET_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_pawn_promotion(DOUBLE_PAWN_PUSH_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_pawn_promotion(KING_CASTLE_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_pawn_promotion(QUEEN_CASTLE_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_pawn_promotion(CAPTURE_FLAG));
  DOCTEST_CHECK_FALSE(flag_is_pawn_promotion(EP_CAPTURE_FLAG));

  CHECK(flag_is_pawn_promotion(KNIGHT_PROMO_FLAG));
  CHECK(flag_is_pawn_promotion(BISHOP_PROMO_FLAG));
  CHECK(flag_is_pawn_promotion(ROOK_PROMO_FLAG));
  CHECK(flag_is_pawn_promotion(QUEEN_PROMO_FLAG));

  CHECK(flag_is_pawn_promotion(KNIGHT_PROMO_CAPTURE_FLAG));
  CHECK(flag_is_pawn_promotion(BISHOP_PROMO_CAPTURE_FLAG));
  CHECK(flag_is_pawn_promotion(ROOK_PROMO_CAPTURE_FLAG));
  CHECK(flag_is_pawn_promotion(QUEEN_PROMO_CAPTURE_FLAG));
}

TEST_CASE("create_move encodes quiet moves")
{
  const Move move = create_move(E2, E4, QUIET_FLAG, PieceType::Pawn);

  CHECK(move_from_square(move) == E2);
  CHECK(move_to_square(move) == E4);
  CHECK(move_flag(move) == QUIET_FLAG);
  CHECK(moved_piece_type(move) == PieceType::Pawn);

  DOCTEST_CHECK_FALSE(move_is_capture(move));
  DOCTEST_CHECK_FALSE(move_is_pawn_promotion(move));

  const Move expected = (static_cast<U32>(PieceType::Pawn) << MOVE_MOVED_PTYPE_SHIFT) |
                        (QUIET_FLAG << MOVE_FLAG_SHIFT) |
                        (static_cast<U32>(E2) << MOVE_FROM_SHIFT) |
                        (static_cast<U32>(E4) << MOVE_TO_SHIFT);

  CHECK(move == expected);
}

TEST_CASE("create_move encodes special non-capture moves")
{
  const Move double_push = create_move(E2, E4, DOUBLE_PAWN_PUSH_FLAG, PieceType::Pawn);

  CHECK(move_from_square(double_push) == E2);
  CHECK(move_to_square(double_push) == E4);
  CHECK(move_flag(double_push) == DOUBLE_PAWN_PUSH_FLAG);
  CHECK(moved_piece_type(double_push) == PieceType::Pawn);
  DOCTEST_CHECK_FALSE(move_is_capture(double_push));
  DOCTEST_CHECK_FALSE(move_is_pawn_promotion(double_push));

  const Move king_castle = create_move(E1, G1, KING_CASTLE_FLAG, PieceType::King);

  CHECK(move_from_square(king_castle) == E1);
  CHECK(move_to_square(king_castle) == G1);
  CHECK(move_flag(king_castle) == KING_CASTLE_FLAG);
  CHECK(moved_piece_type(king_castle) == PieceType::King);
  DOCTEST_CHECK_FALSE(move_is_capture(king_castle));

  const Move queen_castle = create_move(E8, C8, QUEEN_CASTLE_FLAG, PieceType::King);

  CHECK(move_from_square(queen_castle) == E8);
  CHECK(move_to_square(queen_castle) == C8);
  CHECK(move_flag(queen_castle) == QUEEN_CASTLE_FLAG);
  CHECK(moved_piece_type(queen_castle) == PieceType::King);
  DOCTEST_CHECK_FALSE(move_is_capture(queen_castle));
}

TEST_CASE("create_move encodes non-capture promotions")
{
  const std::array<Move, 4> moves{
    create_move(E7, E8, KNIGHT_PROMO_FLAG, PieceType::Pawn),
    create_move(E7, E8, BISHOP_PROMO_FLAG, PieceType::Pawn),
    create_move(E7, E8, ROOK_PROMO_FLAG, PieceType::Pawn),
    create_move(E7, E8, QUEEN_PROMO_FLAG, PieceType::Pawn),
  };

  const std::array<U32, 4> flags{
    KNIGHT_PROMO_FLAG,
    BISHOP_PROMO_FLAG,
    ROOK_PROMO_FLAG,
    QUEEN_PROMO_FLAG,
  };

  for (std::size_t i = 0; i < moves.size(); ++i) {
    CHECK(move_from_square(moves[i]) == E7);
    CHECK(move_to_square(moves[i]) == E8);
    CHECK(move_flag(moves[i]) == flags[i]);
    CHECK(moved_piece_type(moves[i]) == PieceType::Pawn);
    DOCTEST_CHECK_FALSE(move_is_capture(moves[i]));
    CHECK(move_is_pawn_promotion(moves[i]));
  }
}

TEST_CASE("create_capture_move encodes ordinary captures")
{
  const Move move = create_capture_move(E4, D5, CAPTURE_FLAG, PieceType::Pawn, PieceType::Knight);

  CHECK(move_from_square(move) == E4);
  CHECK(move_to_square(move) == D5);
  CHECK(move_flag(move) == CAPTURE_FLAG);
  CHECK(moved_piece_type(move) == PieceType::Pawn);
  CHECK(captured_piece_type(move) == PieceType::Knight);

  CHECK(move_is_capture(move));
  DOCTEST_CHECK_FALSE(move_is_pawn_promotion(move));

  const Move expected = (static_cast<U32>(PieceType::Knight) << MOVE_CAPTURED_PTYPE_SHIFT) |
                        (static_cast<U32>(PieceType::Pawn) << MOVE_MOVED_PTYPE_SHIFT) |
                        (CAPTURE_FLAG << MOVE_FLAG_SHIFT) |
                        (static_cast<U32>(E4) << MOVE_FROM_SHIFT) |
                        (static_cast<U32>(D5) << MOVE_TO_SHIFT);

  CHECK(move == expected);
}

TEST_CASE("create_capture_move encodes en passant captures")
{
  const Move move = create_capture_move(E5, D6, EP_CAPTURE_FLAG, PieceType::Pawn, PieceType::Pawn);

  CHECK(move_from_square(move) == E5);
  CHECK(move_to_square(move) == D6);
  CHECK(move_flag(move) == EP_CAPTURE_FLAG);
  CHECK(moved_piece_type(move) == PieceType::Pawn);
  CHECK(captured_piece_type(move) == PieceType::Pawn);

  CHECK(move_is_capture(move));
  DOCTEST_CHECK_FALSE(move_is_pawn_promotion(move));
}

TEST_CASE("create_capture_move encodes promotion captures")
{
  const std::array<Move, 4> moves{
    create_capture_move(E7, D8, KNIGHT_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Rook),
    create_capture_move(E7, D8, BISHOP_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Rook),
    create_capture_move(E7, D8, ROOK_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Rook),
    create_capture_move(E7, D8, QUEEN_PROMO_CAPTURE_FLAG, PieceType::Pawn, PieceType::Rook),
  };

  const std::array<U32, 4> flags{
    KNIGHT_PROMO_CAPTURE_FLAG,
    BISHOP_PROMO_CAPTURE_FLAG,
    ROOK_PROMO_CAPTURE_FLAG,
    QUEEN_PROMO_CAPTURE_FLAG,
  };

  for (std::size_t i = 0; i < moves.size(); ++i) {
    CHECK(move_from_square(moves[i]) == E7);
    CHECK(move_to_square(moves[i]) == D8);
    CHECK(move_flag(moves[i]) == flags[i]);
    CHECK(moved_piece_type(moves[i]) == PieceType::Pawn);
    CHECK(captured_piece_type(moves[i]) == PieceType::Rook);
    CHECK(move_is_capture(moves[i]));
    CHECK(move_is_pawn_promotion(moves[i]));
  }
}

TEST_CASE("move_from_square and move_to_square decode all square values")
{
  for (Square from = 0; from < 64; ++from) {
    for (Square to = 0; to < 64; ++to) {
      const Move move = create_move(from, to, QUIET_FLAG, PieceType::Knight);

      CHECK(move_from_square(move) == from);
      CHECK(move_to_square(move) == to);
    }
  }
}

TEST_CASE("moved_piece_type decodes all piece types")
{
  for (const PieceType piece_type : PIECE_TYPES) {
    const Move move = create_move(A1, H8, QUIET_FLAG, piece_type);

    CHECK(moved_piece_type(move) == piece_type);
  }
}

TEST_CASE("captured_piece_type decodes all piece types")
{
  for (const PieceType captured_type : PIECE_TYPES) {
    const Move move = create_capture_move(A1, H8, CAPTURE_FLAG, PieceType::Queen, captured_type);

    CHECK(captured_piece_type(move) == captured_type);
  }
}

TEST_CASE("MoveBuffer starts empty")
{
  const MoveBuffer buffer{};

  CHECK(buffer.empty());
  CHECK(buffer.length() == 0);
  CHECK(buffer.begin() == buffer.end());
}

TEST_CASE("MoveBuffer appends and indexes moves")
{
  MoveBuffer buffer{};

  const Move first  = create_move(E2, E4, QUIET_FLAG, PieceType::Pawn);
  const Move second = create_move(G1, F3, QUIET_FLAG, PieceType::Knight);
  const Move third  = create_capture_move(E4, D5, CAPTURE_FLAG, PieceType::Pawn, PieceType::Pawn);

  buffer.append(first);
  buffer.append(second);
  buffer.append(third);

  DOCTEST_CHECK_FALSE(buffer.empty());
  CHECK(buffer.length() == 3);

  CHECK(buffer[0] == first);
  CHECK(buffer[1] == second);
  CHECK(buffer[2] == third);
}

TEST_CASE("MoveBuffer supports range-for iteration")
{
  MoveBuffer buffer{};

  const Move first  = create_move(E2, E4, QUIET_FLAG, PieceType::Pawn);
  const Move second = create_move(G1, F3, QUIET_FLAG, PieceType::Knight);
  const Move third  = create_capture_move(E4, D5, CAPTURE_FLAG, PieceType::Pawn, PieceType::Pawn);

  buffer.append(first);
  buffer.append(second);
  buffer.append(third);

  std::array<Move, 3> seen{};
  std::size_t         count = 0;

  for (const Move move : buffer) {
    REQUIRE(count < seen.size());
    seen[count] = move;
    ++count;
  }

  REQUIRE(count == 3);
  CHECK(seen[0] == first);
  CHECK(seen[1] == second);
  CHECK(seen[2] == third);
}

TEST_CASE("MoveBuffer clear resets logical length without requiring storage mutation")
{
  MoveBuffer buffer{};

  buffer.append(create_move(E2, E4, QUIET_FLAG, PieceType::Pawn));
  buffer.append(create_move(G1, F3, QUIET_FLAG, PieceType::Knight));

  REQUIRE(buffer.length() == 2);

  buffer.clear();

  CHECK(buffer.empty());
  CHECK(buffer.length() == 0);
  CHECK(buffer.begin() == buffer.end());

  buffer.append(create_move(A2, A4, DOUBLE_PAWN_PUSH_FLAG, PieceType::Pawn));

  CHECK(buffer.length() == 1);
  CHECK(move_from_square(buffer[0]) == A2);
  CHECK(move_to_square(buffer[0]) == A4);
  CHECK(move_flag(buffer[0]) == DOUBLE_PAWN_PUSH_FLAG);
}

} // namespace kairos::engine
