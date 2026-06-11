add_executable(kairos_cli
    main.cpp
)

target_link_libraries(kairos_cli
    PRIVATE
        kairos::engine
        kairos::project_options
        kairos::project_warnings
)
