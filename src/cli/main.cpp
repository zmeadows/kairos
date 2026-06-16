// #include "bitboard.h"
#include "positions.h"
#include "prelude.h"

#include <iostream>

int main()
{
  std::cout << kairos::engine::engine_name() << ' ' << kairos::engine::version_string() << '\n';

  std::cout << kairos::engine::STARTING_POSITION.fullmoves << '\n';

  return 0;
}
