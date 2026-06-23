include(FetchContent)

set(DOCTEST_NO_INSTALL ON CACHE BOOL "Disable doctest install rules" FORCE)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(doctest)

add_executable(kairos_tests
    attacks_base.tests.cpp
    bitboard.tests.cpp
    board.tests.cpp
    game.tests.cpp
    main.cpp
    move.tests.cpp
    notation.tests.cpp
    prelude.tests.cpp
    rays.tests.cpp
    zobrist.tests.cpp
)

target_compile_definitions(kairos_tests
    PRIVATE
        DOCTEST_CONFIG_NO_SHORT_MACRO_NAMES
)

target_link_libraries(kairos_tests
    PRIVATE
        kairos::engine
        kairos::project_options
        kairos::project_warnings
        doctest::doctest
)

add_test(NAME kairos_tests COMMAND kairos_tests)
