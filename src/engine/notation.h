#pragma once

#include <array>
#include <cassert>
#include <string_view>

namespace kairos::engine {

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

} // namespace kairos::engine
