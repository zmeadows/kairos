#include "sliders_pext.h"

#include "sliders_classic.h"

#include <doctest/doctest.h>

#include <array>

namespace kairos::engine {

namespace {

void ensure_pext_initialized()
{
  init_pext_tables();
  REQUIRE(pext_tables_initialized());
}

void check_rook_pext_matches_classic(Square sq, Bitboard occupied)
{
  CAPTURE(sq);
  CAPTURE(occupied);

  CHECK(rook_attacks_pext(sq, occupied) == rook_attacks_classic(sq, occupied));
}

void check_bishop_pext_matches_classic(Square sq, Bitboard occupied)
{
  CAPTURE(sq);
  CAPTURE(occupied);

  CHECK(bishop_attacks_pext(sq, occupied) == bishop_attacks_classic(sq, occupied));
}

void check_all_squares_match_classic(Bitboard occupied)
{
  CAPTURE(occupied);

  for (Square sq = 0; sq < 64; ++sq) {
    check_rook_pext_matches_classic(sq, occupied);
    check_bishop_pext_matches_classic(sq, occupied);
  }
}

} // namespace

TEST_CASE("PEXT slider tables initialize successfully and idempotently")
{
  init_pext_tables();
  CHECK(pext_tables_initialized());

  init_pext_tables();
  CHECK(pext_tables_initialized());
}

TEST_CASE("PEXT relevant occupancy table sizes match known minimal full-bitboard sizes")
{
  CHECK(PEXT_ROOK_TABLE_ENTRIES == 102400);
  CHECK(PEXT_BISHOP_TABLE_ENTRIES == 5248);
  CHECK(PEXT_ATTACK_TABLE_ENTRIES == 107648);
}

TEST_CASE("PEXT rook relevant masks exclude ray endpoints")
{
  CHECK(bitboard_popcount(rook_relevant_occupancy_mask(E4)) == 10);
  CHECK(bitboard_popcount(rook_relevant_occupancy_mask(A1)) == 12);
  CHECK(bitboard_popcount(rook_relevant_occupancy_mask(A2)) == 11);
  CHECK(bitboard_popcount(rook_relevant_occupancy_mask(B1)) == 11);

  CHECK((rook_relevant_occupancy_mask(A2) & square_bitrep(H2)) == BITBOARD_EMPTY);
  CHECK((rook_relevant_occupancy_mask(A2) & square_bitrep(A1)) == BITBOARD_EMPTY);
  CHECK((rook_relevant_occupancy_mask(A2) & square_bitrep(A8)) == BITBOARD_EMPTY);

  CHECK((rook_relevant_occupancy_mask(B1) & square_bitrep(A1)) == BITBOARD_EMPTY);
  CHECK((rook_relevant_occupancy_mask(B1) & square_bitrep(H1)) == BITBOARD_EMPTY);
  CHECK((rook_relevant_occupancy_mask(B1) & square_bitrep(B8)) == BITBOARD_EMPTY);
}

TEST_CASE("PEXT bishop relevant masks exclude diagonal ray endpoints")
{
  CHECK(bitboard_popcount(bishop_relevant_occupancy_mask(E4)) == 9);
  CHECK(bitboard_popcount(bishop_relevant_occupancy_mask(A1)) == 6);
  CHECK(bitboard_popcount(bishop_relevant_occupancy_mask(H1)) == 6);

  CHECK((bishop_relevant_occupancy_mask(A1) & square_bitrep(H8)) == BITBOARD_EMPTY);
  CHECK((bishop_relevant_occupancy_mask(H1) & square_bitrep(A8)) == BITBOARD_EMPTY);
  CHECK((bishop_relevant_occupancy_mask(E4) & square_bitrep(H7)) == BITBOARD_EMPTY);
  CHECK((bishop_relevant_occupancy_mask(E4) & square_bitrep(A8)) == BITBOARD_EMPTY);
  CHECK((bishop_relevant_occupancy_mask(E4) & square_bitrep(H1)) == BITBOARD_EMPTY);
  CHECK((bishop_relevant_occupancy_mask(E4) & square_bitrep(B1)) == BITBOARD_EMPTY);
}

TEST_CASE("PEXT slider attacks match classic attacks on empty and full boards")
{
  ensure_pext_initialized();

  check_all_squares_match_classic(BITBOARD_EMPTY);
  check_all_squares_match_classic(BITBOARD_FULL);
}

TEST_CASE("PEXT slider attacks match classic attacks on representative occupancies")
{
  ensure_pext_initialized();

  constexpr std::array<Bitboard, 12> occupancies = {
    set_bits(E6, E2, G4, C4, F5, C6, G2, D3),
    set_bits(H1, A1, H8, A8, E4, D5, B2, G7),
    A_FILE | H_FILE | FIRST_RANK | EIGHTH_RANK,
    C_FILE | F_FILE | THIRD_RANK | SIXTH_RANK,
    MAIN_DIAGONAL,
    MAIN_ANTIDIAGONAL,
    INNER_SQUARES,
    OUTER_SQUARES,
    Bitboard{0xAA55AA55AA55AA55ULL},
    Bitboard{0x55AA55AA55AA55AAULL},
    Bitboard{0x8142241818244281ULL},
    Bitboard{0x0000001818000000ULL},
  };

  for (const Bitboard occupied : occupancies) {
    check_all_squares_match_classic(occupied);
  }
}

TEST_CASE("PEXT rook attacks match classic attacks for every relevant occupancy subset")
{
  ensure_pext_initialized();

  for (Square sq = 0; sq < 64; ++sq) {
    CAPTURE(sq);

    const Bitboard mask = rook_relevant_occupancy_mask(sq);

    for_each_occupancy_subset(mask,
      [&](Bitboard relevant_occupied) { check_rook_pext_matches_classic(sq, relevant_occupied); });
  }
}

TEST_CASE("PEXT bishop attacks match classic attacks for every relevant occupancy subset")
{
  ensure_pext_initialized();

  for (Square sq = 0; sq < 64; ++sq) {
    CAPTURE(sq);

    const Bitboard mask = bishop_relevant_occupancy_mask(sq);

    for_each_occupancy_subset(mask, [&](Bitboard relevant_occupied) {
      check_bishop_pext_matches_classic(sq, relevant_occupied);
    });
  }
}

TEST_CASE("PEXT rook attacks ignore occupancy outside the relevant rook mask")
{
  ensure_pext_initialized();

  constexpr std::array<Bitboard, 3> noise_patterns = {
    BITBOARD_FULL,
    Bitboard{0xAA55AA55AA55AA55ULL},
    Bitboard{0x8142241818244281ULL},
  };

  for (Square sq = 0; sq < 64; ++sq) {
    CAPTURE(sq);

    const Bitboard mask = rook_relevant_occupancy_mask(sq);

    for_each_occupancy_subset(mask, [&](Bitboard relevant_occupied) {
      for (const Bitboard noise_pattern : noise_patterns) {
        const Bitboard occupied = relevant_occupied | (noise_pattern & ~mask);
        check_rook_pext_matches_classic(sq, occupied);
      }
    });
  }
}

TEST_CASE("PEXT bishop attacks ignore occupancy outside the relevant bishop mask")
{
  ensure_pext_initialized();

  constexpr std::array<Bitboard, 3> noise_patterns = {
    BITBOARD_FULL,
    Bitboard{0x55AA55AA55AA55AAULL},
    Bitboard{0x1824428181422418ULL},
  };

  for (Square sq = 0; sq < 64; ++sq) {
    CAPTURE(sq);

    const Bitboard mask = bishop_relevant_occupancy_mask(sq);

    for_each_occupancy_subset(mask, [&](Bitboard relevant_occupied) {
      for (const Bitboard noise_pattern : noise_patterns) {
        const Bitboard occupied = relevant_occupied | (noise_pattern & ~mask);
        check_bishop_pext_matches_classic(sq, occupied);
      }
    });
  }
}

} // namespace kairos::engine
