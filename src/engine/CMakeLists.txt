add_library(kairos_engine STATIC
    prelude.cpp
    prelude.h
    compiler.h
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
