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

DOCTEST_TEST_CASE("base attack table sizes are stable")
{
  DOCTEST_CHECK(KNIGHT_ATTACKS.size() == 64);
  DOCTEST_CHECK(KING_ATTACKS.size() == 64);
  DOCTEST_CHECK(PAWN_ATTACKS.size() == 128);
}

DOCTEST_TEST_CASE("pawn_attack_index maps color and square to expected table slots")
{
  DOCTEST_CHECK(pawn_attack_index(H1, Color::White) == 0);
  DOCTEST_CHECK(pawn_attack_index(G1, Color::White) == 1);
  DOCTEST_CHECK(pawn_attack_index(A1, Color::White) == 7);
  DOCTEST_CHECK(pawn_attack_index(H8, Color::White) == 56);
  DOCTEST_CHECK(pawn_attack_index(A8, Color::White) == 63);

  DOCTEST_CHECK(pawn_attack_index(H1, Color::Black) == 64);
  DOCTEST_CHECK(pawn_attack_index(G1, Color::Black) == 65);
  DOCTEST_CHECK(pawn_attack_index(A1, Color::Black) == 71);
  DOCTEST_CHECK(pawn_attack_index(H8, Color::Black) == 120);
  DOCTEST_CHECK(pawn_attack_index(A8, Color::Black) == 127);
}

DOCTEST_TEST_CASE("knight_attacks_from_bit returns expected center attacks")
{
  DOCTEST_CHECK(
    knight_attacks_from_bit(square_bitrep(E4)) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));

  DOCTEST_CHECK(
    knight_attacks_from_bit(square_bitrep(D5)) == set_bits(E7, C7, F6, B6, F4, B4, E3, C3));
}

DOCTEST_TEST_CASE("king_attacks_from_bit returns expected center attacks")
{
  DOCTEST_CHECK(
    king_attacks_from_bit(square_bitrep(E4)) == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));

  DOCTEST_CHECK(
    king_attacks_from_bit(square_bitrep(D5)) == set_bits(D6, D4, E5, C5, E6, C6, E4, C4));
}

DOCTEST_TEST_CASE("pawn_attacks_from_bit returns expected center attacks")
{
  DOCTEST_CHECK(pawn_attacks_from_bit(square_bitrep(E4), Color::White) == set_bits(F5, D5));

  DOCTEST_CHECK(pawn_attacks_from_bit(square_bitrep(E4), Color::Black) == set_bits(F3, D3));
}

DOCTEST_TEST_CASE("knight attacks handle corners")
{
  DOCTEST_CHECK(knight_attacks(H1) == set_bits(G3, F2));
  DOCTEST_CHECK(knight_attacks(A1) == set_bits(B3, C2));
  DOCTEST_CHECK(knight_attacks(H8) == set_bits(G6, F7));
  DOCTEST_CHECK(knight_attacks(A8) == set_bits(B6, C7));
}

DOCTEST_TEST_CASE("knight attacks handle edges")
{
  DOCTEST_CHECK(knight_attacks(E1) == set_bits(F3, D3, G2, C2));
  DOCTEST_CHECK(knight_attacks(E8) == set_bits(F6, D6, G7, C7));

  DOCTEST_CHECK(knight_attacks(H4) == set_bits(G6, F5, F3, G2));
  DOCTEST_CHECK(knight_attacks(A4) == set_bits(B6, C5, C3, B2));
}

DOCTEST_TEST_CASE("knight attacks handle center squares")
{
  DOCTEST_CHECK(knight_attacks(E4) == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));

  DOCTEST_CHECK(knight_attacks(D5) == set_bits(E7, C7, F6, B6, F4, B4, E3, C3));
}

DOCTEST_TEST_CASE("king attacks handle corners")
{
  DOCTEST_CHECK(king_attacks(H1) == set_bits(H2, G1, G2));
  DOCTEST_CHECK(king_attacks(A1) == set_bits(A2, B1, B2));
  DOCTEST_CHECK(king_attacks(H8) == set_bits(H7, G8, G7));
  DOCTEST_CHECK(king_attacks(A8) == set_bits(A7, B8, B7));
}

DOCTEST_TEST_CASE("king attacks handle edges")
{
  DOCTEST_CHECK(king_attacks(E1) == set_bits(F1, D1, E2, F2, D2));
  DOCTEST_CHECK(king_attacks(E8) == set_bits(F8, D8, E7, F7, D7));

  DOCTEST_CHECK(king_attacks(H4) == set_bits(H5, H3, G4, G5, G3));
  DOCTEST_CHECK(king_attacks(A4) == set_bits(A5, A3, B4, B5, B3));
}

DOCTEST_TEST_CASE("king attacks handle center squares")
{
  DOCTEST_CHECK(king_attacks(E4) == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));

  DOCTEST_CHECK(king_attacks(D5) == set_bits(D6, D4, E5, C5, E6, C6, E4, C4));
}

DOCTEST_TEST_CASE("white pawn attacks move north diagonally")
{
  DOCTEST_CHECK(pawn_attacks(E4, Color::White) == set_bits(F5, D5));
  DOCTEST_CHECK(pawn_attacks(H2, Color::White) == square_bitrep(G3));
  DOCTEST_CHECK(pawn_attacks(A2, Color::White) == square_bitrep(B3));

  DOCTEST_CHECK(pawn_attacks(H8, Color::White) == BITBOARD_EMPTY);
  DOCTEST_CHECK(pawn_attacks(E8, Color::White) == BITBOARD_EMPTY);
  DOCTEST_CHECK(pawn_attacks(A8, Color::White) == BITBOARD_EMPTY);
}

DOCTEST_TEST_CASE("black pawn attacks move south diagonally")
{
  DOCTEST_CHECK(pawn_attacks(E4, Color::Black) == set_bits(F3, D3));
  DOCTEST_CHECK(pawn_attacks(H7, Color::Black) == square_bitrep(G6));
  DOCTEST_CHECK(pawn_attacks(A7, Color::Black) == square_bitrep(B6));

  DOCTEST_CHECK(pawn_attacks(H1, Color::Black) == BITBOARD_EMPTY);
  DOCTEST_CHECK(pawn_attacks(E1, Color::Black) == BITBOARD_EMPTY);
  DOCTEST_CHECK(pawn_attacks(A1, Color::Black) == BITBOARD_EMPTY);
}

DOCTEST_TEST_CASE("table entries match helper generation for every square")
{
  for (Square sq = 0; sq < 64; ++sq) {
    const Bitboard bit = square_bitrep(sq);

    DOCTEST_CHECK(knight_attacks(sq) == knight_attacks_from_bit(bit));
    DOCTEST_CHECK(king_attacks(sq) == king_attacks_from_bit(bit));

    DOCTEST_CHECK(pawn_attacks(sq, Color::White) == pawn_attacks_from_bit(bit, Color::White));

    DOCTEST_CHECK(pawn_attacks(sq, Color::Black) == pawn_attacks_from_bit(bit, Color::Black));
  }
}

DOCTEST_TEST_CASE("attack masks do not include origin square")
{
  for (Square sq = 0; sq < 64; ++sq) {
    const Bitboard origin = square_bitrep(sq);

    DOCTEST_CHECK((knight_attacks(sq) & origin) == BITBOARD_EMPTY);
    DOCTEST_CHECK((king_attacks(sq) & origin) == BITBOARD_EMPTY);
    DOCTEST_CHECK((pawn_attacks(sq, Color::White) & origin) == BITBOARD_EMPTY);
    DOCTEST_CHECK((pawn_attacks(sq, Color::Black) & origin) == BITBOARD_EMPTY);
  }
}

DOCTEST_TEST_CASE("attack popcounts are correct for representative squares")
{
  DOCTEST_CHECK(bitboard_popcount(knight_attacks(E4)) == 8);
  DOCTEST_CHECK(bitboard_popcount(knight_attacks(H1)) == 2);
  DOCTEST_CHECK(bitboard_popcount(knight_attacks(E1)) == 4);

  DOCTEST_CHECK(bitboard_popcount(king_attacks(E4)) == 8);
  DOCTEST_CHECK(bitboard_popcount(king_attacks(H1)) == 3);
  DOCTEST_CHECK(bitboard_popcount(king_attacks(E1)) == 5);

  DOCTEST_CHECK(bitboard_popcount(pawn_attacks(E4, Color::White)) == 2);
  DOCTEST_CHECK(bitboard_popcount(pawn_attacks(H2, Color::White)) == 1);
  DOCTEST_CHECK(bitboard_popcount(pawn_attacks(H8, Color::White)) == 0);

  DOCTEST_CHECK(bitboard_popcount(pawn_attacks(E4, Color::Black)) == 2);
  DOCTEST_CHECK(bitboard_popcount(pawn_attacks(A7, Color::Black)) == 1);
  DOCTEST_CHECK(bitboard_popcount(pawn_attacks(A1, Color::Black)) == 0);
}

DOCTEST_TEST_CASE("base attacks are independent of board occupancy")
{
  const Bitboard knight = knight_attacks(E4);
  const Bitboard king   = king_attacks(E4);
  const Bitboard white  = pawn_attacks(E4, Color::White);
  const Bitboard black  = pawn_attacks(E4, Color::Black);

  DOCTEST_CHECK(knight == set_bits(F6, D6, G5, C5, G3, C3, F2, D2));
  DOCTEST_CHECK(king == set_bits(E5, E3, F4, D4, F5, D5, F3, D3));
  DOCTEST_CHECK(white == set_bits(F5, D5));
  DOCTEST_CHECK(black == set_bits(F3, D3));
}

} // namespace kairos::engine
