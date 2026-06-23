#pragma once

#include "compiler.h"
#include "prelude.h"

#include <cstdint>
#include <immintrin.h>
#include <type_traits>

namespace kairos::engine {

using QuadBitboard = __m256i;

static_assert(sizeof(Bitboard) == sizeof(std::uint64_t));
static_assert(std::is_unsigned_v<Bitboard>);

/* clang-format off */
[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard pack(
  const Bitboard b1, const Bitboard b2, const Bitboard b3, const Bitboard b4)
{
  const std::uint64_t lanes[4] = { // NOLINT(modernize-avoid-c-arrays)
    static_cast<std::uint64_t>(b1),
    static_cast<std::uint64_t>(b2),
    static_cast<std::uint64_t>(b3),
    static_cast<std::uint64_t>(b4),
  };

  return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(lanes));
}

[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard pack(const Bitboard bb)
{
  const std::uint64_t lanes[4] = { // NOLINT(modernize-avoid-c-arrays)
    static_cast<std::uint64_t>(bb),
    static_cast<std::uint64_t>(bb),
    static_cast<std::uint64_t>(bb),
    static_cast<std::uint64_t>(bb),
  };

  return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(lanes));
}
/* clang-format on */

KAIROS_FORCE_INLINE void unpack(const QuadBitboard qbb, Bitboard* const bbs)
{
  _mm256_storeu_si256(reinterpret_cast<__m256i*>(bbs), qbb);
}

[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard and_qbb(
  const QuadBitboard qbb1, const QuadBitboard qbb2)
{
  return _mm256_and_si256(qbb1, qbb2);
}

[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard or_qbb(
  const QuadBitboard qbb1, const QuadBitboard qbb2)
{
  return _mm256_or_si256(qbb1, qbb2);
}

KAIROS_FORCE_INLINE QuadBitboard& or_eq_qbb(QuadBitboard& qbb1, const QuadBitboard qbb2)
{
  qbb1 = or_qbb(qbb1, qbb2);
  return qbb1;
}

[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard shl_qbb(
  const QuadBitboard qbb1, const QuadBitboard qbb2)
{
  return _mm256_sllv_epi64(qbb1, qbb2);
}

[[nodiscard]] KAIROS_FORCE_INLINE QuadBitboard shr_qbb(
  const QuadBitboard qbb1, const QuadBitboard qbb2)
{
  return _mm256_srlv_epi64(qbb1, qbb2);
}

[[nodiscard]] KAIROS_FORCE_INLINE Bitboard reduce_or_qbb(const QuadBitboard x)
{
  const __m128i lo = _mm256_castsi256_si128(x);
  const __m128i hi = _mm256_extracti128_si256(x, 1);

  __m128i v = _mm_or_si128(lo, hi);
  v         = _mm_or_si128(v, _mm_unpackhi_epi64(v, v));

  return static_cast<Bitboard>(static_cast<std::uint64_t>(_mm_cvtsi128_si64(v)));
}

} // namespace kairos::engine
