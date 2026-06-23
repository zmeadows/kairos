#include "bitboard.h"

#include <doctest/doctest.h>

#include <cstddef>

namespace kairos::engine {

namespace {

static_assert(BITBOARD_EMPTY == Bitboard{0});
static_assert(BITBOARD_FULL == ~Bitboard{0});

static_assert(square_bitrep(H1) == Bitboard{1});
static_assert(square_bitrep(G1) == (Bitboard{1} << 1));
static_assert(square_bitrep(A1) == (Bitboard{1} << 7));
static_assert(square_bitrep(H8) == (Bitboard{1} << 56));
static_assert(square_bitrep(A8) == (Bitboard{1} << 63));

static_assert(bitboard_is_empty(BITBOARD_EMPTY));
static_assert(!bitboard_is_empty(square_bitrep(E4)));
static_assert(bitboard_is_occupied(square_bitrep(E4)));
static_assert(!bitboard_is_occupied(BITBOARD_EMPTY));
static_assert(bitboard_is_full(BITBOARD_FULL));
static_assert(!bitboard_is_full(BITBOARD_EMPTY));

static_assert(bitboard_popcount_constexpr(BITBOARD_EMPTY) == 0);
static_assert(bitboard_popcount_constexpr(BITBOARD_FULL) == 64);
static_assert(bitboard_popcount_constexpr(square_bitrep(E4)) == 1);

static_assert(bitboard_bsf_constexpr(square_bitrep(H1)) == H1);
static_assert(bitboard_bsf_constexpr(square_bitrep(A1)) == A1);
static_assert(bitboard_bsf_constexpr(square_bitrep(A8)) == A8);

static_assert(bitboard_bsr_constexpr(square_bitrep(H1)) == H1);
static_assert(bitboard_bsr_constexpr(square_bitrep(A1)) == A1);
static_assert(bitboard_bsr_constexpr(square_bitrep(A8)) == A8);

} // namespace

TEST_CASE("BB compile-time parser maps first character to bit 63 and last to bit 0")
{
  constexpr Bitboard high_bit = BB<"10000000"
                                   "00000000"
                                   "00000000"
                                   "00000000"
                                   "00000000"
                                   "00000000"
                                   "00000000"
                                   "00000000">();

  constexpr Bitboard low_bit = BB<"00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000001">();

  constexpr Bitboard corners = BB<"10000001"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "00000000"
                                  "10000001">();

  CHECK(high_bit == square_bitrep(A8));
  CHECK(low_bit == square_bitrep(H1));
  CHECK(corners == CORNER_SQUARES);
}

TEST_CASE("file masks match H-file to A-file square convention")
{
  CHECK(H_FILE == set_bits(H1, H2, H3, H4, H5, H6, H7, H8));
  CHECK(G_FILE == set_bits(G1, G2, G3, G4, G5, G6, G7, G8));
  CHECK(F_FILE == set_bits(F1, F2, F3, F4, F5, F6, F7, F8));
  CHECK(E_FILE == set_bits(E1, E2, E3, E4, E5, E6, E7, E8));
  CHECK(D_FILE == set_bits(D1, D2, D3, D4, D5, D6, D7, D8));
  CHECK(C_FILE == set_bits(C1, C2, C3, C4, C5, C6, C7, C8));
  CHECK(B_FILE == set_bits(B1, B2, B3, B4, B5, B6, B7, B8));
  CHECK(A_FILE == set_bits(A1, A2, A3, A4, A5, A6, A7, A8));

  CHECK(
    (A_FILE | B_FILE | C_FILE | D_FILE | E_FILE | F_FILE | G_FILE | H_FILE) == BITBOARD_FULL);

  CHECK((A_FILE & H_FILE) == BITBOARD_EMPTY);
  CHECK((NOT_A_FILE & A_FILE) == BITBOARD_EMPTY);
  CHECK((NOT_H_FILE & H_FILE) == BITBOARD_EMPTY);
}

TEST_CASE("rank masks match first-rank to eighth-rank square convention")
{
  CHECK(FIRST_RANK == set_bits(H1, G1, F1, E1, D1, C1, B1, A1));
  CHECK(SECOND_RANK == set_bits(H2, G2, F2, E2, D2, C2, B2, A2));
  CHECK(THIRD_RANK == set_bits(H3, G3, F3, E3, D3, C3, B3, A3));
  CHECK(FOURTH_RANK == set_bits(H4, G4, F4, E4, D4, C4, B4, A4));
  CHECK(FIFTH_RANK == set_bits(H5, G5, F5, E5, D5, C5, B5, A5));
  CHECK(SIXTH_RANK == set_bits(H6, G6, F6, E6, D6, C6, B6, A6));
  CHECK(SEVENTH_RANK == set_bits(H7, G7, F7, E7, D7, C7, B7, A7));

  // Rename EIGTH_RANK to EIGHTH_RANK if you can; this test follows the current header.
  CHECK(EIGHTH_RANK == set_bits(H8, G8, F8, E8, D8, C8, B8, A8));

  CHECK((FIRST_RANK | SECOND_RANK | THIRD_RANK | FOURTH_RANK | FIFTH_RANK | SIXTH_RANK |
                  SEVENTH_RANK | EIGHTH_RANK) == BITBOARD_FULL);

  CHECK((FIRST_RANK & EIGHTH_RANK) == BITBOARD_EMPTY);
  CHECK((NOT_FIRST_RANK & FIRST_RANK) == BITBOARD_EMPTY);
  CHECK((NOT_EIGHTH_RANK & EIGHTH_RANK) == BITBOARD_EMPTY);
}

TEST_CASE("basic bitboard mutation helpers return expected masks")
{
  Bitboard bb = BITBOARD_EMPTY;

  bb = set_bit(bb, E4);
  CHECK(bb == square_bitrep(E4));
  CHECK(check_bit(bb, E4));
  DOCTEST_CHECK_FALSE(check_bit(bb, D4));

  bb = set_bit(bb, D4);
  CHECK(bb == (square_bitrep(E4) | square_bitrep(D4)));

  bb = clear_bit(bb, E4);
  CHECK(bb == square_bitrep(D4));
  DOCTEST_CHECK_FALSE(check_bit(bb, E4));
  CHECK(check_bit(bb, D4));

  bb = toggle_bit(bb, D4);
  CHECK(bb == BITBOARD_EMPTY);

  bb = toggle_bit(bb, H1);
  CHECK(bb == square_bitrep(H1));
}

TEST_CASE("set_bits combines square masks")
{
  CHECK(set_bits(H1) == square_bitrep(H1));

  CHECK(set_bits(H1, A1, H8, A8) ==
                (square_bitrep(H1) | square_bitrep(A1) | square_bitrep(H8) | square_bitrep(A8)));

  CHECK(
    set_bits(E4, D5, C6) == (square_bitrep(E4) | square_bitrep(D5) | square_bitrep(C6)));
}

TEST_CASE("runtime popcount matches constexpr popcount")
{
  const Bitboard bb = set_bits(H1, A1, E4, D5, A8);

  CHECK(bitboard_popcount(bb) == 5);
  CHECK(bitboard_popcount(bb) == bitboard_popcount_constexpr(bb));
  CHECK(bitboard_popcount(BITBOARD_EMPTY) == 0);
  CHECK(bitboard_popcount(BITBOARD_FULL) == 64);
}

TEST_CASE("bit scans find least and greatest occupied square")
{
  CHECK(bitboard_bsf(square_bitrep(H1)) == H1);
  CHECK(bitboard_bsr(square_bitrep(H1)) == H1);

  CHECK(bitboard_bsf(square_bitrep(A8)) == A8);
  CHECK(bitboard_bsr(square_bitrep(A8)) == A8);

  const Bitboard bb = set_bits(G1, E4, A8);

  CHECK(bitboard_bsf(bb) == G1);
  CHECK(bitboard_bsr(bb) == A8);
}

TEST_CASE("serialize visits occupied squares from least to greatest index")
{
  const Bitboard bb = set_bits(A1, H1, E4, A8);

  Square      visited[4]{};
  std::size_t count = 0;

  serialize(bb, [&](Square sq) noexcept {
    visited[count] = sq;
    ++count;
  });

  REQUIRE(count == 4);
  CHECK(visited[0] == H1);
  CHECK(visited[1] == A1);
  CHECK(visited[2] == E4);
  CHECK(visited[3] == A8);
}

TEST_CASE("bitboard_shifted shifts center square in all directions")
{
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::North) == square_bitrep(E5));
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::South) == square_bitrep(E3));
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::East) == square_bitrep(F4));
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::West) == square_bitrep(D4));

  CHECK(bitboard_shifted(square_bitrep(E4), Direction::NorthEast) == square_bitrep(F5));
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::NorthWest) == square_bitrep(D5));
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::SouthEast) == square_bitrep(F3));
  CHECK(bitboard_shifted(square_bitrep(E4), Direction::SouthWest) == square_bitrep(D3));
}

TEST_CASE("bitboard_shifted does not wrap across files")
{
  CHECK(bitboard_shifted(square_bitrep(H4), Direction::East) == BITBOARD_EMPTY);
  CHECK(bitboard_shifted(square_bitrep(A4), Direction::West) == BITBOARD_EMPTY);

  CHECK(bitboard_shifted(square_bitrep(H4), Direction::NorthEast) == BITBOARD_EMPTY);
  CHECK(bitboard_shifted(square_bitrep(A4), Direction::NorthWest) == BITBOARD_EMPTY);

  CHECK(bitboard_shifted(square_bitrep(H4), Direction::SouthEast) == BITBOARD_EMPTY);
  CHECK(bitboard_shifted(square_bitrep(A4), Direction::SouthWest) == BITBOARD_EMPTY);
}

TEST_CASE("rank_index and file_index match square convention")
{
  CHECK(rank_index(H1) == 0);
  CHECK(rank_index(A1) == 0);
  CHECK(rank_index(H8) == 7);
  CHECK(rank_index(A8) == 7);
  CHECK(rank_index(E4) == 3);

  CHECK(file_index(H1) == 0);
  CHECK(file_index(G1) == 1);
  CHECK(file_index(A1) == 7);
  CHECK(file_index(E4) == 3);
}

TEST_CASE("rank_mask and file_mask include the queried square")
{
  CHECK(rank_mask(E4) == FOURTH_RANK);
  CHECK(file_mask(E4) == E_FILE);

  CHECK((rank_mask(E4) & square_bitrep(E4)) != 0);
  CHECK((file_mask(E4) & square_bitrep(E4)) != 0);

  CHECK((rank_mask_ex(E4) & square_bitrep(E4)) == 0);
  CHECK((file_mask_ex(E4) & square_bitrep(E4)) == 0);

  CHECK(rank_mask_ex(E4) == (FOURTH_RANK ^ square_bitrep(E4)));
  CHECK(file_mask_ex(E4) == (E_FILE ^ square_bitrep(E4)));
}

TEST_CASE("main diagonals match square constants")
{
  CHECK(MAIN_DIAGONAL == set_bits(A1, B2, C3, D4, E5, F6, G7, H8));

  CHECK(MAIN_ANTIDIAGONAL == set_bits(H1, G2, F3, E4, D5, C6, B7, A8));
}

TEST_CASE("diag_mask and antidiag_mask include expected diagonals")
{
  CHECK(diag_mask(E4) == set_bits(H1, G2, F3, E4, D5, C6, B7, A8));

  CHECK(antidiag_mask(E4) == set_bits(B1, C2, D3, E4, F5, G6, H7));

  CHECK((diag_mask(E4) & square_bitrep(E4)) != 0);
  CHECK((antidiag_mask(E4) & square_bitrep(E4)) != 0);

  CHECK((diag_mask_ex(E4) & square_bitrep(E4)) == 0);
  CHECK((antidiag_mask_ex(E4) & square_bitrep(E4)) == 0);
}

TEST_CASE("bishop_mask_ex combines both diagonals excluding origin")
{
  const Bitboard expected = (diag_mask(E4) | antidiag_mask(E4)) & ~square_bitrep(E4);

  CHECK(bishop_mask_ex(E4) == expected);
  CHECK((bishop_mask_ex(E4) & square_bitrep(E4)) == 0);

  CHECK((bishop_mask_ex(E4) & square_bitrep(H1)) != 0);
  CHECK((bishop_mask_ex(E4) & square_bitrep(A8)) != 0);
  CHECK((bishop_mask_ex(E4) & square_bitrep(B1)) != 0);
  CHECK((bishop_mask_ex(E4) & square_bitrep(H7)) != 0);
}

TEST_CASE("inner outer and corner masks are consistent")
{
  CHECK((INNER_SQUARES & OUTER_SQUARES) == BITBOARD_EMPTY);
  CHECK((INNER_SQUARES | OUTER_SQUARES) == BITBOARD_FULL);

  CHECK(CORNER_SQUARES == set_bits(H1, A1, H8, A8));
  CHECK((CORNER_SQUARES & INNER_SQUARES) == BITBOARD_EMPTY);
  CHECK((CORNER_SQUARES & OUTER_SQUARES) == CORNER_SQUARES);
}

TEST_CASE("bitboard_flipped complements masks")
{
  CHECK(bitboard_flipped(BITBOARD_EMPTY) == BITBOARD_FULL);
  CHECK(bitboard_flipped(BITBOARD_FULL) == BITBOARD_EMPTY);
  CHECK(bitboard_flipped(A_FILE) == NOT_A_FILE);
  CHECK(bitboard_flipped(FIRST_RANK) == NOT_FIRST_RANK);
}

} // namespace kairos::engine
