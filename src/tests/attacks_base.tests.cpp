#include "attacks_base.h"

#include <doctest/doctest.h>

namespace kairos::engine {

namespace {

static_assert(KNIGHT_ATTACKS.size() == 64);
static_assert(KING_ATTACKS.size() == 64);
static_assert(PAWN_ATTACKS.size() == static_cast<size_t>(2 * 64));

static_assert(pawn_attack_index(H1, Color::White) == 0);
static_assert(pawn_attack_index(A8, Color::White) == 63);
static_assert(pawn_attack_index(H1, Color::Black) == 64);
static_assert(pawn_attack_index(A8, Color::Black) == 127);

static_assert(
  knight_attacks_from_bit(square_bitrep(E4)) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));

static_assert(king_attacks_from_bit(square_bitrep(E4)) == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));

static_assert(pawn_attacks_from_bit(square_bitrep(E4), Color::White) == set_bits(F5, D5));

static_assert(pawn_attacks_from_bit(square_bitrep(E4), Color::Black) == set_bits(F3, D3));

static_assert(knight_attacks(E4) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));
static_assert(king_attacks(E4) == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));
static_assert(pawn_attacks(E4, Color::White) == set_bits(F5, D5));
static_assert(pawn_attacks(E4, Color::Black) == set_bits(F3, D3));

} // namespace

TEST_CASE("base attack table sizes are stable")
{
  CHECK(KNIGHT_ATTACKS.size() == 64);
  CHECK(KING_ATTACKS.size() == 64);
  CHECK(PAWN_ATTACKS.size() == 128);
}

TEST_CASE("pawn_attack_index maps color and square to expected table slots")
{
  CHECK(pawn_attack_index(H1, Color::White) == 0);
  CHECK(pawn_attack_index(G1, Color::White) == 1);
  CHECK(pawn_attack_index(A1, Color::White) == 7);
  CHECK(pawn_attack_index(H8, Color::White) == 56);
  CHECK(pawn_attack_index(A8, Color::White) == 63);

  CHECK(pawn_attack_index(H1, Color::Black) == 64);
  CHECK(pawn_attack_index(G1, Color::Black) == 65);
  CHECK(pawn_attack_index(A1, Color::Black) == 71);
  CHECK(pawn_attack_index(H8, Color::Black) == 120);
  CHECK(pawn_attack_index(A8, Color::Black) == 127);
}

TEST_CASE("knight_attacks_from_bit returns expected center attacks")
{
  CHECK(
    knight_attacks_from_bit(square_bitrep(E4)) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));

  CHECK(
    knight_attacks_from_bit(square_bitrep(D5)) == set_bits(E7, C7, F6, B6, F4, B4, E3, C3));
}

TEST_CASE("king_attacks_from_bit returns expected center attacks")
{
  CHECK(
    king_attacks_from_bit(square_bitrep(E4)) == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));

  CHECK(
    king_attacks_from_bit(square_bitrep(D5)) == set_bits(D6, D4, E5, C5, E6, C6, E4, C4));
}

TEST_CASE("pawn_attacks_from_bit returns expected center attacks")
{
  CHECK(pawn_attacks_from_bit(square_bitrep(E4), Color::White) == set_bits(F5, D5));

  CHECK(pawn_attacks_from_bit(square_bitrep(E4), Color::Black) == set_bits(F3, D3));
}

TEST_CASE("knight attacks handle corners")
{
  CHECK(knight_attacks(H1) == set_bits(G3, F2));
  CHECK(knight_attacks(A1) == set_bits(B3, C2));
  CHECK(knight_attacks(H8) == set_bits(G6, F7));
  CHECK(knight_attacks(A8) == set_bits(B6, C7));
}

TEST_CASE("knight attacks handle edges")
{
  CHECK(knight_attacks(E1) == set_bits(F3, D3, G2, C2));
  CHECK(knight_attacks(E8) == set_bits(F6, D6, G7, C7));

  CHECK(knight_attacks(H4) == set_bits(G6, F5, F3, G2));
  CHECK(knight_attacks(A4) == set_bits(B6, C5, C3, B2));
}

TEST_CASE("knight attacks handle center squares")
{
  CHECK(knight_attacks(E4) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));

  CHECK(knight_attacks(D5) == set_bits(E7, C7, F6, B6, F4, B4, E3, C3));
}

TEST_CASE("king attacks handle corners")
{
  CHECK(king_attacks(H1) == set_bits(H2, G1, G2));
  CHECK(king_attacks(A1) == set_bits(A2, B1, B2));
  CHECK(king_attacks(H8) == set_bits(H7, G8, G7));
  CHECK(king_attacks(A8) == set_bits(A7, B8, B7));
}

TEST_CASE("king attacks handle edges")
{
  CHECK(king_attacks(E1) == set_bits(F1, D1, E2, F2, D2));
  CHECK(king_attacks(E8) == set_bits(F8, D8, E7, F7, D7));

  CHECK(king_attacks(H4) == set_bits(H5, H3, G4, G5, G3));
  CHECK(king_attacks(A4) == set_bits(A5, A3, B4, B5, B3));
}

TEST_CASE("king attacks handle center squares")
{
  CHECK(king_attacks(E4) == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));

  CHECK(king_attacks(D5) == set_bits(D6, D4, E5, C5, E6, C6, E4, C4));
}

TEST_CASE("white pawn attacks move north diagonally")
{
  CHECK(pawn_attacks(E4, Color::White) == set_bits(F5, D5));
  CHECK(pawn_attacks(H2, Color::White) == square_bitrep(G3));
  CHECK(pawn_attacks(A2, Color::White) == square_bitrep(B3));

  CHECK(pawn_attacks(H8, Color::White) == BITBOARD_EMPTY);
  CHECK(pawn_attacks(E8, Color::White) == BITBOARD_EMPTY);
  CHECK(pawn_attacks(A8, Color::White) == BITBOARD_EMPTY);
}

TEST_CASE("black pawn attacks move south diagonally")
{
  CHECK(pawn_attacks(E4, Color::Black) == set_bits(F3, D3));
  CHECK(pawn_attacks(H7, Color::Black) == square_bitrep(G6));
  CHECK(pawn_attacks(A7, Color::Black) == square_bitrep(B6));

  CHECK(pawn_attacks(H1, Color::Black) == BITBOARD_EMPTY);
  CHECK(pawn_attacks(E1, Color::Black) == BITBOARD_EMPTY);
  CHECK(pawn_attacks(A1, Color::Black) == BITBOARD_EMPTY);
}

TEST_CASE("table entries match helper generation for every square")
{
  for (Square sq = 0; sq < 64; ++sq) {
    const Bitboard bit = square_bitrep(sq);

    CHECK(knight_attacks(sq) == knight_attacks_from_bit(bit));
    CHECK(king_attacks(sq) == king_attacks_from_bit(bit));

    CHECK(pawn_attacks(sq, Color::White) == pawn_attacks_from_bit(bit, Color::White));

    CHECK(pawn_attacks(sq, Color::Black) == pawn_attacks_from_bit(bit, Color::Black));
  }
}

TEST_CASE("attack masks do not include origin square")
{
  for (Square sq = 0; sq < 64; ++sq) {
    const Bitboard origin = square_bitrep(sq);

    CHECK((knight_attacks(sq) & origin) == BITBOARD_EMPTY);
    CHECK((king_attacks(sq) & origin) == BITBOARD_EMPTY);
    CHECK((pawn_attacks(sq, Color::White) & origin) == BITBOARD_EMPTY);
    CHECK((pawn_attacks(sq, Color::Black) & origin) == BITBOARD_EMPTY);
  }
}

TEST_CASE("attack popcounts are correct for representative squares")
{
  CHECK(bitboard_popcount(knight_attacks(E4)) == 8);
  CHECK(bitboard_popcount(knight_attacks(H1)) == 2);
  CHECK(bitboard_popcount(knight_attacks(E1)) == 4);

  CHECK(bitboard_popcount(king_attacks(E4)) == 8);
  CHECK(bitboard_popcount(king_attacks(H1)) == 3);
  CHECK(bitboard_popcount(king_attacks(E1)) == 5);

  CHECK(bitboard_popcount(pawn_attacks(E4, Color::White)) == 2);
  CHECK(bitboard_popcount(pawn_attacks(H2, Color::White)) == 1);
  CHECK(bitboard_popcount(pawn_attacks(H8, Color::White)) == 0);

  CHECK(bitboard_popcount(pawn_attacks(E4, Color::Black)) == 2);
  CHECK(bitboard_popcount(pawn_attacks(A7, Color::Black)) == 1);
  CHECK(bitboard_popcount(pawn_attacks(A1, Color::Black)) == 0);
}

TEST_CASE("base attacks are independent of board occupancy")
{
  const Bitboard knight = knight_attacks(E4);
  const Bitboard king   = king_attacks(E4);
  const Bitboard white  = pawn_attacks(E4, Color::White);
  const Bitboard black  = pawn_attacks(E4, Color::Black);

  CHECK(knight == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));
  CHECK(king == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));
  CHECK(white == set_bits(F5, D5));
  CHECK(black == set_bits(F3, D3));
}

} // namespace kairos::engine
