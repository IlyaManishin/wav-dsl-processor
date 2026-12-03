if(NOT DEFINED CLI OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "CLI and WORK_DIR are required")
endif()

file(MAKE_DIRECTORY "${WORK_DIR}")
file(WRITE "${WORK_DIR}/invalid.dsl" "value =\n")
file(WRITE "${WORK_DIR}/runtime.dsl" "value = print(\"empty\")\n")

function(run_cli expected pattern)
    execute_process(COMMAND "${CLI}" ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT status STREQUAL "${expected}" OR NOT "${output}${error}" MATCHES "${pattern}")
        message(FATAL_ERROR "Unexpected exit ${status} for ${ARGN}\n${output}${error}")
    endif()
endfunction()

run_cli(0 "Usage: sound_processor" --help)
run_cli(1 "Unknown command" invalid-command)
run_cli(1 "Cannot open file" info missing.wav)
run_cli(1 "Can't open file" config missing.dsl)
run_cli(1 "Cannot open log file" config invalid.dsl missing/log.txt)
run_cli(1 "Can't parse" config invalid.dsl)
run_cli(1 "Expression did not return a value" config runtime.dsl)
run_cli(0 "^$" create 123)
run_cli(0 "Channels: 2" info 123)
run_cli(1 "finite number" mix 123 nan 123 0 1)
