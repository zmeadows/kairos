#include "prelude.h"

#include <iostream>

int main()
{
    std::cout << kairos::engine::engine_name()
              << ' '
              << kairos::engine::version_string()
              << '\n';

    return 0;
}
