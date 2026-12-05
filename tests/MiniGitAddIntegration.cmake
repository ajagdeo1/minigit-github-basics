if(NOT DEFINED MINIGIT_EXECUTABLE OR NOT DEFINED TEST_DIR)
    message(FATAL_ERROR "MINIGIT_EXECUTABLE and TEST_DIR are required")
endif()

# TEST_DIR must be a dedicated test directory inside the build directory.
file(REMOVE_RECURSE "${TEST_DIR}")
file(MAKE_DIRECTORY "${TEST_DIR}/project/subfolder")
file(MAKE_DIRECTORY "${TEST_DIR}/outside")

set(project "${TEST_DIR}/project")
set(metadata "${project}/.minigit")

function(run_minigit working_dir result_var error_var)
    execute_process(
        COMMAND "${MINIGIT_EXECUTABLE}" ${ARGN} # ARGN contains args after all three parameters: working_dir, result_var, error_var
        WORKING_DIRECTORY "${working_dir}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
    )

    set(${result_var} "${result}" PARENT_SCOPE)
    set(${error_var} "${error}" PARENT_SCOPE)
endfunction()

function(expect_success working_dir)
    run_minigit("${working_dir}" result error ${ARGN})

    if(NOT result STREQUAL "0")
        message(FATAL_ERROR
            "Command '${ARGN}' failed with exit ${result}: ${error}")
    endif()
endfunction()

# Record every metadata path and file hash to detect changes after an error.
function(snapshot_metadata result_var)
    file(GLOB_RECURSE entries
        LIST_DIRECTORIES true
        RELATIVE "${metadata}"
        "${metadata}/*"
    )
    list(SORT entries)

    set(snapshot "")
    foreach(entry IN LISTS entries)
        if(IS_DIRECTORY "${metadata}/${entry}")
            string(APPEND snapshot "D:${entry}\n")
        else()
            file(SHA256 "${metadata}/${entry}" hash)
            string(APPEND snapshot "F:${entry}:${hash}\n")
        endif()
    endforeach()

    set(${result_var} "${snapshot}" PARENT_SCOPE)
endfunction()

function(expect_error working_dir)
    snapshot_metadata(before)
    run_minigit("${working_dir}" result error ${ARGN})
    snapshot_metadata(after)

    if(NOT result STREQUAL "1")
        message(FATAL_ERROR
            "Command '${ARGN}' should exit 1; got '${result}'")
    endif()

    if(NOT error MATCHES "Error:")
        message(FATAL_ERROR
            "Command '${ARGN}' should print Error:; got '${error}'")
    endif()

    if(NOT before STREQUAL after)
        message(FATAL_ERROR
            "Command '${ARGN}' changed .minigit on error")
    endif()
endfunction()

function(check_index expected_path expected_count)
    file(STRINGS "${metadata}/index.txt" lines)
    set(count 0)

    foreach(line IN LISTS lines)
        if(line STREQUAL "${expected_path}")
            math(EXPR count "${count} + 1")
        endif()
    endforeach()

    if(NOT count EQUAL expected_count)
        message(FATAL_ERROR
            "Expected ${expected_count} index entries for "
            "'${expected_path}', got ${count}")
    endif()
endfunction()

function(check_staged relative_path expected_contents)
    set(staged "${metadata}/stage/${relative_path}")

    if(NOT EXISTS "${staged}")
        message(FATAL_ERROR "Missing staged file: ${relative_path}")
    endif()

    file(READ "${staged}" actual_contents)
    if(NOT actual_contents STREQUAL expected_contents)
        message(FATAL_ERROR
            "Incorrect staged contents for ${relative_path}")
    endif()
endfunction()

expect_success("${project}" init)

# Adding a new file stages it and adds it to the index.
file(WRITE "${project}/notes.txt" "first version\n")
expect_success("${project}" add notes.txt)
check_staged("notes.txt" "first version\n")
check_index("notes.txt" 1)

# Adding the same file again does not duplicate its index entry.
expect_success("${project}" add notes.txt)
check_staged("notes.txt" "first version\n")
check_index("notes.txt" 1)

# Adding a changed file replaces the staged copy.
file(WRITE "${project}/notes.txt" "updated version\n")
expect_success("${project}" add notes.txt)
check_staged("notes.txt" "updated version\n")
check_index("notes.txt" 1)

# A nested file keeps its relative path and uses / in the index.
file(WRITE "${project}/subfolder/nested.txt" "nested content\n")
expect_success("${project}" add "subfolder/nested.txt")
check_staged("subfolder/nested.txt" "nested content\n")
check_index("subfolder/nested.txt" 1)

# Every error must leave the initialized repository unchanged.
file(WRITE "${TEST_DIR}/outside/outside.txt" "outside\n")
expect_error("${TEST_DIR}/outside" add outside.txt)
expect_error("${project}" add)
expect_error("${project}" add missing.txt)
expect_error("${project}" add subfolder)
expect_error("${project}" add "../outside/outside.txt")
expect_error("${project}" add ".minigit/index.txt")

file(REMOVE_RECURSE "${TEST_DIR}")
message(STATUS "MiniGit add integration test passed")