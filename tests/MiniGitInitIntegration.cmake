if(NOT DEFINED MINIGIT_EXECUTABLE OR NOT DEFINED TEST_DIR)
    message(FATAL_ERROR "MINIGIT_EXECUTABLE and TEST_DIR are required")
endif()

# Use a dedicated folder in the build directory.
file(REMOVE_RECURSE "${TEST_DIR}")
file(MAKE_DIRECTORY "${TEST_DIR}")

# Run init in the empty test folder.
execute_process(
    COMMAND "${MINIGIT_EXECUTABLE}" init
    WORKING_DIRECTORY "${TEST_DIR}"
    RESULT_VARIABLE first_result
    OUTPUT_VARIABLE first_output
    ERROR_VARIABLE first_error
)

if(NOT first_result STREQUAL "0")
    file(REMOVE_RECURSE "${TEST_DIR}")
    message(FATAL_ERROR
        "First init should exit 0; got ${first_result}\n${first_error}"
    )
endif()

# Check the layout required by the current repository implementation.
set(metadata "${TEST_DIR}/.minigit")

if(NOT IS_DIRECTORY "${metadata}"
   OR NOT EXISTS "${metadata}/HEAD"
   OR NOT EXISTS "${metadata}/index.txt"
   OR NOT IS_DIRECTORY "${metadata}/stage"
   OR NOT IS_DIRECTORY "${metadata}/commits")
    file(REMOVE_RECURSE "${TEST_DIR}")
    message(FATAL_ERROR "First init did not create a valid repository layout")
endif()

# Running init again should return 1 and write an error to stderr.
execute_process(
    COMMAND "${MINIGIT_EXECUTABLE}" init
    WORKING_DIRECTORY "${TEST_DIR}"
    RESULT_VARIABLE second_result
    OUTPUT_VARIABLE second_output
    ERROR_VARIABLE second_error
)

if(NOT second_result STREQUAL "1")
    file(REMOVE_RECURSE "${TEST_DIR}")
    message(FATAL_ERROR "Second init should exit 1; got ${second_result}")
endif()

if(second_error STREQUAL "")
    file(REMOVE_RECURSE "${TEST_DIR}")
    message(FATAL_ERROR "Second init should write an error to stderr")
endif()

file(REMOVE_RECURSE "${TEST_DIR}")
message(STATUS "MiniGit init integration test passed")