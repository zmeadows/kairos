#include "quad.h"

#include <doctest/doctest.h>

#include <array>

namespace kairos::engine {

namespace {

[[nodiscard]] std::array<Bitboard, 4> unpack_to_array(const QuadBitboard qbb)
{
  std::array<Bitboard, 4> lanes{};
  unpack(qbb, lanes.data());
  return lanes;
}

void check_lanes(const QuadBitboard qbb, const std::array<Bitboard, 4>& expected)
{
  CHECK(unpack_to_array(qbb) == expected);
}

} // namespace

static_assert(sizeof(QuadBitboard) == sizeof(Bitboard) * 4);
static_assert(sizeof(QuadBitboard) == 32);

TEST_CASE("quad pack stores four bitboard lanes in argument order")
{
  constexpr Bitboard lane0 = 0x0123456789ABCDEFULL;
  constexpr Bitboard lane1 = 0xFEDCBA9876543210ULL;
  constexpr Bitboard lane2 = 0x0000000000000001ULL;
  constexpr Bitboard lane3 = 0x8000000000000000ULL;

  check_lanes(pack(lane0, lane1, lane2, lane3), {lane0, lane1, lane2, lane3});
}

TEST_CASE("quad pack broadcasts one bitboard into all lanes")
{
  constexpr Bitboard bb = 0xA55A00FFFF0000FFULL;

  check_lanes(pack(bb), {bb, bb, bb, bb});
}

TEST_CASE("quad unpack writes exactly four unaligned bitboard lanes")
{
  constexpr Bitboard sentinel = 0xDEADBEEFCAFEBABEULL;

  std::array<Bitboard, 6> lanes = {
    sentinel,
    sentinel,
    sentinel,
    sentinel,
    sentinel,
    sentinel,
  };

  unpack(pack(1, 2, 3, 4), lanes.data() + 1);

  CHECK(lanes[0] == sentinel);
  CHECK(lanes[1] == 1);
  CHECK(lanes[2] == 2);
  CHECK(lanes[3] == 3);
  CHECK(lanes[4] == 4);
  CHECK(lanes[5] == sentinel);
}

TEST_CASE("quad bitwise AND is lane-wise")
{
  const QuadBitboard lhs = pack(
    0xFFFF0000FFFF0000ULL, 0xAAAAAAAAAAAAAAAAULL, 0x123456789ABCDEF0ULL, 0x0000000000000000ULL);

  const QuadBitboard rhs = pack(
    0x00FFFF0000FFFF00ULL, 0xCCCCCCCCCCCCCCCCULL, 0x0F0F0F0F0F0F0F0FULL, 0xFFFFFFFFFFFFFFFFULL);

  check_lanes(and_qbb(lhs, rhs),
    {
      0x00FF000000FF0000ULL,
      0x8888888888888888ULL,
      0x020406080A0C0E00ULL,
      0x0000000000000000ULL,
    });
}

TEST_CASE("quad bitwise OR is lane-wise")
{
  const QuadBitboard lhs = pack(
    0xFFFF0000FFFF0000ULL, 0xAAAAAAAAAAAAAAAAULL, 0x123456789ABCDEF0ULL, 0x0000000000000000ULL);

  const QuadBitboard rhs = pack(
    0x00FFFF0000FFFF00ULL, 0xCCCCCCCCCCCCCCCCULL, 0x0F0F0F0F0F0F0F0FULL, 0xFFFFFFFFFFFFFFFFULL);

  check_lanes(or_qbb(lhs, rhs),
    {
      0xFFFFFF00FFFFFF00ULL,
      0xEEEEEEEEEEEEEEEEULL,
      0x1F3F5F7F9FBFDFFFULL,
      0xFFFFFFFFFFFFFFFFULL,
    });
}

TEST_CASE("quad OR assignment mutates the left operand and returns it")
{
  QuadBitboard       lhs = pack(0x01ULL, 0x02ULL, 0x04ULL, 0x08ULL);
  const QuadBitboard rhs = pack(0x10ULL, 0x20ULL, 0x40ULL, 0x80ULL);

  QuadBitboard& returned = or_eq_qbb(lhs, rhs);

  CHECK(&returned == &lhs);
  check_lanes(lhs, {0x11ULL, 0x22ULL, 0x44ULL, 0x88ULL});
}

TEST_CASE("quad variable left shift is lane-wise")
{
  const QuadBitboard values = pack(
    0x0000000000000001ULL, 0x0000000000000002ULL, 0x0000000000000003ULL, 0x8000000000000000ULL);

  const QuadBitboard shifts = pack(0, 1, 4, 1);

  check_lanes(shl_qbb(values, shifts),
    {
      0x0000000000000001ULL,
      0x0000000000000004ULL,
      0x0000000000000030ULL,
      0x0000000000000000ULL,
    });
}

TEST_CASE("quad variable right shift is lane-wise")
{
  const QuadBitboard values = pack(
    0x8000000000000000ULL, 0x00000000000000F0ULL, 0x0000000000000001ULL, 0xFFFFFFFFFFFFFFFFULL);

  const QuadBitboard shifts = pack(63, 4, 1, 0);

  check_lanes(shr_qbb(values, shifts),
    {
      0x0000000000000001ULL,
      0x000000000000000FULL,
      0x0000000000000000ULL,
      0xFFFFFFFFFFFFFFFFULL,
    });
}

TEST_CASE("quad variable shifts by 64 or more produce zero lanes")
{
  const QuadBitboard values = pack(
    0x0000000000000001ULL, 0x8000000000000000ULL, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL);

  const QuadBitboard shifts = pack(64, 65, 64, 127);

  check_lanes(shl_qbb(values, shifts), {0, 0, 0, 0});
  check_lanes(shr_qbb(values, shifts), {0, 0, 0, 0});
}

TEST_CASE("quad reduce OR combines all four lanes")
{
  CHECK(reduce_or_qbb(pack(0, 0, 0, 0)) == Bitboard{0});

  CHECK(reduce_or_qbb(pack(0x00000000000000FFULL,
          0x000000000000FF00ULL,
          0x00000000FFFF0000ULL,
          0xFFFFFFFF00000000ULL)) == 0xFFFFFFFFFFFFFFFFULL);

  CHECK(reduce_or_qbb(pack(0x0000000000000001ULL,
          0x0000000000000100ULL,
          0x0000000000010000ULL,
          0x0000000001000000ULL)) == 0x0000000001010101ULL);
}

TEST_CASE("quad operations compose without corrupting lane order")
{
  const QuadBitboard masks = pack(
    0x00000000000000FFULL, 0x000000000000FF00ULL, 0x0000000000FF0000ULL, 0x00000000FF000000ULL);

  const QuadBitboard shifts   = pack(8, 8, 8, 8);
  const QuadBitboard shifted  = shl_qbb(masks, shifts);
  const QuadBitboard combined = or_qbb(masks, shifted);

  check_lanes(combined,
    {
      0x000000000000FFFFULL,
      0x0000000000FFFF00ULL,
      0x00000000FFFF0000ULL,
      0x000000FFFF000000ULL,
    });
}

} // namespace kairos::engine
