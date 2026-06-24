add_library(kairos_engine STATIC
    attacks_base.h
    attacks_sliders.h
    attack_utils.h
    bitboard.h
    board.cpp
    board.h
    compiler.h
    game.h
    maybe.h
    move.h
    movegen.h
    movegen_extra.h
    notation.h
    notation.cpp
    perft.h
    perft_extra.h
    pins.h
    pins.cpp
    positions.h
    prelude.h
    process.h
    rays.h
    sliders_classic.h
    sliders_pext.h
    quad.h
    zobrist.h
)

add_library(kairos::engine ALIAS kairos_engine)

target_include_directories(kairos_engine
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${PROJECT_BINARY_DIR}/generated"
)

target_link_libraries(kairos_engine
    PUBLIC
        kairos::project_options
    PRIVATE
        kairos::project_warnings
)
