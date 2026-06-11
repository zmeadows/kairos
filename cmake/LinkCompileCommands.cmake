if(NOT DEFINED SOURCE_FILE OR NOT DEFINED DESTINATION_FILE)
    message(FATAL_ERROR "SOURCE_FILE and DESTINATION_FILE are required")
endif()

if(EXISTS "${DESTINATION_FILE}" OR IS_SYMLINK "${DESTINATION_FILE}")
    file(REMOVE "${DESTINATION_FILE}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E create_symlink "${SOURCE_FILE}" "${DESTINATION_FILE}"
    RESULT_VARIABLE kairos_symlink_result
)

if(NOT kairos_symlink_result EQUAL 0)
    if(EXISTS "${SOURCE_FILE}")
        message(WARNING "Could not create symlink for compile_commands.json; copying instead")
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${SOURCE_FILE}" "${DESTINATION_FILE}"
            RESULT_VARIABLE kairos_copy_result
        )

        if(NOT kairos_copy_result EQUAL 0)
            message(WARNING "Could not copy compile_commands.json into source root")
        endif()
    else()
        message(WARNING "Could not create compile_commands.json symlink and source file does not exist yet")
    endif()
endif()
