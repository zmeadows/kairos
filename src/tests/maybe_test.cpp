#include "maybe.h"

#include <doctest/doctest.h>

#include <type_traits>
#include <utility>

namespace kairos::engine {

namespace {

using TestMaybe = Maybe<int, -1>;
using FlagMaybe = Maybe<unsigned char, 0xFF>;

enum class Tiny : unsigned char { None = 0, One = 1, Two = 2 };
using EnumMaybe = Maybe<Tiny, Tiny::None>;

static_assert(MaybeValue<int>);
static_assert(MaybeValue<unsigned char>);
static_assert(MaybeValue<Tiny>);
static_assert(!MaybeValue<int&>);

static_assert(std::is_trivially_copyable_v<TestMaybe>);
static_assert(std::is_nothrow_default_constructible_v<TestMaybe>);
static_assert(std::is_nothrow_copy_constructible_v<TestMaybe>);
static_assert(std::is_nothrow_move_constructible_v<TestMaybe>);
static_assert(std::is_nothrow_copy_assignable_v<TestMaybe>);
static_assert(std::is_nothrow_move_assignable_v<TestMaybe>);
static_assert(std::is_nothrow_destructible_v<TestMaybe>);
static_assert(std::is_same_v<TestMaybe::value_type, int>);

constexpr bool default_constructed_is_empty() noexcept
{
  constexpr TestMaybe maybe{};

  static_assert(!maybe.has_value());
  static_assert(!static_cast<bool>(maybe));
  static_assert(maybe.raw() == -1);
  static_assert(maybe.value_or(42) == 42);

  return true;
}

constexpr bool constructed_value_is_present() noexcept
{
  constexpr TestMaybe maybe{7};

  static_assert(maybe.has_value());
  static_assert(static_cast<bool>(maybe));
  static_assert(maybe.raw() == 7);
  static_assert(maybe.value() == 7);
  static_assert(*maybe == 7);
  static_assert(maybe.value_or(42) == 7);

  return true;
}

constexpr bool mutation_works_in_constant_evaluation() noexcept
{
  TestMaybe maybe{};

  if (maybe.has_value()) {
    return false;
  }

  maybe = 12;

  if (!maybe.has_value() || *maybe != 12 || maybe.value_or(99) != 12) {
    return false;
  }

  maybe.clear();

  if (maybe.has_value() || maybe.raw() != -1 || maybe.value_or(99) != 99) {
    return false;
  }

  maybe = -2;

  return maybe.has_value() && maybe.value() == -2 && maybe.raw() == -2;
}

constexpr bool equality_works_in_constant_evaluation() noexcept
{
  constexpr TestMaybe empty_a{};
  constexpr TestMaybe empty_b{};
  constexpr TestMaybe seven_a{7};
  constexpr TestMaybe seven_b{7};
  constexpr TestMaybe eight{8};

  static_assert(empty_a == empty_b);
  static_assert(seven_a == seven_b);
  static_assert(empty_a != seven_a);
  static_assert(seven_a != eight);

  return true;
}

static_assert(default_constructed_is_empty());
static_assert(constructed_value_is_present());
static_assert(mutation_works_in_constant_evaluation());
static_assert(equality_works_in_constant_evaluation());

} // namespace

TEST_CASE("Maybe default-constructs to empty sentinel state")
{
  const TestMaybe maybe{};

  CHECK_FALSE(maybe.has_value());
  CHECK_FALSE(static_cast<bool>(maybe));
  CHECK(maybe.raw() == -1);
  CHECK(maybe.value_or(42) == 42);
}

TEST_CASE("Maybe constructed from non-sentinel value is present")
{
  const TestMaybe maybe{7};

  CHECK(maybe.has_value());
  CHECK(static_cast<bool>(maybe));
  CHECK(maybe.raw() == 7);
  CHECK(maybe.value() == 7);
  CHECK(*maybe == 7);
  CHECK(maybe.value_or(42) == 7);
}

TEST_CASE("Maybe assignment stores non-sentinel value")
{
  TestMaybe maybe{};

  maybe = 12;

  CHECK(maybe.has_value());
  CHECK(static_cast<bool>(maybe));
  CHECK(maybe.raw() == 12);
  CHECK(maybe.value() == 12);
  CHECK(*maybe == 12);
  CHECK(maybe.value_or(42) == 12);
}

TEST_CASE("Maybe clear restores empty sentinel state")
{
  TestMaybe maybe{12};

  maybe.clear();

  CHECK_FALSE(maybe.has_value());
  CHECK_FALSE(static_cast<bool>(maybe));
  CHECK(maybe.raw() == -1);
  CHECK(maybe.value_or(42) == 42);
}

TEST_CASE("Maybe supports copy and move with value semantics")
{
  const TestMaybe original{21};
  TestMaybe       copied{original};
  TestMaybe       copy_assigned{};

  copy_assigned = copied;

  CHECK(copied == original);
  CHECK(copy_assigned == original);

  TestMaybe moved{std::move(copied)}; // NOLINT
  TestMaybe move_assigned{};

  move_assigned = std::move(moved); // NOLINT

  CHECK(move_assigned == original);
}

TEST_CASE("Maybe equality compares the underlying state")
{
  const TestMaybe empty_a{};
  const TestMaybe empty_b{};
  const TestMaybe seven_a{7};
  const TestMaybe seven_b{7};
  const TestMaybe eight{8};

  CHECK(empty_a == empty_b);
  CHECK(seven_a == seven_b);

  CHECK(empty_a != seven_a);
  CHECK(seven_a != eight);
}

TEST_CASE("Maybe raw exposes sentinel for empty values")
{
  TestMaybe maybe{};

  CHECK(maybe.raw() == -1);

  maybe = 0;
  CHECK(maybe.raw() == 0);

  maybe.clear();
  CHECK(maybe.raw() == -1);
}

TEST_CASE("Maybe works with unsigned sentinel values")
{
  FlagMaybe maybe{};

  CHECK_FALSE(maybe.has_value());
  CHECK(maybe.raw() == static_cast<unsigned char>(0xFF));
  CHECK(maybe.value_or(3) == 3);

  maybe = static_cast<unsigned char>(0);

  CHECK(maybe.has_value());
  CHECK(maybe.value() == 0);
  CHECK(maybe.value_or(3) == 0);

  maybe.clear();

  CHECK_FALSE(maybe.has_value());
  CHECK(maybe.raw() == static_cast<unsigned char>(0xFF));
}

TEST_CASE("Maybe works with enum class values")
{
  EnumMaybe maybe{};

  CHECK_FALSE(maybe.has_value());
  CHECK(maybe.raw() == Tiny::None);
  CHECK(maybe.value_or(Tiny::Two) == Tiny::Two);

  maybe = Tiny::One;

  CHECK(maybe.has_value());
  CHECK(maybe.value() == Tiny::One);
  CHECK(*maybe == Tiny::One);
  CHECK(maybe.value_or(Tiny::Two) == Tiny::One);

  maybe.clear();

  CHECK_FALSE(maybe.has_value());
  CHECK(maybe.raw() == Tiny::None);
}

} // namespace kairos::engine
