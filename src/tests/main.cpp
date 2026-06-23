#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include "sliders_pext.h"

int main(int argc, char** argv)
{
  kairos::engine::init_pext_tables();

  if (!kairos::engine::pext_tables_initialized()) {
    return 1;
  }

  doctest::Context context;

  context.applyCommandLine(argc, argv);

  const int result = context.run();

  if (context.shouldExit()) {
    return result;
  }

  return result;
}
