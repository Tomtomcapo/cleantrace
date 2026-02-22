#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

#include <clean_stacktrace.hpp>

namespace {

using clock_type = std::chrono::steady_clock;

volatile std::size_t benchmark_sink = 0;

struct benchmark_result {
    std::string name;
    std::size_t iterations = 0;
    double total_ms = 0.0;
    double ns_per_op = 0.0;
};

template <typename Callable>
benchmark_result run_benchmark(std::string name, std::size_t iterations, Callable&& callable)
{
    const auto start = clock_type::now();

    std::size_t local_sink = 0;
    for (std::size_t index = 0; index < iterations; ++index) {
        local_sink += callable();
    }

    benchmark_sink = local_sink;

    const auto end = clock_type::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

    benchmark_result result;
    result.name = std::move(name);
    result.iterations = iterations;
    result.total_ms = static_cast<double>(elapsed.count()) / 1'000'000.0;
    result.ns_per_op = static_cast<double>(elapsed.count()) / static_cast<double>(iterations);
    return result;
}

void print_result(const benchmark_result& result)
{
    std::cout << std::left << std::setw(34) << result.name << "  "
              << std::right << std::setw(10) << result.iterations << " it  "
              << std::setw(10) << std::fixed << std::setprecision(3) << result.total_ms << " ms  "
              << std::setw(12) << std::fixed << std::setprecision(1) << result.ns_per_op << " ns/op\n";
}

} // namespace

int main(int argc, char** argv)
{
    std::size_t iterations = 2000;

    if (argc > 1) {
        try {
            iterations = static_cast<std::size_t>(std::stoull(argv[1]));
        } catch (...) {
            std::cerr << "Invalid iteration count, using default: " << iterations << '\n';
        }
    }

    clean_trace::set_color_mode(clean_trace::color_mode::never);

    std::cout << "clean_trace benchmark (iterations=" << iterations << ")\n";
    std::cout << "---------------------------------------------------------------\n";

    const auto capture_result = run_benchmark(
        "capture_frames(0, 32)",
        iterations,
        []() -> std::size_t {
            const auto frames = clean_trace::capture_frames(0, 32);
            return frames.size();
        }
    );

    const auto format_result = run_benchmark(
        "format_current(0, 32)",
        iterations,
        []() -> std::size_t {
            const auto text = clean_trace::format_current(0, 32);
            return text.size();
        }
    );

    const auto throw_result = run_benchmark(
        "throw_traced_runtime_error/catch",
        iterations,
        []() -> std::size_t {
            try {
                clean_trace::throw_traced_runtime_error("benchmark");
            } catch (const clean_trace::traced_runtime_error& error) {
                return error.frames().size();
            } catch (...) {
                return 0;
            }
            return 0;
        }
    );

    print_result(capture_result);
    print_result(format_result);
    print_result(throw_result);

    std::cout << "---------------------------------------------------------------\n";
    std::cout << "sink=" << benchmark_sink << '\n';

    return 0;
}
