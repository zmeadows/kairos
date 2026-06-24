#include "attacks_sliders.h"

#include "sliders_classic.h"
#include "sliders_pext.h"

#include <doctest/doctest.h>

#include <array>

namespace kairos::engine {

namespace {

constexpr std::array<Bitboard, 12> REPRESENTATIVE_OCCUPANCIES = {
  BITBOARD_EMPTY,
  BITBOARD_FULL,
  set_bits(E6, E2, G4, C4, F5, C6, G2, D3),
  set_bits(H1, A1, H8, A8, E4, D5, B2, G7),
  A_FILE | H_FILE | FIRST_RANK | EIGHTH_RANK,
  C_FILE | F_FILE | THIRD_RANK | SIXTH_RANK,
  MAIN_DIAGONAL,
  MAIN_ANTIDIAGONAL,
  INNER_SQUARES,
  OUTER_SQUARES,
  Bitboard{0xAA55AA55AA55AA55ULL},
  Bitboard{0x8142241818244281ULL},
};

void check_wrapper_algorithms_match(Square sq, Bitboard occupied)
{
  CAPTURE(sq);
  CAPTURE(occupied);

  CHECK(bishop_attacks<SliderAlgorithm::Classic>(sq, occupied) == bishop_attacks_classic(sq, occupied));
  CHECK(rook_attacks<SliderAlgorithm::Classic>(sq, occupied) == rook_attacks_classic(sq, occupied));

  CHECK(bishop_attacks<SliderAlgorithm::PEXT>(sq, occupied) == bishop_attacks_pext(sq, occupied));
  CHECK(rook_attacks<SliderAlgorithm::PEXT>(sq, occupied) == rook_attacks_pext(sq, occupied));

  CHECK(bishop_attacks<SliderAlgorithm::Classic>(sq, occupied) == bishop_attacks<SliderAlgorithm::PEXT>(sq, occupied));
  CHECK(rook_attacks<SliderAlgorithm::Classic>(sq, occupied) == rook_attacks<SliderAlgorithm::PEXT>(sq, occupied));
}

void check_queen_is_rook_or_bishop(Square sq, Bitboard occupied)
{
  CAPTURE(sq);
  CAPTURE(occupied);

  CHECK(
    queen_attacks<SliderAlgorithm::Classic>(sq, occupied) ==
    (bishop_attacks<SliderAlgorithm::Classic>(sq, occupied) | rook_attacks<SliderAlgorithm::Classic>(sq, occupied)));

  CHECK(queen_attacks<SliderAlgorithm::PEXT>(sq, occupied) ==
        (bishop_attacks<SliderAlgorithm::PEXT>(sq, occupied) | rook_attacks<SliderAlgorithm::PEXT>(sq, occupied)));

  CHECK(queen_attacks(sq, occupied) == (bishop_attacks(sq, occupied) | rook_attacks(sq, occupied)));
}

void check_xray_algorithms_match(Bitboard occupied, Bitboard blockers, Square sq)
{
  CAPTURE(occupied);
  CAPTURE(blockers);
  CAPTURE(sq);

  CHECK(xray_rook_attacks<SliderAlgorithm::Classic>(occupied, blockers, sq) ==
        xray_rook_attacks<SliderAlgorithm::PEXT>(occupied, blockers, sq));

  CHECK(xray_bishop_attacks<SliderAlgorithm::Classic>(occupied, blockers, sq) ==
        xray_bishop_attacks<SliderAlgorithm::PEXT>(occupied, blockers, sq));
}

} // namespace

TEST_CASE("slider attack default algorithm is PEXT")
{
  CHECK(DEFAULT_SA == SliderAlgorithm::PEXT);
}

TEST_CASE("slider attack wrappers dispatch to selected low-level implementations")
{
  CHECK(pext_tables_initialized());

  for (const Bitboard occupied : REPRESENTATIVE_OCCUPANCIES) {
    for (Square sq = 0; sq < 64; ++sq) {
      check_wrapper_algorithms_match(sq, occupied);
    }
  }
}

TEST_CASE("default slider attack wrappers use the default algorithm")
{
  CHECK(pext_tables_initialized());

  for (const Bitboard occupied : REPRESENTATIVE_OCCUPANCIES) {
    for (Square sq = 0; sq < 64; ++sq) {
      CAPTURE(sq);
      CAPTURE(occupied);

      CHECK(bishop_attacks(sq, occupied) == bishop_attacks<DEFAULT_SA>(sq, occupied));
      CHECK(rook_attacks(sq, occupied) == rook_attacks<DEFAULT_SA>(sq, occupied));
      CHECK(queen_attacks(sq, occupied) == queen_attacks<DEFAULT_SA>(sq, occupied));
    }
  }
}

TEST_CASE("queen slider attacks are exactly bishop attacks union rook attacks")
{
  for (const Bitboard occupied : REPRESENTATIVE_OCCUPANCIES) {
    for (Square sq = 0; sq < 64; ++sq) {
      check_queen_is_rook_or_bishop(sq, occupied);
    }
  }
}

TEST_CASE("slider attack wrappers never include the origin square")
{
  for (const Bitboard occupied : REPRESENTATIVE_OCCUPANCIES) {
    for (Square sq = 0; sq < 64; ++sq) {
      const Bitboard origin = square_bitrep(sq);

      CAPTURE(sq);
      CAPTURE(occupied);

      CHECK((bishop_attacks(sq, occupied) & origin) == BITBOARD_EMPTY);
      CHECK((rook_attacks(sq, occupied) & origin) == BITBOARD_EMPTY);
      CHECK((queen_attacks(sq, occupied) & origin) == BITBOARD_EMPTY);
    }
  }
}

TEST_CASE("xray rook attacks are empty with no relevant blockers")
{
  CHECK(xray_rook_attacks(BITBOARD_EMPTY, BITBOARD_EMPTY, E1) == BITBOARD_EMPTY);
  CHECK(xray_rook_attacks(set_bits(E8), BITBOARD_EMPTY, E1) == BITBOARD_EMPTY);
  CHECK(xray_rook_attacks(set_bits(E2, E8), square_bitrep(A8), E1) == BITBOARD_EMPTY);
}

TEST_CASE("xray bishop attacks are empty with no relevant blockers")
{
  CHECK(xray_bishop_attacks(BITBOARD_EMPTY, BITBOARD_EMPTY, C1) == BITBOARD_EMPTY);
  CHECK(xray_bishop_attacks(set_bits(H6), BITBOARD_EMPTY, C1) == BITBOARD_EMPTY);
  CHECK(xray_bishop_attacks(set_bits(D2, H6), square_bitrep(A8), C1) == BITBOARD_EMPTY);
}

TEST_CASE("xray rook attacks reveal squares behind the first visible blocker")
{
  const Bitboard occupied = set_bits(E2, E8, D1, A1);

  CHECK(xray_rook_attacks(occupied, square_bitrep(E2), E1) == set_bits(E3, E4, E5, E6, E7, E8));
  CHECK(xray_rook_attacks(occupied, square_bitrep(D1), E1) == set_bits(C1, B1, A1));
}

TEST_CASE("xray bishop attacks reveal squares behind the first visible blocker")
{
  const Bitboard occupied = set_bits(D2, H6, B2, A3);

  CHECK(xray_bishop_attacks(occupied, square_bitrep(D2), C1) == set_bits(E3, F4, G5, H6));
  CHECK(xray_bishop_attacks(occupied, square_bitrep(B2), C1) == square_bitrep(A3));
}

TEST_CASE("xray attacks stop at the next occupied square after a removed blocker")
{
  const Bitboard rook_occupied   = set_bits(E2, E4, E8);
  const Bitboard bishop_occupied = set_bits(D2, F4, H6);

  CHECK(xray_rook_attacks(rook_occupied, square_bitrep(E2), E1) == set_bits(E3, E4));
  CHECK(xray_bishop_attacks(bishop_occupied, square_bitrep(D2), C1) == set_bits(E3, F4));
}

TEST_CASE("xray wrappers match across slider algorithms")
{
  const std::array<std::pair<Bitboard, Bitboard>, 8> cases = {{
    {set_bits(E2, E8, D1, A1), set_bits(E2, D1)},
    {set_bits(D2, H6, B2, A3), set_bits(D2, B2)},
    {set_bits(E2, E4, E8), square_bitrep(E2)},
    {set_bits(D2, F4, H6), square_bitrep(D2)},
    {A_FILE | H_FILE | FIRST_RANK | EIGHTH_RANK, OUTER_SQUARES},
    {C_FILE | F_FILE | THIRD_RANK | SIXTH_RANK, C_FILE | THIRD_RANK},
    {Bitboard{0xAA55AA55AA55AA55ULL}, Bitboard{0x00FF00000000FF00ULL}},
    {Bitboard{0x8142241818244281ULL}, Bitboard{0x0000001818000000ULL}},
  }};

  for (const auto& [occupied, blockers] : cases) {
    for (Square sq = 0; sq < 64; ++sq) {
      check_xray_algorithms_match(occupied, blockers, sq);
    }
  }
}

} // namespace kairos::engine
