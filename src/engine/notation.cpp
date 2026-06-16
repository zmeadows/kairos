#include "notation.h"

namespace kairos::engine {

[[nodiscard]] constexpr FenFields split_fen_fields_strict(std::string_view fen) noexcept
{
  FenFields result{};

  if (fen.empty()) {
    return result;
  }

  while (true) {
    const std::size_t pos = fen.find(' ');

    const std::string_view field = pos == std::string_view::npos ? fen : fen.substr(0, pos);

    if (field.empty()) {
      result.count = result.fields.size() + 1;
      return result;
    }

    if (result.count >= result.fields.size()) {
      result.count = result.fields.size() + 1;
      return result;
    }

    result.fields[result.count] = field;
    ++result.count;

    if (pos == std::string_view::npos) {
      break;
    }

    fen.remove_prefix(pos + 1);
  }

  return result;
}

} // namespace kairos::engine
