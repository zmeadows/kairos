#include "sliders_classic.h"

#include <doctest/doctest.h>

#include <array>

namespace kairos::engine {

namespace {

[[nodiscard]] constexpr bool is_on_board(I32 rank, I32 file) noexcept
{
  return rank >= 0 && rank < 8 && file >= 0 && file < 8;
}

[[nodiscard]] constexpr Square square_from_rank_file(I32 rank, I32 file) noexcept
{
  return static_cast<Square>((rank * 8) + file);
}

[[nodiscard]] constexpr Bitboard reference_ray_attacks(
  Square sq, Bitboard occupied, I32 rank_delta, I32 file_delta) noexcept
{
  I32 rank = rank_index(sq);
  I32 file = file_index(sq);

  Bitboard attacks = BITBOARD_EMPTY;

  rank += rank_delta;
  file += file_delta;

  while (is_on_board(rank, file)) {
    const Square   target     = square_from_rank_file(rank, file);
    const Bitboard target_bit = square_bitrep(target);

    attacks |= target_bit;

    if ((occupied & target_bit) != BITBOARD_EMPTY) {
      break;
    }

    rank += rank_delta;
    file += file_delta;
  }

  return attacks;
}

[[nodiscard]] constexpr Bitboard reference_rook_attacks(Square sq, Bitboard occupied) noexcept
{
  return reference_ray_attacks(sq, occupied, 1, 0) | reference_ray_attacks(sq, occupied, -1, 0) |
         reference_ray_attacks(sq, occupied, 0, 1) | reference_ray_attacks(sq, occupied, 0, -1);
}

[[nodiscard]] constexpr Bitboard reference_bishop_attacks(Square sq, Bitboard occupied) noexcept
{
  return reference_ray_attacks(sq, occupied, 1, 1) | reference_ray_attacks(sq, occupied, 1, -1) |
         reference_ray_attacks(sq, occupied, -1, 1) | reference_ray_attacks(sq, occupied, -1, -1);
}

constexpr Bitboard ROOK_E4_EMPTY = set_bits(E5, E6, E7, E8, E3, E2, E1, F4, G4, H4, D4, C4, B4, A4);

constexpr Bitboard BISHOP_E4_EMPTY = set_bits(F5, G6, H7, D5, C6, B7, A8, F3, G2, H1, D3, C2, B1);

static_assert(reference_rook_attacks(E4, BITBOARD_EMPTY) == ROOK_E4_EMPTY);
static_assert(reference_bishop_attacks(E4, BITBOARD_EMPTY) == BISHOP_E4_EMPTY);
static_assert(rook_attacks_classic(E4, BITBOARD_EMPTY) == ROOK_E4_EMPTY);
static_assert(bishop_attacks_classic(E4, BITBOARD_EMPTY) == BISHOP_E4_EMPTY);
static_assert(rook_attacks_classic(H1, BITBOARD_EMPTY) ==
              set_bits(H2, H3, H4, H5, H6, H7, H8, G1, F1, E1, D1, C1, B1, A1));
static_assert(bishop_attacks_classic(H1, BITBOARD_EMPTY) == set_bits(G2, F3, E4, D5, C6, B7, A8));

void check_all_squares_match_reference(Bitboard occupied)
{
  CAPTURE(occupied);

  for (Square sq = 0; sq < 64; ++sq) {
    CAPTURE(sq);

    CHECK(rook_attacks_classic(sq, occupied) == reference_rook_attacks(sq, occupied));
    CHECK(bishop_attacks_classic(sq, occupied) == reference_bishop_attacks(sq, occupied));
  }
}

} // namespace

TEST_CASE("classic slider attacks match reference generator on empty board")
{
  check_all_squares_match_reference(BITBOARD_EMPTY);
}

TEST_CASE("classic slider attacks match reference generator on full board")
{
  check_all_squares_match_reference(BITBOARD_FULL);
}

TEST_CASE("classic slider attacks match reference generator on representative occupancies")
{
  constexpr std::array<Bitboard, 10> occupancies = {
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

  for (const Bitboard occupied : occupancies) {
    check_all_squares_match_reference(occupied);
  }
}

TEST_CASE("classic rook attacks from center on empty board")
{
  CHECK(rook_attacks_classic(E4, BITBOARD_EMPTY) == ROOK_E4_EMPTY);

  CHECK(rook_attacks_classic(D5, BITBOARD_EMPTY) ==
        set_bits(D6, D7, D8, D4, D3, D2, D1, E5, F5, G5, H5, C5, B5, A5));
}

TEST_CASE("classic bishop attacks from center on empty board")
{
  CHECK(bishop_attacks_classic(E4, BITBOARD_EMPTY) == BISHOP_E4_EMPTY);

  CHECK(bishop_attacks_classic(D5, BITBOARD_EMPTY) ==
        set_bits(E6, F7, G8, C6, B7, A8, E4, F3, G2, H1, C4, B3, A2));
}

TEST_CASE("classic rook attacks include first blocker and exclude squares beyond it")
{
  const Bitboard occupied = set_bits(E6, E2, G4, C4);

  CHECK(rook_attacks_classic(E4, occupied) == set_bits(E5, E6, E3, E2, F4, G4, D4, C4));
}

TEST_CASE("classic bishop attacks include first blocker and exclude squares beyond it")
{
  const Bitboard occupied = set_bits(F5, C6, G2, D3);

  CHECK(bishop_attacks_classic(E4, occupied) == set_bits(F5, D5, C6, F3, G2, D3));
}

TEST_CASE("classic slider attacks ignore occupancy on the origin square")
{
  const Bitboard origin_only = square_bitrep(E4);

  CHECK(rook_attacks_classic(E4, origin_only) == ROOK_E4_EMPTY);
  CHECK(bishop_attacks_classic(E4, origin_only) == BISHOP_E4_EMPTY);
}

TEST_CASE("classic rook attacks with full occupancy only reach adjacent orthogonal squares")
{
  CHECK(rook_attacks_classic(E4, BITBOARD_FULL) == set_bits(E5, E3, F4, D4));
  CHECK(rook_attacks_classic(H1, BITBOARD_FULL) == set_bits(H2, G1));
  CHECK(rook_attacks_classic(A8, BITBOARD_FULL) == set_bits(A7, B8));
}

TEST_CASE("classic bishop attacks with full occupancy only reach adjacent diagonal squares")
{
  CHECK(bishop_attacks_classic(E4, BITBOARD_FULL) == set_bits(F5, D5, F3, D3));
  CHECK(bishop_attacks_classic(H1, BITBOARD_FULL) == square_bitrep(G2));
  CHECK(bishop_attacks_classic(A8, BITBOARD_FULL) == square_bitrep(B7));
}

TEST_CASE("classic slider attacks never include the origin square")
{
  constexpr std::array<Bitboard, 7> occupancies = {
    BITBOARD_EMPTY,
    BITBOARD_FULL,
    MAIN_DIAGONAL,
    MAIN_ANTIDIAGONAL,
    INNER_SQUARES,
    OUTER_SQUARES,
    Bitboard{0xAA55AA55AA55AA55ULL},
  };

  for (const Bitboard occupied : occupancies) {
    CAPTURE(occupied);

    for (Square sq = 0; sq < 64; ++sq) {
      const Bitboard origin = square_bitrep(sq);

      CAPTURE(sq);

      CHECK((rook_attacks_classic(sq, occupied) & origin) == BITBOARD_EMPTY);
      CHECK((bishop_attacks_classic(sq, occupied) & origin) == BITBOARD_EMPTY);
    }
  }
}

TEST_CASE("classic slider attacks are subsets of their geometric lines")
{
  constexpr std::array<Bitboard, 5> occupancies = {
    BITBOARD_EMPTY,
    BITBOARD_FULL,
    A_FILE | H_FILE | FIRST_RANK | EIGHTH_RANK,
    C_FILE | F_FILE | THIRD_RANK | SIXTH_RANK,
    Bitboard{0x8142241818244281ULL},
  };

  for (const Bitboard occupied : occupancies) {
    CAPTURE(occupied);

    for (Square sq = 0; sq < 64; ++sq) {
      CAPTURE(sq);

      CHECK((rook_attacks_classic(sq, occupied) & ~(rank_mask_ex(sq) | file_mask_ex(sq))) ==
            BITBOARD_EMPTY);
      CHECK((bishop_attacks_classic(sq, occupied) & ~bishop_mask_ex(sq)) == BITBOARD_EMPTY);
    }
  }
}

} // namespace kairos::engine
