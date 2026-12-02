# MattiRust.cmake - Custom CMake function for Rust static library

function(matti_add_rust_staticlib TARGET_NAME)
    set(options)
    set(oneValueArgs MANIFEST LIB_NAME TARGET_DIR)
    set(multiValueArgs)

    cmake_parse_arguments("MATTIRUST" "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    # Set default values
    if(NOT MATTIRUST_MANIFEST)
        set(MATTIRUST_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/src/libmatti/rs/Cargo.toml")
    endif()

    if(NOT MATTIRUST_LIB_NAME)
        set(MATTIRUST_LIB_NAME "matti_rs")
    endif()

    if(NOT MATTIRUST_TARGET_DIR)
        set(MATTIRUST_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/cargo")
    endif()

    # Create a custom target for Rust
    add_custom_target("${TARGET_NAME}"
        COMMAND ${CMAKE_COMMAND} -E env RUSTFLAGS="-C link-arg=-fuse-ld=lld" cargo build --release --manifest-path ${MATTIRUST_MANIFEST} --target-dir ${MATTIRUST_TARGET_DIR}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Building Rust static library ${MATTIRUST_LIB_NAME}"
    )

    # Add the generated Rust library to the target
    add_library("${TARGET_NAME}" STATIC IMPORTED)
    set_target_properties("${TARGET_NAME}" PROPERTIES
        IMPORTED_LOCATION "${MATTIRUST_TARGET_DIR}/release/lib${MATTIRUST_LIB_NAME}.a"
    )

    # Add dependency on the custom target
    add_dependencies("${TARGET_NAME}" "${TARGET_NAME}-build")
    add_custom_target("${TARGET_NAME}-build" DEPENDS "${TARGET_NAME}")
endfunction()