cmake_minimum_required(VERSION 3.20)

project(
    clean_trace
    VERSION 0.1.0
    DESCRIPTION "Header-only C++23 stacktrace utilities"
    LANGUAGES CXX
)

option(CLEAN_TRACE_BUILD_EXAMPLES "Build example applications" ON)
option(CLEAN_TRACE_BUILD_TESTS "Build unit and integration tests" ON)
option(CLEAN_TRACE_BUILD_BENCHMARKS "Build benchmark executable" ON)

add_library(clean_trace INTERFACE)
add_library(clean_trace::clean_trace ALIAS clean_trace)

target_compile_features(clean_trace INTERFACE cxx_std_23)
target_include_directories(
    clean_trace
    INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:src>
)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    if(WIN32)
        find_library(CLEAN_TRACE_STDCXXEXP_LIBRARY NAMES stdc++exp)
        if(CLEAN_TRACE_STDCXXEXP_LIBRARY)
            target_link_libraries(clean_trace INTERFACE ${CLEAN_TRACE_STDCXXEXP_LIBRARY})
        endif()
    else()
        target_link_libraries(clean_trace INTERFACE stdc++exp)
    endif()
endif()

function(clean_trace_enable_symbolized_output target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /Zi)
        return()
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target_name} PRIVATE -g -O0 -fno-omit-frame-pointer)
    endif()

    if(APPLE)
        target_link_options(${target_name} PRIVATE -Wl,-export_dynamic)
    elseif(UNIX)
        target_link_options(${target_name} PRIVATE -rdynamic)
    endif()
endfunction()

if(CLEAN_TRACE_BUILD_EXAMPLES)
    add_executable(example
        examples/small_example.cpp
    )
    target_link_libraries(example PRIVATE clean_trace::clean_trace)
    clean_trace_enable_symbolized_output(example)
endif()

if(CLEAN_TRACE_BUILD_TESTS)
    include(CTest)
    enable_testing()

    add_executable(clean_trace_unit_tests
        tests/unit_tests.cpp
    )
    target_link_libraries(clean_trace_unit_tests PRIVATE clean_trace::clean_trace)
    clean_trace_enable_symbolized_output(clean_trace_unit_tests)

    add_test(NAME unit.clean_trace COMMAND clean_trace_unit_tests)

    if(TARGET example)
        add_test(
            NAME integration.ok
            COMMAND
                ${CMAKE_COMMAND}
                -DAPP_PATH=$<TARGET_FILE:example>
                -DMODE=ok
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_integration.cmake
        )

        add_test(
            NAME integration.exception
            COMMAND
                ${CMAKE_COMMAND}
                -DAPP_PATH=$<TARGET_FILE:example>
                -DMODE=exception
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_integration.cmake
        )

        if(UNIX OR APPLE)
            add_test(
                NAME integration.segfault
                COMMAND
                    ${CMAKE_COMMAND}
                    -DAPP_PATH=$<TARGET_FILE:example>
                    -DMODE=segfault
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_integration.cmake
            )
        endif()
    endif()

    if(WIN32)
        add_executable(clean_trace_windows_smoke
            tests/windows_smoke.cpp
        )
        target_link_libraries(clean_trace_windows_smoke PRIVATE clean_trace::clean_trace)
    endif()
endif()

if(CLEAN_TRACE_BUILD_BENCHMARKS)
    add_executable(clean_trace_benchmark
        benchmarks/clean_trace_benchmark.cpp
    )
    target_link_libraries(clean_trace_benchmark PRIVATE clean_trace::clean_trace)
    clean_trace_enable_symbolized_output(clean_trace_benchmark)
endif()
