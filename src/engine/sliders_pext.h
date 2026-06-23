#pragma once

#include "bitboard.h"
#include "rays.h"
#include "sliders_classic.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <immintrin.h>

namespace kairos::engine {

// A PEXT slider table maps the relevant occupancy bits for a square to the
// corresponding full 64-bit attack bitboard. Rook masks use 102400 entries and
// bishop masks use 5248 entries when ray endpoints are excluded correctly.
inline constexpr U32 PEXT_ROOK_TABLE_ENTRIES   = 102400;
inline constexpr U32 PEXT_BISHOP_TABLE_ENTRIES = 5248;
inline constexpr U32 PEXT_ATTACK_TABLE_ENTRIES =
  PEXT_ROOK_TABLE_ENTRIES + PEXT_BISHOP_TABLE_ENTRIES;

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard rook_relevant_occupancy_mask(
  Square sq) noexcept
{
  assert(is_valid_square(sq));

  return (get_ray_attacks<Direction::North, true>(sq, BITBOARD_EMPTY) & NOT_EIGHTH_RANK) |
         (get_ray_attacks<Direction::South, true>(sq, BITBOARD_EMPTY) & NOT_FIRST_RANK) |
         (get_ray_attacks<Direction::East, true>(sq, BITBOARD_EMPTY) & NOT_H_FILE) |
         (get_ray_attacks<Direction::West, true>(sq, BITBOARD_EMPTY) & NOT_A_FILE);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard bishop_relevant_occupancy_mask(
  Square sq) noexcept
{
  assert(is_valid_square(sq));

  return (get_ray_attacks<Direction::NorthEast, true>(sq, BITBOARD_EMPTY) &
           ~(EIGHTH_RANK | H_FILE)) |
         (get_ray_attacks<Direction::NorthWest, true>(sq, BITBOARD_EMPTY) &
           ~(EIGHTH_RANK | A_FILE)) |
         (get_ray_attacks<Direction::SouthEast, true>(sq, BITBOARD_EMPTY) &
           ~(FIRST_RANK | H_FILE)) |
         (get_ray_attacks<Direction::SouthWest, true>(sq, BITBOARD_EMPTY) & ~(FIRST_RANK | A_FILE));
}

[[nodiscard]] consteval U32 count_rook_pext_entries() noexcept
{
  U32 entries = 0;

  for (Square sq = 0; sq < 64; ++sq) {
    entries += U32{1} << bitboard_popcount_constexpr(rook_relevant_occupancy_mask(sq));
  }

  return entries;
}

[[nodiscard]] consteval U32 count_bishop_pext_entries() noexcept
{
  U32 entries = 0;

  for (Square sq = 0; sq < 64; ++sq) {
    entries += U32{1} << bitboard_popcount_constexpr(bishop_relevant_occupancy_mask(sq));
  }

  return entries;
}

static_assert(count_rook_pext_entries() == PEXT_ROOK_TABLE_ENTRIES);
static_assert(count_bishop_pext_entries() == PEXT_BISHOP_TABLE_ENTRIES);

struct PextSliderTables {
  std::array<Bitboard, 64> rook_masks{};
  std::array<Bitboard, 64> bishop_masks{};

  std::array<U32, 64> rook_offsets{};
  std::array<U32, 64> bishop_offsets{};

  alignas(64) std::array<Bitboard, PEXT_ATTACK_TABLE_ENTRIES> attacks{};

  bool initialized = false;
};

inline PextSliderTables PEXT_SLIDER_TABLES{};

[[nodiscard]] KAIROS_FORCE_INLINE U64 pext_u64(U64 value, U64 mask) noexcept
{
#if defined(__BMI2__) || defined(_MSC_VER)
  return _pext_u64(value, mask);
#else
#  error "sliders_pext.h requires BMI2. Compile this target with -mbmi2."
#endif
}

template <typename Callable>
KAIROS_FORCE_INLINE void for_each_occupancy_subset(Bitboard mask, Callable&& f) noexcept
{
  Bitboard subset = BITBOARD_EMPTY;

  while (true) {
    f(subset);

    subset = (subset - mask) & mask;

    if (subset == BITBOARD_EMPTY) {
      break;
    }
  }
}

inline void init_pext_tables() noexcept
{
  auto& tables = PEXT_SLIDER_TABLES;

  if (tables.initialized) {
    return;
  }

  U32 next_table_index = 0;

  for (Square sq = 0; sq < 64; ++sq) {
    const auto idx  = static_cast<std::size_t>(sq);
    const auto mask = rook_relevant_occupancy_mask(sq);

    tables.rook_masks[idx]   = mask;
    tables.rook_offsets[idx] = next_table_index;

    for_each_occupancy_subset(mask, [&](Bitboard occupied) {
      const auto table_index =
        static_cast<std::size_t>(tables.rook_offsets[idx] + pext_u64(occupied, mask));

      tables.attacks[table_index] = rook_attacks_classic(sq, occupied);
    });

    next_table_index += static_cast<U32>(U32{1} << bitboard_popcount(mask));
  }

  assert(next_table_index == PEXT_ROOK_TABLE_ENTRIES);

  for (Square sq = 0; sq < 64; ++sq) {
    const auto idx  = static_cast<std::size_t>(sq);
    const auto mask = bishop_relevant_occupancy_mask(sq);

    tables.bishop_masks[idx]   = mask;
    tables.bishop_offsets[idx] = next_table_index;

    for_each_occupancy_subset(mask, [&](Bitboard occupied) {
      const auto table_index =
        static_cast<std::size_t>(tables.bishop_offsets[idx] + pext_u64(occupied, mask));

      tables.attacks[table_index] = bishop_attacks_classic(sq, occupied);
    });

    next_table_index += static_cast<U32>(U32{1} << bitboard_popcount(mask));
  }

  assert(next_table_index == PEXT_ATTACK_TABLE_ENTRIES);

  tables.initialized = true;
}

[[nodiscard]] KAIROS_FORCE_INLINE bool pext_tables_initialized() noexcept
{
  return PEXT_SLIDER_TABLES.initialized;
}

[[nodiscard]] KAIROS_FORCE_INLINE Bitboard bishop_attacks_pext(
  Square sq, Bitboard occupied) noexcept
{
  assert(is_valid_square(sq));
  assert(PEXT_SLIDER_TABLES.initialized);

  const auto& tables = PEXT_SLIDER_TABLES;
  const auto  idx    = static_cast<std::size_t>(sq);
  const auto  key    = pext_u64(occupied, tables.bishop_masks[idx]);

  return tables.attacks[static_cast<std::size_t>(tables.bishop_offsets[idx] + key)];
}

[[nodiscard]] KAIROS_FORCE_INLINE Bitboard rook_attacks_pext(Square sq, Bitboard occupied) noexcept
{
  assert(is_valid_square(sq));
  assert(PEXT_SLIDER_TABLES.initialized);

  const auto& tables = PEXT_SLIDER_TABLES;
  const auto  idx    = static_cast<std::size_t>(sq);
  const auto  key    = pext_u64(occupied, tables.rook_masks[idx]);

  return tables.attacks[static_cast<std::size_t>(tables.rook_offsets[idx] + key)];
}

} // namespace kairos::engine
