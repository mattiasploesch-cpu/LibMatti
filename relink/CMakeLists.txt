# The relink CLI. The converter itself lives in libmatti; this project only
# contains the final command-line/TUI step.
add_executable(relink src/main.c)
target_include_directories(relink PRIVATE "${CMAKE_SOURCE_DIR}/library/src")
target_link_libraries(relink PRIVATE matti)
set_target_properties(relink PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# The real executable lives next to the other build products.  Keep the
# historical ./bin/relink entry point as a symlink so both spellings work.
if(UNIX)
    add_custom_command(TARGET relink POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/bin"
            COMMAND ${CMAKE_COMMAND} -E rm -f "${CMAKE_SOURCE_DIR}/bin/relink"
            COMMAND ${CMAKE_COMMAND} -E create_symlink
                    "$<TARGET_FILE:relink>" "${CMAKE_SOURCE_DIR}/bin/relink"
            VERBATIM)
else()
    add_custom_command(TARGET relink POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/bin"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "$<TARGET_FILE:relink>" "${CMAKE_SOURCE_DIR}/bin/relink"
            VERBATIM)
endif()
