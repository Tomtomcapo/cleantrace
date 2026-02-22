# cleantrace: a clean C++23 stacktrace library

A modern, header-only C++23 stacktrace library focused on readable diagnostics for exceptions and fatal signals.

`clean_trace` helps make C++ applications easier to debug with:
- clean, C#-style stack trace formatting,
- optional ANSI colors with safe auto-detection,
- throw-site stack capture for custom traced exceptions,
- signal + terminate handlers for crash diagnostics.

## Highlights

- **Header-only**: no compiled library target required.
- **C++23-first**: uses `<stacktrace>` when available.
- **Portable fallback path**: can use `execinfo`/`dladdr` on Unix-like systems.
- **Linux + macOS priority**: symbolized output support and integration tests included.
- **Windows-safe**: platform guards avoid Unix-specific side effects.

---

## Project structure

```text
.
├── CMakeLists.txt
├── README.md
├── .gitignore
├── src/
│   └── clean_stacktrace.hpp
├── examples/
│   └── small_example.cpp
├── tests/
│   ├── unit_tests.cpp
│   ├── run_integration.cmake
│   └── windows_smoke.cpp
└── benchmarks/
    └── clean_trace_benchmark.cpp
```

---

## Requirements

- CMake >= 3.20
- C++23 compiler
  - GCC 13+ (or newer recommended)
  - Clang 16+ (or newer recommended)
  - MSVC with C++23 mode

> Note for GCC/libstdc++ on Linux/macOS: `<stacktrace>` often requires linking `stdc++exp`.
> This is handled automatically by this project for GNU toolchains.

---

## Quick start

### 1) Configure and build

```bash
cmake -S . -B build
cmake --build build
```

### 2) Run small example

```bash
./build/example
```

This intentionally triggers a traced exception and prints a formatted stack trace.

### 3) Run success path

```bash
./build/example --ok
```

### 4) Run segfault demo (Linux/macOS)

```bash
./build/example --segfault
```

---

## Library usage

```cpp
#include <clean_stacktrace.hpp>

int main() {
    clean_trace::install_handlers();

    try {
        clean_trace::throw_traced_runtime_error("Something went wrong");
    } catch (const std::exception& e) {
        clean_trace::print_exception(std::cerr, e);
    }
}
```

### API overview

- `clean_trace::install_handlers()`
  - Installs signal + terminate handlers.
- `clean_trace::throw_traced_runtime_error(message)`
  - Throws `traced_runtime_error` with throw-site frame capture.
- `clean_trace::print_exception(stream, exception)`
  - Prints formatted exception info and stack trace.
- `clean_trace::format_current(...)`
  - Returns stack trace text for current call site.
- `clean_trace::set_color_mode(mode)`
  - Controls color behavior (`auto_detect`, `always`, `never`).

---

## Colors and formatting

Output is designed to be readable and consistent:
- exception/signal headline,
- stack trace section,
- numbered frames,
- `at function in file:line` style where symbol/line info is available.

Color behavior:
- default: auto-detect (`TTY`, `TERM`, `NO_COLOR`, `CLICOLOR_FORCE`),
- optional explicit override via `set_color_mode`.

---

## Testing

This project includes:

- **Unit tests** (`tests/unit_tests.cpp`)
  - formatting behavior,
  - color mode behavior,
  - traced exception behavior,
  - signal name mapping.

- **Integration tests** (`tests/run_integration.cmake`)
  - exception mode output validation,
  - segfault mode output validation,
  - expected non-zero exit behavior checks.

Run all tests:

```bash
ctest --test-dir build --output-on-failure
```

---

## Benchmarking

Benchmark target measures:
- frame capture cost,
- formatting cost,
- traced throw/catch cost.

Run benchmark:

```bash
./build/clean_trace_benchmark
```

With custom iteration count:

```bash
./build/clean_trace_benchmark 5000
```

---

## CMake integration in your project

You can consume this library with `add_subdirectory`:

```cmake
add_subdirectory(path/to/clean_trace)
target_link_libraries(your_app PRIVATE clean_trace::clean_trace)
```

Then include from code:

```cpp
#include <clean_stacktrace.hpp>
```

---

## Platform notes

### Linux and macOS

- Prioritized for rich symbolized output.
- Builds with debug-friendly flags for examples/tests/benchmarks.
- Integration crash path (`--segfault`) is covered by tests.

### Windows

- Unix-only headers and linker flags are guarded.
- No forced Unix runtime linking.
- Optional smoke test target verifies the header can be included and used.

---

## Development options

CMake options:
- `CLEAN_TRACE_BUILD_EXAMPLES=ON|OFF`
- `CLEAN_TRACE_BUILD_TESTS=ON|OFF`
- `CLEAN_TRACE_BUILD_BENCHMARKS=ON|OFF`

Example:

```bash
cmake -S . -B build -DCLEAN_TRACE_BUILD_BENCHMARKS=OFF
```
