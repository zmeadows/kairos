include(FetchContent)

set(DOCTEST_NO_INSTALL ON CACHE BOOL "Disable doctest install rules" FORCE)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(doctest)

include("${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake")

add_executable(kairos_tests
    attack_utils_test.cpp
    attacks_base_test.cpp
    attacks_sliders_test.cpp
    bitboard_test.cpp
    board_test.cpp
    game_test.cpp
    main.cpp
    maybe_test.cpp
    move_test.cpp
    movegen_test.cpp
    notation_test.cpp
    perft_test.cpp
    pins_test.cpp
    positions_test.cpp
    prelude_test.cpp
    process_test.cpp
    quad_test.cpp
    rays_test.cpp
    sliders_classic_test.cpp
    sliders_pext_test.cpp
    zobrist_test.cpp
)

target_link_libraries(kairos_tests
    PRIVATE
    kairos::engine
    kairos::project_options
    kairos::project_warnings
    doctest::doctest
)

doctest_discover_tests(kairos_tests
    PROPERTIES
    LABELS unit
)
