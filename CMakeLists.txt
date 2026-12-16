cmake_minimum_required(VERSION 3.20)
project(MiniGitWeek1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(minigit_paths 
src/PathLab.cpp 
src/writingTextFile.cpp 
src/readingTextFile.cpp 
src/RepositoryPaths.cpp
src/SafeRelativeFile.cpp
src/FileSystem.cpp
src/CommandLineApp.cpp
src/MiniGitRepository.cpp
src/IndexTable.cpp
)

add_executable(minigit src/Main.cpp)
target_link_libraries(minigit PRIVATE minigit_paths)

target_include_directories(minigit_paths PUBLIC include)

include(CTest)
if(BUILD_TESTING)
    add_executable(path_lab_tests tests/PathLabTests.cpp)
    target_link_libraries(path_lab_tests PRIVATE minigit_paths)
    add_test(NAME path_lab_tests COMMAND path_lab_tests)

    add_executable(writing_text_file_test tests/writingTextFileTest.cpp)
    target_link_libraries(writing_text_file_test PRIVATE minigit_paths)
    add_test(NAME writing_text_file_test COMMAND writing_text_file_test)

    add_executable(reading_text_file_test tests/readingTextFileTest.cpp)
    target_link_libraries(reading_text_file_test PRIVATE minigit_paths)
    add_test(NAME reading_text_file_test COMMAND reading_text_file_test)

    add_executable(repository_paths_tests tests/RepositoryPathsTests.cpp)
    target_link_libraries(repository_paths_tests PRIVATE minigit_paths)
    add_test(NAME repository_paths_tests COMMAND repository_paths_tests)

    add_executable(safe_relative_file_tests tests/SafeRelativeFileTests.cpp)
    target_link_libraries(safe_relative_file_tests PRIVATE minigit_paths)
    add_test(NAME safe_relative_file_tests COMMAND safe_relative_file_tests)

    add_executable(file_system_tests tests/FileSystemTests.cpp)
    target_link_libraries(file_system_tests PRIVATE minigit_paths)
    add_test(NAME file_system_tests COMMAND file_system_tests)

    add_executable(MiniGitRepo-CommandLine_tests tests/MiniGitRepository-CommandLineApp-Tests.cpp)
    target_link_libraries(MiniGitRepo-CommandLine_tests PRIVATE minigit_paths)
    add_test(NAME MiniGitRepo-CommandLine_tests COMMAND MiniGitRepo-CommandLine_tests)

    add_executable(repository_validation_tests tests/RepositoryValidationTests.cpp)
    target_link_libraries(repository_validation_tests PRIVATE minigit_paths)
    add_test(NAME repository_validation_tests COMMAND repository_validation_tests)

    add_executable(initialize_tests tests/InitializeTests.cpp)
    target_link_libraries(initialize_tests PRIVATE minigit_paths)
    add_test(NAME initialize_tests COMMAND initialize_tests)

    add_test(NAME minigit_unknown_command COMMAND minigit frobnicate)
    set_tests_properties(minigit_unknown_command PROPERTIES WILL_FAIL TRUE)

    # Pass the compilied minigit executable path to the test
    add_test(NAME minigit_init_integration_tests COMMAND ${CMAKE_COMMAND} "-DMINIGIT_EXECUTABLE=$<TARGET_FILE:minigit>" "-DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/minigit-init-integration" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/MiniGitInitIntegration.cmake")

    add_executable(index_table_tests tests/IndexTableTests.cpp)
    target_link_libraries(index_table_tests PRIVATE minigit_paths)
    add_test(NAME index_table_tests COMMAND index_table_tests)
    add_executable(add_file_tests tests/AddFileTests.cpp)
    target_link_libraries(add_file_tests PRIVATE minigit_paths)
    add_test(NAME add_file_tests COMMAND add_file_tests)

    add_test(NAME minigit_add_integration_tests COMMAND ${CMAKE_COMMAND} "-DMINIGIT_EXECUTABLE=$<TARGET_FILE:minigit>" "-DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/minigit-add-integration" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/MiniGitAddIntegration.cmake")    
    add_executable(commit_metadata_tests tests/CommitMetadataTests.cpp)
    target_link_libraries(commit_metadata_tests PRIVATE minigit_paths)
    add_test(NAME commit_metadata_tests COMMAND commit_metadata_tests)

    add_executable(log_tests tests/LogTests.cpp)
    target_link_libraries(log_tests PRIVATE minigit_paths)
    add_test(NAME log_tests COMMAND log_tests)

    add_executable(commit_tests tests/CommitTests.cpp)
    target_link_libraries(commit_tests PRIVATE minigit_paths)
    add_test(NAME commit_tests COMMAND commit_tests)

    add_test(NAME minigit_commit_log_integration_tests COMMAND ${CMAKE_COMMAND} "-DMINIGIT_EXECUTABLE=$<TARGET_FILE:minigit>" "-DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/minigit-commit-log-integration" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/MiniGitCommitLogIntegration.cmake")
    endif()
