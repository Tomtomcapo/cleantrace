if(NOT DEFINED APP_PATH)
    message(FATAL_ERROR "APP_PATH is required")
endif()

if(NOT DEFINED MODE)
    message(FATAL_ERROR "MODE is required")
endif()

set(COMMAND_ARGS "${APP_PATH}")
if(MODE STREQUAL "ok")
    list(APPEND COMMAND_ARGS "--ok")
elseif(MODE STREQUAL "segfault")
    list(APPEND COMMAND_ARGS "--segfault")
endif()

execute_process(
    COMMAND ${COMMAND_ARGS}
    RESULT_VARIABLE APP_RESULT
    OUTPUT_VARIABLE APP_STDOUT
    ERROR_VARIABLE APP_STDERR
)

set(COMBINED_OUTPUT "${APP_STDOUT}\n${APP_STDERR}")

if(MODE STREQUAL "ok")
    if(NOT APP_RESULT EQUAL 0)
        message(FATAL_ERROR "Expected zero exit code for ok mode, got ${APP_RESULT}. Output:\n${COMBINED_OUTPUT}")
    endif()

    if(NOT COMBINED_OUTPUT MATCHES "clean_trace example: success path")
        message(FATAL_ERROR "Missing success output in ok mode. Output:\n${COMBINED_OUTPUT}")
    endif()
elseif(MODE STREQUAL "exception")
    if(APP_RESULT EQUAL 0)
        message(FATAL_ERROR "Expected non-zero exit code for exception mode, got 0. Output:\n${COMBINED_OUTPUT}")
    endif()

    if(NOT COMBINED_OUTPUT MATCHES "Unhandled exception")
        message(FATAL_ERROR "Missing exception header. Output:\n${COMBINED_OUTPUT}")
    endif()

    if(NOT COMBINED_OUTPUT MATCHES "Unable to parse settings\\.json")
        message(FATAL_ERROR "Missing expected exception message. Output:\n${COMBINED_OUTPUT}")
    endif()
elseif(MODE STREQUAL "segfault")
    if(APP_RESULT EQUAL 0)
        message(FATAL_ERROR "Expected non-zero exit code for segfault mode, got 0. Output:\n${COMBINED_OUTPUT}")
    endif()

    if(NOT COMBINED_OUTPUT MATCHES "Fatal signal: SIGSEGV")
        message(FATAL_ERROR "Missing SIGSEGV header. Output:\n${COMBINED_OUTPUT}")
    endif()
else()
    message(FATAL_ERROR "Unknown MODE='${MODE}'")
endif()

if((MODE STREQUAL "exception" OR MODE STREQUAL "segfault") AND NOT COMBINED_OUTPUT MATCHES "Stack trace")
    message(FATAL_ERROR "Missing stack trace section. Output:\n${COMBINED_OUTPUT}")
endif()
