#include <csignal>
#include <iostream>
#include <string>
#include <vector>

#include <clean_stacktrace.hpp>

namespace {

int failures = 0;

void expect(bool condition, const std::string& name, const std::string& details = {})
{
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
        return;
    }

    ++failures;
    std::cerr << "[FAIL] " << name;
    if (!details.empty()) {
        std::cerr << " - " << details;
    }
    std::cerr << '\n';
}

[[noreturn]] void throw_sample_error()
{
    clean_trace::throw_traced_runtime_error("unit-test message");
}

} // namespace

int main()
{
    clean_trace::set_color_mode(clean_trace::color_mode::never);
    expect(!clean_trace::should_use_colors(std::cerr), "color mode never disables colors");

    clean_trace::set_color_mode(clean_trace::color_mode::always);
    expect(clean_trace::should_use_colors(std::cerr), "color mode always enables colors");

    clean_trace::set_color_mode(clean_trace::color_mode::never);

    const std::vector<clean_trace::stack_frame> synthetic_frames {
        { "alpha()", "alpha.cpp", 11 },
        { "beta()", "", 0 },
    };

    const std::string plain = clean_trace::format_frames(synthetic_frames, false);
    expect(plain.find("Stack trace") != std::string::npos, "plain formatter prints header");
    expect(
        plain.find("0. at alpha() in alpha.cpp:11") != std::string::npos,
        "plain formatter prints file and line"
    );
    expect(
        plain.find("1. at beta() in <unknown location>") != std::string::npos,
        "plain formatter prints fallback location"
    );

    const std::string colored = clean_trace::format_frames(synthetic_frames, true);
    expect(colored.find("\033[") != std::string::npos, "colored formatter emits ANSI escapes");

    const std::vector<clean_trace::stack_frame> empty_frames;
    const std::string empty_formatted = clean_trace::format_frames(empty_frames, false);
    expect(
        empty_formatted.find("<no frames available>") != std::string::npos,
        "formatter handles empty frame list"
    );

    try {
        throw_sample_error();
    } catch (const clean_trace::traced_runtime_error& error) {
        expect(std::string(error.what()) == "unit-test message", "traced_runtime_error keeps message");

        const std::string trace = error.stacktrace(false);
        expect(!trace.empty(), "traced_runtime_error stores stacktrace");
        expect(trace.find("Stack trace") != std::string::npos, "traced stacktrace has header");
    } catch (...) {
        expect(false, "throw_traced_runtime_error throws expected type");
    }

    const std::string current = clean_trace::format_current(0, 16);
    expect(current.find("Stack trace") != std::string::npos, "format_current produces trace output");

    const auto capped = clean_trace::capture_frames(0, 1);
    expect(capped.size() <= 1, "capture_frames honors max_frames cap");

    expect(
        std::string(clean_trace::signal_name(SIGSEGV)) == "SIGSEGV",
        "signal_name maps SIGSEGV"
    );
    expect(
        std::string(clean_trace::signal_name(9999)) == "SIGNAL",
        "signal_name falls back for unknown signals"
    );

    clean_trace::set_color_mode(clean_trace::color_mode::auto_detect);

    if (failures == 0) {
        std::cout << "All unit tests passed.\n";
        return 0;
    }

    std::cerr << failures << " test(s) failed.\n";
    return 1;
}
