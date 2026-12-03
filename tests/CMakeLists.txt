find_package(GTest CONFIG QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    if(MSVC)
        set(gtest_force_shared_crt ON CACHE BOOL "Use the shared CRT for GoogleTest")
    endif()
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
        URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(sound_processor_tests
    cmd_parser_tests.cpp
    cmd_commands_tests.cpp
    wav_tests.cpp
    file_parser_tests.cpp
    wav_fixture.cpp
    dsl_tests.cpp
)
target_include_directories(sound_processor_tests PRIVATE ../src ../src/libs)
target_link_libraries(sound_processor_tests PRIVATE sound_processor_cli GTest::gtest_main)
enable_project_warnings(sound_processor_tests)

include(GoogleTest)
file(GLOB_RECURSE parser_fixtures RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests_data/file_parser/*")
foreach(fixture IN LISTS parser_fixtures)
    string(REPLACE "tests_data/" "fixtures/" destination "${fixture}")
    configure_file("${fixture}" "${destination}" COPYONLY)
endforeach()
gtest_discover_tests(sound_processor_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME CliIntegration
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI=$<TARGET_FILE:sound_processor>"
        "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli-integration"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_integration.cmake"
)
