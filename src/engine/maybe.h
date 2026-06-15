#pragma once

#include <cassert>
#include <concepts>
#include <type_traits>
#include <utility>

namespace kairos {

template <typename T>
concept MaybeValue = std::equality_comparable<T> && std::is_trivially_copyable_v<T>;

template <MaybeValue T, T SENTINEL>
class Maybe {
public:
  using value_type = T;

  constexpr Maybe() noexcept = default;

  constexpr explicit Maybe(T value) noexcept : m_data(value) { assert(value != SENTINEL); }

  constexpr Maybe(const Maybe&) noexcept = default;
  constexpr Maybe(Maybe&&) noexcept      = default;
  constexpr ~Maybe() noexcept            = default;

  constexpr Maybe& operator=(const Maybe&) noexcept = default;
  constexpr Maybe& operator=(Maybe&&) noexcept      = default;

  constexpr Maybe& operator=(const T& val) noexcept
  {
    assert(val != SENTINEL);
    m_data = val;
    return *this;
  }

  [[nodiscard]] constexpr bool has_value() const noexcept { return m_data != SENTINEL; }

  [[nodiscard]] constexpr explicit operator bool() const noexcept { return has_value(); }

  constexpr void clear() noexcept { m_data = SENTINEL; }

  [[nodiscard]] constexpr T value() const noexcept
  {
    assert(has_value());
    return m_data;
  }

  [[nodiscard]] constexpr T operator*() const noexcept { return value(); }

  [[nodiscard]] constexpr T raw() const noexcept { return m_data; }

  [[nodiscard]] constexpr T value_or(T fallback) const noexcept
  {
    return has_value() ? m_data : fallback;
  }

  [[nodiscard]] friend constexpr bool operator==(Maybe lhs, Maybe rhs) noexcept = default;

private:
  T m_data = SENTINEL;
};

} // namespace kairos
