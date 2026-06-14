#pragma once

#include "compiler.h"
#include "prelude.h"

#if defined(_MSC_VER)
#  include <intrin.h>
#endif

#include <algorithm>
#include <array>
#include <type_traits>

namespace kairos::engine::detail {

template <std::size_t N>
struct FixedString {
  char value[N]{}; // NOLINT(modernize-avoid-c-arrays)

  constexpr FixedString(const char (&str)[N]) noexcept // NOLINT(modernize-avoid-c-arrays)
  {
    std::copy_n(str, N, value);
  }

  [[nodiscard]] constexpr char operator[](std::size_t i) const noexcept { return value[i]; }

  [[nodiscard]] static constexpr std::size_t size() noexcept { return N; }
};

template <FixedString STR, std::size_t... Is>
[[nodiscard]] consteval Bitboard bb_from_binary_impl(std::index_sequence<Is...> /*unused*/)
{
  static_assert(STR.size() == 65, "BB requires exactly 64 binary digits.");

  static_assert(((STR[Is] == '0' || STR[Is] == '1') && ...), "BB accepts only '0' and '1'.");

  Bitboard result = 0;

  (
    [&] {
      if constexpr (STR[Is] == '1') {
        result |= Bitboard{1} << (63 - Is);
      }
    }(),
    ...);

  return result;
}

} // namespace kairos::engine::detail

namespace kairos::engine {

template <detail::FixedString Str>
[[nodiscard]] consteval Bitboard BB()
{
  static_assert(Str.size() == 65, "BB requires exactly 64 binary digits.");
  return detail::bb_from_binary_impl<Str>(std::make_index_sequence<64>{});
}

inline constexpr const Bitboard BITBOARD_FULL  = 0xFFFFFFFFFFFFFFFF;
inline constexpr const Bitboard BITBOARD_EMPTY = 0x0;

inline constexpr Bitboard H_FILE = BB<"00000001"
                                      "00000001"
                                      "00000001"
                                      "00000001"
                                      "00000001"
                                      "00000001"
                                      "00000001"
                                      "00000001">();

inline constexpr Bitboard G_FILE = H_FILE << 1;
inline constexpr Bitboard F_FILE = H_FILE << 2;
inline constexpr Bitboard E_FILE = H_FILE << 3;
inline constexpr Bitboard D_FILE = H_FILE << 4;
inline constexpr Bitboard C_FILE = H_FILE << 5;
inline constexpr Bitboard B_FILE = H_FILE << 6;
inline constexpr Bitboard A_FILE = H_FILE << 7;

inline constexpr Bitboard NOT_A_FILE = ~A_FILE;
inline constexpr Bitboard NOT_B_FILE = ~B_FILE;
inline constexpr Bitboard NOT_C_FILE = ~C_FILE;
inline constexpr Bitboard NOT_D_FILE = ~D_FILE;
inline constexpr Bitboard NOT_E_FILE = ~E_FILE;
inline constexpr Bitboard NOT_F_FILE = ~F_FILE;
inline constexpr Bitboard NOT_G_FILE = ~G_FILE;
inline constexpr Bitboard NOT_H_FILE = ~H_FILE;

inline constexpr Bitboard FIRST_RANK = BB<"00000000"
                                          "00000000"
                                          "00000000"
                                          "00000000"
                                          "00000000"
                                          "00000000"
                                          "00000000"
                                          "11111111">();

inline constexpr Bitboard SECOND_RANK  = FIRST_RANK << 8 * 1;
inline constexpr Bitboard THIRD_RANK   = FIRST_RANK << 8 * 2;
inline constexpr Bitboard FOURTH_RANK  = FIRST_RANK << 8 * 3;
inline constexpr Bitboard FIFTH_RANK   = FIRST_RANK << 8 * 4;
inline constexpr Bitboard SIXTH_RANK   = FIRST_RANK << 8 * 5;
inline constexpr Bitboard SEVENTH_RANK = FIRST_RANK << 8 * 6;
inline constexpr Bitboard EIGHTH_RANK  = FIRST_RANK << 8 * 7;

inline constexpr Bitboard NOT_FIRST_RANK   = ~FIRST_RANK;
inline constexpr Bitboard NOT_SECOND_RANK  = ~SECOND_RANK;
inline constexpr Bitboard NOT_THIRD_RANK   = ~THIRD_RANK;
inline constexpr Bitboard NOT_FOURTH_RANK  = ~FOURTH_RANK;
inline constexpr Bitboard NOT_FIFTH_RANK   = ~FIFTH_RANK;
inline constexpr Bitboard NOT_SIXTH_RANK   = ~SIXTH_RANK;
inline constexpr Bitboard NOT_SEVENTH_RANK = ~SEVENTH_RANK;
inline constexpr Bitboard NOT_EIGHTH_RANK  = ~EIGHTH_RANK;

inline constexpr Bitboard MAIN_DIAGONAL = BB<"00000001"
                                             "00000010"
                                             "00000100"
                                             "00001000"
                                             "00010000"
                                             "00100000"
                                             "01000000"
                                             "10000000">();

inline constexpr Bitboard MAIN_ANTIDIAGONAL = BB<"10000000"
                                                 "01000000"
                                                 "00100000"
                                                 "00010000"
                                                 "00001000"
                                                 "00000100"
                                                 "00000010"
                                                 "00000001">();

inline constexpr Bitboard INNER_SQUARES = BB<"00000000"
                                             "01111110"
                                             "01111110"
                                             "01111110"
                                             "01111110"
                                             "01111110"
                                             "01111110"
                                             "00000000">();

inline constexpr Bitboard OUTER_SQUARES = BB<"11111111"
                                             "10000001"
                                             "10000001"
                                             "10000001"
                                             "10000001"
                                             "10000001"
                                             "10000001"
                                             "11111111">();

inline constexpr Bitboard CORNER_SQUARES = BB<"10000001"
                                              "00000000"
                                              "00000000"
                                              "00000000"
                                              "00000000"
                                              "00000000"
                                              "00000000"
                                              "10000001">();

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard square_bitrep(Square sq) noexcept
{
  return static_cast<Bitboard>(1) << sq;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool bitboard_is_empty(const Bitboard bb) noexcept
{
  return bb == BITBOARD_EMPTY;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool bitboard_is_occupied(const Bitboard bb) noexcept
{
  return bb != BITBOARD_EMPTY;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool bitboard_is_full(const Bitboard bb) noexcept
{
  return bb == BITBOARD_FULL;
}

constexpr KAIROS_FORCE_INLINE Bitboard set_bit(Bitboard bb, Square sq) noexcept
{
  return bb | (Bitboard(1) << sq);
}

constexpr KAIROS_FORCE_INLINE Bitboard clear_bit(Bitboard bb, Square sq) noexcept
{
  return bb & ~(Bitboard(1) << sq);
}

constexpr KAIROS_FORCE_INLINE Bitboard toggle_bit(Bitboard bb, Square sq) noexcept
{
  return bb ^ (Bitboard(1) << sq);
}

constexpr KAIROS_FORCE_INLINE bool check_bit(Bitboard bb, Square sq) noexcept
{
  return ((bb >> sq) & Bitboard(1)) > 0;
}

constexpr KAIROS_FORCE_INLINE Bitboard set_bits(auto... sqs) noexcept
{
  static_assert(
    (std::is_same_v<decltype(sqs), Square> && ...), "set_bits only accepts Square inputs");
  return (square_bitrep(sqs) | ...);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE I32 bitboard_popcount_constexpr(Bitboard bb) noexcept
{
  I32 count = 0;

  while (bb != 0) {
    bb &= bb - 1;
    ++count;
  }

  return count;
}

[[nodiscard]] KAIROS_FORCE_INLINE I32 bitboard_popcount(Bitboard bb) noexcept
{
#if defined(_MSC_VER)
  return static_cast<I32>(__popcnt64(bb));

#elif defined(__clang__) || defined(__GNUC__)
  return static_cast<I32>(__builtin_popcountll(bb));

#else
  return bitboard_popcount_constexpr(bb);
#endif
}

constexpr KAIROS_FORCE_INLINE Bitboard bitboard_flipped(Bitboard bb) noexcept
{
  return ~bb;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Square bitboard_bsf_constexpr(Bitboard bb) noexcept
{
  assert(bb != 0);

  Square idx = 0;

  while ((bb & Bitboard{1}) == 0) {
    bb >>= 1;
    ++idx;
  }

  return idx;
}

[[nodiscard]] KAIROS_FORCE_INLINE Square bitboard_bsf(Bitboard bb) noexcept
{
  assert(bb != 0);

#if defined(_MSC_VER)
  unsigned long idx = 0;
  _BitScanForward64(&idx, bb);
  return static_cast<Square>(idx);

#elif defined(__clang__) || defined(__GNUC__)
  return static_cast<Square>(__builtin_ctzll(bb));

#else
  return bitboard_bsf_constexpr(bb);
#endif
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Square bitboard_bsr_constexpr(Bitboard bb) noexcept
{
  assert(bb != 0);

  Square idx = 63;

  while ((bb & (Bitboard{1} << 63)) == 0) {
    bb <<= 1;
    --idx;
  }

  return idx;
}

[[nodiscard]] KAIROS_FORCE_INLINE Square bitboard_bsr(Bitboard bb) noexcept
{
  assert(bb != 0);

#if defined(_MSC_VER)
  unsigned long idx = 0;
  _BitScanReverse64(&idx, bb);
  return static_cast<Square>(idx);

#elif defined(__clang__) || defined(__GNUC__)
  return static_cast<Square>(63 - __builtin_clzll(bb));

#else
  return bitboard_bsr_constexpr(bb);
#endif
}

template <typename Callable>
constexpr KAIROS_FORCE_INLINE void serialize(Bitboard bb, Callable&& f) noexcept
{
  while (bb != 0) {
    f(bitboard_bsf(bb));
    bb &= (bb - 1);
  }
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard bitboard_shifted(
  Bitboard bb, Direction dir) noexcept
{
  switch (dir) {
    case Direction::North:
      return bb << 8;

    case Direction::South:
      return bb >> 8;

    case Direction::East:
      return (bb & NOT_H_FILE) >> 1;

    case Direction::West:
      return (bb & NOT_A_FILE) << 1;

    case Direction::NorthEast:
      return (bb & NOT_H_FILE) << 7;

    case Direction::NorthWest:
      return (bb & NOT_A_FILE) << 9;

    case Direction::SouthEast:
      return (bb & NOT_H_FILE) >> 9;

    case Direction::SouthWest:
      return (bb & NOT_A_FILE) >> 7;
  }

  return 0;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE I32 rank_index(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return sq >> 3;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE I32 file_index(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return sq & 7;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard rank_mask(Square sq) noexcept
{
  return FIRST_RANK << (rank_index(sq) * 8);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard file_mask(Square sq) noexcept
{
  return H_FILE << file_index(sq);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard rank_mask_ex(Square sq) noexcept
{
  return rank_mask(sq) ^ square_bitrep(sq);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard file_mask_ex(Square sq) noexcept
{
  return file_mask(sq) ^ square_bitrep(sq);
}

inline constexpr std::array<Bitboard, 64> DIAG_MASKS = [] {
  std::array<Bitboard, 64> masks{};

  for (Square sq = 0; sq < 64; ++sq) {
    const I32 rank = sq >> 3;
    const I32 file = sq & 7; // h=0, g=1, ..., a=7

    Bitboard mask = 0;

    for (I32 r = 0; r < 8; ++r) {
      for (I32 f = 0; f < 8; ++f) {
        if ((r - f) == (rank - file)) {
          mask |= Bitboard{1} << ((r * 8) + f);
        }
      }
    }

    masks[static_cast<std::size_t>(sq)] = mask;
  }

  return masks;
}();

inline constexpr std::array<Bitboard, 64> ANTIDIAG_MASKS = [] {
  std::array<Bitboard, 64> masks{};

  for (Square sq = 0; sq < 64; ++sq) {
    const I32 rank = sq >> 3;
    const I32 file = sq & 7; // h=0, g=1, ..., a=7

    Bitboard mask = 0;

    for (I32 r = 0; r < 8; ++r) {
      for (I32 f = 0; f < 8; ++f) {
        if ((r + f) == (rank + file)) {
          mask |= Bitboard{1} << ((r * 8) + f);
        }
      }
    }

    masks[static_cast<std::size_t>(sq)] = mask;
  }

  return masks;
}();

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard diag_mask(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return DIAG_MASKS[static_cast<std::size_t>(sq)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard antidiag_mask(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return ANTIDIAG_MASKS[static_cast<std::size_t>(sq)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard diag_mask_ex(Square sq) noexcept
{
  return diag_mask(sq) ^ square_bitrep(sq);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard antidiag_mask_ex(Square sq) noexcept
{
  return antidiag_mask(sq) ^ square_bitrep(sq);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard bishop_mask_ex(Square sq) noexcept
{
  return diag_mask_ex(sq) | antidiag_mask_ex(sq);
}

} // namespace kairos::engine
