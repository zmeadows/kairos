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
    attacks_base_test.cpp
    bitboard_test.cpp
    board_test.cpp
    game_test.cpp
    main.cpp
    move_test.cpp
    notation_test.cpp
    prelude_test.cpp
    rays_test.cpp
    zobrist_test.cpp
)

target_link_libraries(kairos_tests
    PRIVATE
        kairos::engine
        kairos::project_options
        kairos::project_warnings
        doctest::doctest
)

add_test(NAME kairos_tests COMMAND kairos_tests)
