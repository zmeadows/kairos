#include "prelude.h"

#include <doctest/doctest.h>

DOCTEST_TEST_CASE("prelude exposes project metadata") {
  DOCTEST_CHECK(kairos::engine::engine_name() == "Kairos");
  DOCTEST_CHECK(kairos::engine::version_major() == 0U);
  DOCTEST_CHECK(kairos::engine::version_minor() == 1U);
  DOCTEST_CHECK(kairos::engine::version_patch() == 0U);
  DOCTEST_CHECK(kairos::engine::version_string() == "0.1.0");
}
