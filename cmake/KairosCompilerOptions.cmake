include_guard(GLOBAL)

function(kairos_configure_tooling)
    if(KAIROS_ENABLE_CLANG_TIDY)
        find_program(KAIROS_CLANG_TIDY_EXE NAMES clang-tidy)
        if(KAIROS_CLANG_TIDY_EXE)
            set(CMAKE_CXX_CLANG_TIDY "${KAIROS_CLANG_TIDY_EXE}" PARENT_SCOPE)
        else()
            message(WARNING "KAIROS_ENABLE_CLANG_TIDY is ON, but clang-tidy was not found")
        endif()
    endif()
endfunction()

function(kairos_configure_interprocedural_optimization)
    if(NOT KAIROS_ENABLE_LTO)
        return()
    endif()

    # Clang ThinLTO is applied explicitly in kairos::project_options so that the
    # release profile is predictable. Other compiler/config combinations use
    # CMake's portable IPO support check.
    if(KAIROS_ENABLE_THIN_LTO AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(STATUS "Kairos: using explicit Clang ThinLTO flags for Release")
        return()
    endif()

    include(CheckIPOSupported)
    check_ipo_supported(RESULT kairos_ipo_supported OUTPUT kairos_ipo_error LANGUAGES CXX)

    if(kairos_ipo_supported)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE PARENT_SCOPE)
    else()
        message(WARNING "IPO/LTO requested but not supported: ${kairos_ipo_error}")
    endif()
endfunction()

function(kairos_create_project_options)
    add_library(kairos_project_options INTERFACE)
    add_library(kairos::project_options ALIAS kairos_project_options)

    target_compile_features(kairos_project_options INTERFACE cxx_std_23)

    target_compile_definitions(kairos_project_options INTERFACE
        $<$<CONFIG:Release>:NDEBUG>
        $<$<CONFIG:Release>:DOCTEST_CONFIG_DISABLE>
    )

    if(MSVC)
        target_compile_options(kairos_project_options INTERFACE
            $<$<CONFIG:Release>:/O2>
        )
    else()
        target_compile_options(kairos_project_options INTERFACE
            -mbmi2 -mavx2
            $<$<CONFIG:Release>:-O3>
            $<$<AND:$<BOOL:${KAIROS_ENABLE_NATIVE_ARCH}>,$<CONFIG:Release>>:-march=native>
        )
    endif()

    if(KAIROS_ENABLE_LTO AND KAIROS_ENABLE_THIN_LTO AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(kairos_project_options INTERFACE
            $<$<CONFIG:Release>:-flto=thin>
        )
        target_link_options(kairos_project_options INTERFACE
            $<$<CONFIG:Release>:-flto=thin>
        )
    endif()

    if(KAIROS_USE_LLD AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        find_program(KAIROS_LLD_EXE NAMES ld.lld-23 ld.lld lld)

        if(KAIROS_LLD_EXE)
            message(STATUS "Kairos: using LLD linker: ${KAIROS_LLD_EXE}")

            target_link_options(kairos_project_options INTERFACE
                $<$<CONFIG:Release>:-fuse-ld=lld>
            )
        else()
            message(STATUS "Kairos: KAIROS_USE_LLD is ON, but ld.lld-23/ld.lld/lld was not found; using the compiler default linker")
        endif()
    endif()

    if(KAIROS_DISABLE_EXCEPTIONS)
        if(MSVC)
            target_compile_options(kairos_project_options INTERFACE /EHs-c-)
            target_compile_definitions(kairos_project_options INTERFACE _HAS_EXCEPTIONS=0)
        else()
            target_compile_options(kairos_project_options INTERFACE -fno-exceptions)
        endif()
    endif()

    if(KAIROS_DISABLE_RTTI)
        if(MSVC)
            target_compile_options(kairos_project_options INTERFACE /GR-)
        else()
            target_compile_options(kairos_project_options INTERFACE -fno-rtti)
        endif()
    endif()

    if(KAIROS_ENABLE_ASAN OR KAIROS_ENABLE_UBSAN)
        if(MSVC)
            message(WARNING "Sanitizer presets are currently configured for Clang/GCC-style compilers")
        else()
            target_compile_options(kairos_project_options INTERFACE -fno-omit-frame-pointer)

            if(KAIROS_ENABLE_ASAN)
                target_compile_options(kairos_project_options INTERFACE -fsanitize=address)
                target_link_options(kairos_project_options INTERFACE -fsanitize=address)
            endif()

            if(KAIROS_ENABLE_UBSAN)
                target_compile_options(kairos_project_options INTERFACE -fsanitize=undefined)
                target_link_options(kairos_project_options INTERFACE -fsanitize=undefined)
            endif()
        endif()
    endif()

    add_library(kairos_project_warnings INTERFACE)
    add_library(kairos::project_warnings ALIAS kairos_project_warnings)

    if(MSVC)
        target_compile_options(kairos_project_warnings INTERFACE
            /W4
            /permissive-
            $<$<CONFIG:Debug>:/WX>
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(kairos_project_warnings INTERFACE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wcast-align
            -Wunused
            -Woverloaded-virtual
            -Wnull-dereference
            -Wdouble-promotion
            -Wformat=2
            -Wimplicit-fallthrough
            $<$<CONFIG:Debug>:-Werror>
        )
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(kairos_project_warnings INTERFACE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wcast-align
            -Wunused
            -Woverloaded-virtual
            -Wnull-dereference
            -Wdouble-promotion
            -Wformat=2
            -Wimplicit-fallthrough
            $<$<CONFIG:Debug>:-Werror>
        )
    endif()
endfunction()

function(kairos_link_compile_commands)
    if(NOT CMAKE_EXPORT_COMPILE_COMMANDS)
        return()
    endif()

    if(CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
        add_custom_target(kairos_link_compile_commands ALL
            COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE_FILE=${CMAKE_BINARY_DIR}/compile_commands.json"
            "-DDESTINATION_FILE=${PROJECT_SOURCE_DIR}/compile_commands.json"
            -P "${PROJECT_SOURCE_DIR}/cmake/LinkCompileCommands.cmake"
            COMMENT "Linking compile_commands.json into the source root"
            VERBATIM
        )
    endif()
endfunction()
