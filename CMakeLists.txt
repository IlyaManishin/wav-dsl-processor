cmake_minimum_required(VERSION 3.20)
project(wav_dsl_processor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(sound_processor_core STATIC
    src/file_executor/file_executor.cpp
    src/interpreter/interpreter.cpp
    src/interpreter/tree_interpreter/tree_interpreter.cpp
    src/interpreter/tree_interpreter/rules.cpp
    src/interpreter/tree_interpreter/core/types.cpp
    src/interpreter/tree_interpreter/core/utils.cpp
    src/interpreter/tree_interpreter/base_calls/func_calls.cpp
    src/interpreter/tree_interpreter/base_calls/predicates.cpp
    src/libs/file_parser/parser.cpp
    src/libs/file_parser/parser_rules.cpp
    src/libs/file_parser/tokenizer/tokenizer_api.c
    src/libs/file_parser/tokenizer/tokenizer_objects/syntax_errors.c
    src/libs/file_parser/tokenizer/tokenizer_objects/token_buffer.c
    src/libs/file_parser/tokenizer/tokenizer_objects/tokenizer.c
    src/libs/wav/wav_file.cpp
    src/libs/wav/wav_reader.cpp
    src/libs/wav/internal/wav_utils.cpp
    src/libs/wav/internal/sample_reader.cpp
    src/libs/wav/internal/sound_effects/effects.cpp
)
target_include_directories(sound_processor_core PUBLIC include PRIVATE src src/libs)
target_compile_features(sound_processor_core PUBLIC cxx_std_20)
enable_project_warnings(sound_processor_core)

add_library(sound_processor_cli STATIC
    src/command_executor/executor.cpp
    src/command_executor/cmd_commands.cpp
    src/command_executor/commands_impl.cpp
    src/libs/cmd_parser/cmd_parser.cpp
)
target_include_directories(sound_processor_cli PRIVATE src/libs)
target_link_libraries(sound_processor_cli PUBLIC sound_processor_core)
enable_project_warnings(sound_processor_cli)

add_executable(sound_processor src/main.cpp)
target_link_libraries(sound_processor PRIVATE sound_processor_cli)
enable_project_warnings(sound_processor)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
