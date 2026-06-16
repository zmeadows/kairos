#pragma once

#include "game.h"

#include <array>
#include <cassert>
#include <optional>
#include <string_view>

namespace kairos::engine {

// =============================================================================
// Square algebraic notation
// =============================================================================

inline constexpr std::array<std::array<char, 3>, 64> SQUARE_NAMES = [] {
  std::array<std::array<char, 3>, 64> names{};

  for (Square sq = 0; sq < 64; ++sq) {
    const I32 rank = sq >> 3;
    const I32 file = sq & 7;

    names[static_cast<std::size_t>(sq)] = {
      static_cast<char>('h' - file),
      static_cast<char>('1' + rank),
      '\0',
    };
  }

  return names;
}();

[[nodiscard]] constexpr KAIROS_FORCE_INLINE std::string_view square_to_algebraic(Square sq) noexcept
{
  assert(is_valid_square(sq));

  const auto& name = SQUARE_NAMES[static_cast<std::size_t>(sq)];
  return std::string_view{name.data(), 2};
}

[[nodiscard]] constexpr MaybeSquare square_from_algebraic(std::string_view alg) noexcept;

struct FenFields {
  std::array<std::string_view, 6> fields{};
  std::size_t                     count = 0;

  [[nodiscard]] constexpr std::string_view operator[](std::size_t idx) const noexcept
  {
    assert(idx < count);
    return fields[idx];
  }

  [[nodiscard]] constexpr bool has_fullmove_fields() const noexcept { return count == 6; }

  [[nodiscard]] constexpr bool valid_field_count() const noexcept
  {
    return count == 4 || count == 6;
  }
};

[[nodiscard]] constexpr FenFields split_fen_fields_strict(std::string_view fen) noexcept;

[[nodiscard]] constexpr std::optional<Game> game_from_fen(std::string_view fen) noexcept;

} // namespace kairos::engine
