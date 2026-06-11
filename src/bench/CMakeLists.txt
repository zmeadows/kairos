add_executable(kairos_bench
    main.cpp
)

target_link_libraries(kairos_bench
    PRIVATE
        kairos::engine
        kairos::project_options
        kairos::project_warnings
)
