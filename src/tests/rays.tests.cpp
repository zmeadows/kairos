#include "rays.h"

#include <doctest/doctest.h>

#include <cstddef>

namespace kairos::engine {

namespace {

static_assert(RAY_TABLE.size() == static_cast<size_t>(8 * 64));
static_assert(RAYS_BETWEEN_SQUARES.size() == static_cast<size_t>(64 * 64));

static_assert(is_positive_direction(Direction::North));
static_assert(!is_positive_direction(Direction::South));
static_assert(!is_positive_direction(Direction::East));
static_assert(is_positive_direction(Direction::West));
static_assert(is_positive_direction(Direction::NorthEast));
static_assert(is_positive_direction(Direction::NorthWest));
static_assert(!is_positive_direction(Direction::SouthEast));
static_assert(!is_positive_direction(Direction::SouthWest));

[[nodiscard]] constexpr Bitboard ray_table_entry(Direction dir, Square sq) noexcept
{
  return RAY_TABLE[(static_cast<std::size_t>(dir) * 64) + static_cast<std::size_t>(sq)];
}

static_assert(ray_table_entry(Direction::North, E4) == set_bits(E5, E6, E7, E8));
static_assert(ray_table_entry(Direction::South, E4) == set_bits(E3, E2, E1));
static_assert(ray_table_entry(Direction::East, E4) == set_bits(F4, G4, H4));
static_assert(ray_table_entry(Direction::West, E4) == set_bits(D4, C4, B4, A4));

static_assert(ray_table_entry(Direction::NorthEast, E4) == set_bits(F5, G6, H7));
static_assert(ray_table_entry(Direction::NorthWest, E4) == set_bits(D5, C6, B7, A8));
static_assert(ray_table_entry(Direction::SouthEast, E4) == set_bits(F3, G2, H1));
static_assert(ray_table_entry(Direction::SouthWest, E4) == set_bits(D3, C2, B1));

static_assert(
  get_ray_attacks<Direction::North, true>(E4, BITBOARD_EMPTY) == set_bits(E5, E6, E7, E8));

static_assert(get_ray_attacks<Direction::South, true>(E4, BITBOARD_EMPTY) == set_bits(E3, E2, E1));

static_assert(get_ray_attacks<Direction::East, true>(E4, BITBOARD_EMPTY) == set_bits(F4, G4, H4));

static_assert(
  get_ray_attacks<Direction::West, true>(E4, BITBOARD_EMPTY) == set_bits(D4, C4, B4, A4));

} // namespace

DOCTEST_TEST_CASE("ray table contains expected cardinal rays from E4")
{
  DOCTEST_CHECK(ray_table_entry(Direction::North, E4) == set_bits(E5, E6, E7, E8));
  DOCTEST_CHECK(ray_table_entry(Direction::South, E4) == set_bits(E3, E2, E1));
  DOCTEST_CHECK(ray_table_entry(Direction::East, E4) == set_bits(F4, G4, H4));
  DOCTEST_CHECK(ray_table_entry(Direction::West, E4) == set_bits(D4, C4, B4, A4));
}

DOCTEST_TEST_CASE("ray table contains expected diagonal rays from E4")
{
  DOCTEST_CHECK(ray_table_entry(Direction::NorthEast, E4) == set_bits(F5, G6, H7));
  DOCTEST_CHECK(ray_table_entry(Direction::NorthWest, E4) == set_bits(D5, C6, B7, A8));
  DOCTEST_CHECK(ray_table_entry(Direction::SouthEast, E4) == set_bits(F3, G2, H1));
  DOCTEST_CHECK(ray_table_entry(Direction::SouthWest, E4) == set_bits(D3, C2, B1));
}

DOCTEST_TEST_CASE("edge squares have empty rays in blocked-off directions")
{
  DOCTEST_CHECK(ray_table_entry(Direction::East, H4) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_table_entry(Direction::West, A4) == BITBOARD_EMPTY);

  DOCTEST_CHECK(ray_table_entry(Direction::North, E8) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_table_entry(Direction::South, E1) == BITBOARD_EMPTY);

  DOCTEST_CHECK(ray_table_entry(Direction::NorthEast, H8) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_table_entry(Direction::NorthWest, A8) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_table_entry(Direction::SouthEast, H1) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_table_entry(Direction::SouthWest, A1) == BITBOARD_EMPTY);
}

DOCTEST_TEST_CASE("is_positive_direction matches square-index monotonicity")
{
  DOCTEST_CHECK(is_positive_direction(Direction::North));
  DOCTEST_CHECK_FALSE(is_positive_direction(Direction::South));

  DOCTEST_CHECK_FALSE(is_positive_direction(Direction::East));
  DOCTEST_CHECK(is_positive_direction(Direction::West));

  DOCTEST_CHECK(is_positive_direction(Direction::NorthEast));
  DOCTEST_CHECK(is_positive_direction(Direction::NorthWest));

  DOCTEST_CHECK_FALSE(is_positive_direction(Direction::SouthEast));
  DOCTEST_CHECK_FALSE(is_positive_direction(Direction::SouthWest));
}

DOCTEST_TEST_CASE("get_ray_attacks returns full ray when there are no blockers")
{
  DOCTEST_CHECK(get_ray_attacks<Direction::North>(E4, BITBOARD_EMPTY) == set_bits(E5, E6, E7, E8));

  DOCTEST_CHECK(get_ray_attacks<Direction::South>(E4, BITBOARD_EMPTY) == set_bits(E3, E2, E1));

  DOCTEST_CHECK(get_ray_attacks<Direction::East>(E4, BITBOARD_EMPTY) == set_bits(F4, G4, H4));

  DOCTEST_CHECK(get_ray_attacks<Direction::West>(E4, BITBOARD_EMPTY) == set_bits(D4, C4, B4, A4));

  DOCTEST_CHECK(get_ray_attacks<Direction::NorthEast>(E4, BITBOARD_EMPTY) == set_bits(F5, G6, H7));

  DOCTEST_CHECK(
    get_ray_attacks<Direction::NorthWest>(E4, BITBOARD_EMPTY) == set_bits(D5, C6, B7, A8));

  DOCTEST_CHECK(get_ray_attacks<Direction::SouthEast>(E4, BITBOARD_EMPTY) == set_bits(F3, G2, H1));

  DOCTEST_CHECK(get_ray_attacks<Direction::SouthWest>(E4, BITBOARD_EMPTY) == set_bits(D3, C2, B1));
}

DOCTEST_TEST_CASE("get_ray_attacks includes nearest blocker and excludes beyond it")
{
  DOCTEST_CHECK(get_ray_attacks<Direction::North>(E4, square_bitrep(E6)) == set_bits(E5, E6));

  DOCTEST_CHECK(get_ray_attacks<Direction::South>(E4, square_bitrep(E2)) == set_bits(E3, E2));

  DOCTEST_CHECK(get_ray_attacks<Direction::East>(E4, square_bitrep(G4)) == set_bits(F4, G4));

  DOCTEST_CHECK(get_ray_attacks<Direction::West>(E4, square_bitrep(C4)) == set_bits(D4, C4));

  DOCTEST_CHECK(get_ray_attacks<Direction::NorthEast>(E4, square_bitrep(G6)) == set_bits(F5, G6));

  DOCTEST_CHECK(get_ray_attacks<Direction::NorthWest>(E4, square_bitrep(C6)) == set_bits(D5, C6));

  DOCTEST_CHECK(get_ray_attacks<Direction::SouthEast>(E4, square_bitrep(G2)) == set_bits(F3, G2));

  DOCTEST_CHECK(get_ray_attacks<Direction::SouthWest>(E4, square_bitrep(C2)) == set_bits(D3, C2));
}

DOCTEST_TEST_CASE("get_ray_attacks chooses nearest blocker when multiple blockers exist")
{
  DOCTEST_CHECK(get_ray_attacks<Direction::North>(E4, set_bits(E6, E8)) == set_bits(E5, E6));

  DOCTEST_CHECK(get_ray_attacks<Direction::South>(E4, set_bits(E1, E2)) == set_bits(E3, E2));

  DOCTEST_CHECK(get_ray_attacks<Direction::East>(E4, set_bits(F4, H4)) == set_bits(F4));

  DOCTEST_CHECK(get_ray_attacks<Direction::West>(E4, set_bits(D4, A4)) == set_bits(D4));

  DOCTEST_CHECK(get_ray_attacks<Direction::NorthEast>(E4, set_bits(F5, H7)) == set_bits(F5));

  DOCTEST_CHECK(get_ray_attacks<Direction::NorthWest>(E4, set_bits(D5, A8)) == set_bits(D5));

  DOCTEST_CHECK(get_ray_attacks<Direction::SouthEast>(E4, set_bits(F3, H1)) == set_bits(F3));

  DOCTEST_CHECK(get_ray_attacks<Direction::SouthWest>(E4, set_bits(D3, B1)) == set_bits(D3));
}

DOCTEST_TEST_CASE("get_ray_attacks ignores blockers outside the queried ray")
{
  const Bitboard off_ray_blockers = set_bits(E4, A1, H8, D5, F3);

  DOCTEST_CHECK(
    get_ray_attacks<Direction::North>(E4, off_ray_blockers) == set_bits(E5, E6, E7, E8));

  DOCTEST_CHECK(get_ray_attacks<Direction::East>(E4, off_ray_blockers) == set_bits(F4, G4, H4));

  DOCTEST_CHECK(get_ray_attacks<Direction::West>(E4, off_ray_blockers) == set_bits(D4, C4, B4, A4));
}

DOCTEST_TEST_CASE("runtime direction dispatch matches template dispatch")
{
  const Bitboard occupied = set_bits(E6, E2, G4, C4, G6, C6, G2, C2);

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::North) ==
                get_ray_attacks<Direction::North>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::South) ==
                get_ray_attacks<Direction::South>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::East) ==
                get_ray_attacks<Direction::East>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::West) ==
                get_ray_attacks<Direction::West>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::NorthEast) ==
                get_ray_attacks<Direction::NorthEast>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::NorthWest) ==
                get_ray_attacks<Direction::NorthWest>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::SouthEast) ==
                get_ray_attacks<Direction::SouthEast>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks(E4, occupied, Direction::SouthWest) ==
                get_ray_attacks<Direction::SouthWest>(E4, occupied));
}

DOCTEST_TEST_CASE("constexpr ray attack path matches runtime ray attack path")
{
  const Bitboard occupied = set_bits(E6, E8, G4, H4, C6, A8);

  DOCTEST_CHECK(get_ray_attacks<Direction::North, true>(E4, occupied) ==
                get_ray_attacks<Direction::North, false>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks<Direction::East, true>(E4, occupied) ==
                get_ray_attacks<Direction::East, false>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks<Direction::NorthWest, true>(E4, occupied) ==
                get_ray_attacks<Direction::NorthWest, false>(E4, occupied));

  DOCTEST_CHECK(get_ray_attacks<true>(E4, occupied, Direction::North) ==
                get_ray_attacks<false>(E4, occupied, Direction::North));
}

DOCTEST_TEST_CASE("ray_between_squares excludes origin and includes destination")
{
  DOCTEST_CHECK(ray_between_squares(H1, H4) == set_bits(H2, H3, H4));
  DOCTEST_CHECK(ray_between_squares(H4, H1) == set_bits(H3, H2, H1));

  DOCTEST_CHECK(ray_between_squares(E4, H4) == set_bits(F4, G4, H4));
  DOCTEST_CHECK(ray_between_squares(E4, A4) == set_bits(D4, C4, B4, A4));

  DOCTEST_CHECK(ray_between_squares(E4, E8) == set_bits(E5, E6, E7, E8));
  DOCTEST_CHECK(ray_between_squares(E4, E1) == set_bits(E3, E2, E1));
}

DOCTEST_TEST_CASE("ray_between_squares handles diagonal alignment")
{
  DOCTEST_CHECK(ray_between_squares(E4, H7) == set_bits(F5, G6, H7));
  DOCTEST_CHECK(ray_between_squares(E4, A8) == set_bits(D5, C6, B7, A8));

  DOCTEST_CHECK(ray_between_squares(E4, H1) == set_bits(F3, G2, H1));
  DOCTEST_CHECK(ray_between_squares(E4, B1) == set_bits(D3, C2, B1));
}

DOCTEST_TEST_CASE("ray_between_squares returns empty for non-aligned squares")
{
  DOCTEST_CHECK(ray_between_squares(E4, F6) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_between_squares(E4, C5) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_between_squares(E4, F2) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_between_squares(E4, E4) == BITBOARD_EMPTY);
}

DOCTEST_TEST_CASE("ray_between_squares_exclusive excludes both endpoints")
{
  DOCTEST_CHECK(ray_between_squares_exclusive(H1, H4) == set_bits(H2, H3));
  DOCTEST_CHECK(ray_between_squares_exclusive(H4, H1) == set_bits(H3, H2));

  DOCTEST_CHECK(ray_between_squares_exclusive(E4, H4) == set_bits(F4, G4));
  DOCTEST_CHECK(ray_between_squares_exclusive(E4, A4) == set_bits(D4, C4, B4));

  DOCTEST_CHECK(ray_between_squares_exclusive(E4, H7) == set_bits(F5, G6));
  DOCTEST_CHECK(ray_between_squares_exclusive(E4, A8) == set_bits(D5, C6, B7));

  DOCTEST_CHECK(ray_between_squares_exclusive(E4, F6) == BITBOARD_EMPTY);
  DOCTEST_CHECK(ray_between_squares_exclusive(E4, E4) == BITBOARD_EMPTY);
}

DOCTEST_TEST_CASE("rays between table matches direct ray attacks for aligned examples")
{
  DOCTEST_CHECK(
    ray_between_squares(E4, E8) == get_ray_attacks<Direction::North>(E4, square_bitrep(E8)));

  DOCTEST_CHECK(
    ray_between_squares(E4, E1) == get_ray_attacks<Direction::South>(E4, square_bitrep(E1)));

  DOCTEST_CHECK(
    ray_between_squares(E4, H4) == get_ray_attacks<Direction::East>(E4, square_bitrep(H4)));

  DOCTEST_CHECK(
    ray_between_squares(E4, A4) == get_ray_attacks<Direction::West>(E4, square_bitrep(A4)));

  DOCTEST_CHECK(
    ray_between_squares(E4, H7) == get_ray_attacks<Direction::NorthEast>(E4, square_bitrep(H7)));

  DOCTEST_CHECK(
    ray_between_squares(E4, A8) == get_ray_attacks<Direction::NorthWest>(E4, square_bitrep(A8)));

  DOCTEST_CHECK(
    ray_between_squares(E4, H1) == get_ray_attacks<Direction::SouthEast>(E4, square_bitrep(H1)));

  DOCTEST_CHECK(
    ray_between_squares(E4, B1) == get_ray_attacks<Direction::SouthWest>(E4, square_bitrep(B1)));
}

} // namespace kairos::engine
