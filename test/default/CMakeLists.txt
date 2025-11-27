# CMakeLists.txt for error handling tests

# Add error handling test executable
add_executable(error_handling_test error_handling_test.c)

# Link with libsodium
target_link_libraries(error_handling_test sodium)

# Add test to CTest
add_test(NAME error_handling_test COMMAND error_handling_test)

# Set test properties
set_tests_properties(error_handling_test PROPERTIES
    PASS_REGULAR_EXPRESSION "All .* tests passed"
    FAIL_REGULAR_EXPRESSION "Failed|Error"
)

# Add fuzz test executable
add_executable(error_handling_fuzz_test error_handling_fuzz_test.c)

# Link with libsodium
target_link_libraries(error_handling_fuzz_test sodium)

# Add fuzz test to CTest
add_test(NAME error_handling_fuzz_test COMMAND error_handling_fuzz_test)

# Set fuzz test properties
set_tests_properties(error_handling_fuzz_test PROPERTIES
    PASS_REGULAR_EXPRESSION "Fuzz testing completed successfully"
    FAIL_REGULAR_EXPRESSION "Failed|Error"
    TIMEOUT 300  # 5 minute timeout for fuzz testing
)

# Include directories
target_include_directories(error_handling_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_include_directories(error_handling_fuzz_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

# Compilation options
if(CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX)
    target_compile_options(error_handling_test PRIVATE
        -Wall -Wextra -Wpedantic
    )
    target_compile_options(error_handling_fuzz_test PRIVATE
        -Wall -Wextra -Wpedantic
    )
elseif(MSVC)
    target_compile_options(error_handling_test PRIVATE
        /W4
    )
    target_compile_options(error_handling_fuzz_test PRIVATE
        /W4
    )
endif()
