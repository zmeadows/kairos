#pragma once

#include "kairos_version.h"

// #include "compiler.h"

#include <cstdint>
#include <string_view>

namespace kairos::engine {

using I32 = std::uint32_t;

[[nodiscard]] constexpr I32 version_major() noexcept {
  return KAIROS_VERSION_MAJOR;
}

[[nodiscard]] constexpr I32 version_minor() noexcept {
  return KAIROS_VERSION_MINOR;
}

[[nodiscard]] constexpr I32 version_patch() noexcept {
  return KAIROS_VERSION_PATCH;
}

[[nodiscard]] constexpr std::string_view version_string() noexcept {
  return KAIROS_VERSION_STRING;
}

[[nodiscard]] constexpr std::string_view engine_name() noexcept {
  return "Kairos";
}

} // namespace kairos::engine
