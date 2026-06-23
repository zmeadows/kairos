#include "pins.h"

#include <doctest/doctest.h>

namespace kairos::engine {

namespace {

[[nodiscard]] constexpr Bitboard bit(Square sq) noexcept
{
  return square_bitrep(sq);
}

constexpr void put_kings(Board& board, Square white_king, Square black_king) noexcept
{
  clear_board(board);
  put_piece(board, PieceType::King, Color::White, white_king);
  put_piece(board, PieceType::King, Color::Black, black_king);
}

void check_empty_constraints(const Pins& pins, Bitboard expected_constrained_squares)
{
  for (Square sq = 0; sq < 64; ++sq) {
    if ((expected_constrained_squares & bit(sq)) == 0) {
      CHECK(pins.constraint(sq) == BITBOARD_EMPTY);
    }
  }
}

void check_no_pins(const Pins& pins)
{
  CHECK(pins.diagonal == BITBOARD_EMPTY);
  CHECK(pins.orthogonal == BITBOARD_EMPTY);
  CHECK(pins.pinned() == BITBOARD_EMPTY);

  for (Square sq = 0; sq < 64; ++sq) {
    CHECK_FALSE(pins.is_pinned(sq));
    CHECK(pins.constraint(sq) == BITBOARD_EMPTY);
  }
}

} // namespace

TEST_CASE("find_pins returns no pins for quiet unaligned material")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Knight, Color::White, C3);
  put_piece(board, PieceType::Bishop, Color::White, G2);
  put_piece(board, PieceType::Rook, Color::Black, A6);
  put_piece(board, PieceType::Bishop, Color::Black, H6);

  const Pins pins = find_pins(board, Color::White);

  check_no_pins(pins);
}

TEST_CASE("find_pins detects an orthogonal file pin by a rook")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Knight, Color::White, E2);
  put_piece(board, PieceType::Rook, Color::Black, E8);

  const Pins pins = find_pins(board, Color::White);

  CHECK(pins.diagonal == BITBOARD_EMPTY);
  CHECK(pins.orthogonal == bit(E2));
  CHECK(pins.pinned() == bit(E2));
  CHECK(pins.is_pinned(E2));
  CHECK_FALSE(pins.is_pinned(E3));

  CHECK(pins.constraint(E2) == set_bits(E2, E3, E4, E5, E6, E7, E8));
  check_empty_constraints(pins, bit(E2));
}

TEST_CASE("find_pins detects an orthogonal rank pin by a queen")
{
  Board board{};
  put_kings(board, H4, H8);

  put_piece(board, PieceType::Bishop, Color::White, F4);
  put_piece(board, PieceType::Queen, Color::Black, A4);

  const Pins pins = find_pins(board, Color::White);

  CHECK(pins.diagonal == BITBOARD_EMPTY);
  CHECK(pins.orthogonal == bit(F4));
  CHECK(pins.pinned() == bit(F4));
  CHECK(pins.is_pinned(F4));

  CHECK(pins.constraint(F4) == set_bits(G4, F4, E4, D4, C4, B4, A4));
  check_empty_constraints(pins, bit(F4));
}

TEST_CASE("find_pins detects a diagonal pin by a bishop")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Knight, Color::White, F2);
  put_piece(board, PieceType::Bishop, Color::Black, H4);

  const Pins pins = find_pins(board, Color::White);

  CHECK(pins.diagonal == bit(F2));
  CHECK(pins.orthogonal == BITBOARD_EMPTY);
  CHECK(pins.pinned() == bit(F2));
  CHECK(pins.is_pinned(F2));

  CHECK(pins.constraint(F2) == set_bits(F2, G3, H4));
  check_empty_constraints(pins, bit(F2));
}

TEST_CASE("find_pins detects a diagonal pin by a queen for black")
{
  Board board{};
  put_kings(board, A1, D8);

  put_piece(board, PieceType::Knight, Color::Black, E7);
  put_piece(board, PieceType::Queen, Color::White, H4);

  const Pins pins = find_pins(board, Color::Black);

  CHECK(pins.diagonal == bit(E7));
  CHECK(pins.orthogonal == BITBOARD_EMPTY);
  CHECK(pins.pinned() == bit(E7));
  CHECK(pins.is_pinned(E7));

  CHECK(pins.constraint(E7) == set_bits(E7, F6, G5, H4));
  check_empty_constraints(pins, bit(E7));
}

TEST_CASE("find_pins does not report a direct slider check as a pin")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Rook, Color::Black, E8);

  const Pins pins = find_pins(board, Color::White);

  check_no_pins(pins);
}

TEST_CASE("find_pins does not report a pin with two friendly blockers")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Knight, Color::White, E2);
  put_piece(board, PieceType::Bishop, Color::White, E3);
  put_piece(board, PieceType::Rook, Color::Black, E8);

  const Pins pins = find_pins(board, Color::White);

  check_no_pins(pins);
}

TEST_CASE("find_pins does not report a pin when an enemy blocker is before the slider")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Knight, Color::White, E2);
  put_piece(board, PieceType::Knight, Color::Black, E3);
  put_piece(board, PieceType::Rook, Color::Black, E8);

  const Pins pins = find_pins(board, Color::White);

  check_no_pins(pins);
}

TEST_CASE("find_pins separates simultaneous diagonal and orthogonal pins")
{
  Board board{};
  put_kings(board, D1, A8);

  put_piece(board, PieceType::Bishop, Color::White, D2);
  put_piece(board, PieceType::Knight, Color::White, E2);

  put_piece(board, PieceType::Rook, Color::Black, D8);
  put_piece(board, PieceType::Bishop, Color::Black, H5);

  const Pins pins = find_pins(board, Color::White);

  CHECK(pins.diagonal == bit(E2));
  CHECK(pins.orthogonal == bit(D2));
  CHECK(pins.pinned() == set_bits(D2, E2));

  CHECK(pins.is_pinned(D2));
  CHECK(pins.is_pinned(E2));
  CHECK_FALSE(pins.is_pinned(D3));
  CHECK_FALSE(pins.is_pinned(F3));

  CHECK(pins.constraint(D2) == set_bits(D2, D3, D4, D5, D6, D7, D8));
  CHECK(pins.constraint(E2) == set_bits(E2, F3, G4, H5));
  check_empty_constraints(pins, set_bits(D2, E2));
}

TEST_CASE("find_pins ignores friendly sliders that line up with the king")
{
  Board board{};
  put_kings(board, E1, H8);

  put_piece(board, PieceType::Knight, Color::White, E2);
  put_piece(board, PieceType::Rook, Color::White, E8);

  const Pins pins = find_pins(board, Color::White);

  check_no_pins(pins);
}

} // namespace kairos::engine
