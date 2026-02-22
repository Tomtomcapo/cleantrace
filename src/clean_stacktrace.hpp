#pragma once

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <typeinfo>
#include <utility>
#include <vector>

#if __has_include(<stacktrace>)
#include <stacktrace>
#define CLEAN_TRACE_HAS_STD_STACKTRACE 1
#else
#define CLEAN_TRACE_HAS_STD_STACKTRACE 0
#endif

#if __has_include(<execinfo.h>) && __has_include(<dlfcn.h>)
#include <dlfcn.h>
#include <execinfo.h>
#define CLEAN_TRACE_HAS_EXECINFO 1
#else
#define CLEAN_TRACE_HAS_EXECINFO 0
#endif

#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define CLEAN_TRACE_HAS_CXXABI 1
#else
#define CLEAN_TRACE_HAS_CXXABI 0
#endif

#if __has_include(<unistd.h>)
#include <unistd.h>
#define CLEAN_TRACE_HAS_UNISTD 1
#else
#define CLEAN_TRACE_HAS_UNISTD 0
#endif

namespace clean_trace {

enum class color_mode {
    auto_detect,
    always,
    never
};

inline color_mode& configured_color_mode()
{
    static color_mode mode = color_mode::auto_detect;
    return mode;
}

inline void set_color_mode(color_mode mode)
{
    configured_color_mode() = mode;
}

inline bool env_var_exists(std::string_view name)
{
    const char* value = std::getenv(std::string(name).c_str());
    return value != nullptr && value[0] != '\0';
}

inline bool env_var_truthy(std::string_view name)
{
    const char* value = std::getenv(std::string(name).c_str());
    if (value == nullptr || value[0] == '\0') {
        return false;
    }

    return std::string_view(value) != "0";
}

inline bool supports_ansi_colors()
{
    if (env_var_exists("NO_COLOR")) {
        return false;
    }

    if (env_var_truthy("CLICOLOR_FORCE")) {
        return true;
    }

    const char* term = std::getenv("TERM");
    if (term == nullptr || term[0] == '\0') {
        return false;
    }

    return std::string_view(term) != "dumb";
}

inline bool stream_is_tty(const std::ostream& output)
{
#if CLEAN_TRACE_HAS_UNISTD
    int fd = -1;

    if (&output == &std::cout || &output == &std::clog) {
        fd = STDOUT_FILENO;
    } else if (&output == &std::cerr) {
        fd = STDERR_FILENO;
    }

    return fd >= 0 && ::isatty(fd) == 1;
#else
    static_cast<void>(output);
    return false;
#endif
}

inline bool should_use_colors(const std::ostream& output)
{
    switch (configured_color_mode()) {
    case color_mode::always:
        return true;
    case color_mode::never:
        return false;
    case color_mode::auto_detect:
        return supports_ansi_colors() && stream_is_tty(output);
    }

    return false;
}

struct ansi final {
    static constexpr const char* reset = "\033[0m";
    static constexpr const char* bold = "\033[1m";
    static constexpr const char* dim = "\033[2m";
    static constexpr const char* red = "\033[31m";
    static constexpr const char* yellow = "\033[33m";
    static constexpr const char* cyan = "\033[36m";
};

inline std::string colorize(std::string_view text, const char* color, bool enabled)
{
    if (!enabled) {
        return std::string(text);
    }

    return std::string(color) + std::string(text) + ansi::reset;
}

struct stack_frame {
    std::string function;
    std::string file;
    std::uint_least32_t line = 0;
};

inline std::string demangle_symbol(const char* symbol_name)
{
    if (symbol_name == nullptr) {
        return "<unknown>";
    }

#if CLEAN_TRACE_HAS_CXXABI
    int status = 0;
    char* demangled = abi::__cxa_demangle(symbol_name, nullptr, nullptr, &status);
    std::string output = (status == 0 && demangled != nullptr) ? demangled : symbol_name;
    std::free(demangled);
    return output;
#else
    return symbol_name;
#endif
}

inline std::vector<stack_frame> capture_frames(std::size_t skip = 0, std::size_t max_frames = 64)
{
    std::vector<stack_frame> frames;

#if CLEAN_TRACE_HAS_STD_STACKTRACE
    const auto trace = std::stacktrace::current(skip + 1, max_frames);
    frames.reserve(trace.size());

    for (const auto& entry : trace) {
        stack_frame frame;
        frame.function = std::string(entry.description());
        frame.file = std::string(entry.source_file());
        frame.line = entry.source_line();
        frames.push_back(std::move(frame));
    }
#elif CLEAN_TRACE_HAS_EXECINFO
    std::vector<void*> buffer(max_frames);
    const int count = ::backtrace(buffer.data(), static_cast<int>(buffer.size()));

    for (int index = static_cast<int>(skip) + 1; index < count; ++index) {
        stack_frame frame;
        Dl_info info {};

        if (::dladdr(buffer[static_cast<std::size_t>(index)], &info) != 0) {
            frame.function = demangle_symbol(info.dli_sname);
            if (info.dli_fname != nullptr) {
                frame.file = info.dli_fname;
            }
        }

        if (frame.function.empty()) {
            frame.function = "<unknown>";
        }

        frames.push_back(std::move(frame));
    }
#else
    static_cast<void>(skip);
    static_cast<void>(max_frames);
#endif

    return frames;
}

inline std::string format_frames(const std::vector<stack_frame>& frames, bool colored)
{
    std::ostringstream output;
    output << colorize("Stack trace", ansi::bold, colored) << '\n';

    if (frames.empty()) {
        output << "   " << colorize("at", ansi::dim, colored) << " <no frames available>\n";
        return output.str();
    }

    for (std::size_t index = 0; index < frames.size(); ++index) {
        const auto& frame = frames[index];
        const auto function_name = frame.function.empty() ? std::string("<unknown>") : frame.function;

        output << "  " << std::setw(2) << index << ". " << colorize("at", ansi::dim, colored) << ' '
               << colorize(function_name, ansi::cyan, colored);

        if (!frame.file.empty()) {
            output << ' ' << colorize("in", ansi::dim, colored) << ' ' << frame.file;
            if (frame.line > 0) {
                output << ':' << colorize(std::to_string(frame.line), ansi::yellow, colored);
            }
        } else {
            output << ' ' << colorize("in", ansi::dim, colored) << " <unknown location>";
        }

        output << '\n';
    }

    return output.str();
}

inline std::string format_current(std::ostream& output, std::size_t skip = 0, std::size_t max_frames = 64)
{
    return format_frames(capture_frames(skip + 1, max_frames), should_use_colors(output));
}

inline std::string format_current(std::size_t skip = 0, std::size_t max_frames = 64)
{
    return format_frames(capture_frames(skip + 1, max_frames), false);
}

inline std::string exception_name(const std::exception& exception)
{
    return demangle_symbol(typeid(exception).name());
}

inline std::string format_exception_header(const std::exception& exception, bool colored)
{
    std::ostringstream output;
    output << colorize("Unhandled exception", ansi::red, colored);
    output << " (" << colorize(exception_name(exception), ansi::bold, colored) << ")";
    output << ": " << exception.what();
    return output.str();
}

class traced_runtime_error final : public std::runtime_error {
public:
    explicit traced_runtime_error(std::string message)
        : std::runtime_error(std::move(message)), frames_(capture_frames(1))
    {
    }

    traced_runtime_error(std::string message, std::vector<stack_frame> frames)
        : std::runtime_error(std::move(message)), frames_(std::move(frames))
    {
    }

    [[nodiscard]] std::string stacktrace(bool colored = false) const
    {
        return format_frames(frames_, colored);
    }

    [[nodiscard]] const std::vector<stack_frame>& frames() const noexcept
    {
        return frames_;
    }

private:
    std::vector<stack_frame> frames_;
};

[[noreturn]] inline void throw_traced_runtime_error(std::string message)
{
    throw traced_runtime_error(std::move(message), capture_frames(1));
}

inline void print_exception(std::ostream& output, const std::exception& exception)
{
    const bool colored = should_use_colors(output);
    output << format_exception_header(exception, colored) << '\n';

    if (const auto* traced = dynamic_cast<const traced_runtime_error*>(&exception); traced != nullptr) {
        output << traced->stacktrace(colored);
        return;
    }

    output << format_frames(capture_frames(2), colored);
}

inline const char* signal_name(int signal_number)
{
    switch (signal_number) {
    case SIGABRT:
        return "SIGABRT";
    case SIGFPE:
        return "SIGFPE";
    case SIGILL:
        return "SIGILL";
#ifdef SIGBUS
    case SIGBUS:
        return "SIGBUS";
#endif
    case SIGSEGV:
        return "SIGSEGV";
    default:
        return "SIGNAL";
    }
}

[[noreturn]] inline void signal_handler(int signal_number)
{
    const bool colored = should_use_colors(std::cerr);
    std::cerr << colorize("Fatal signal", ansi::red, colored) << ": ";
    std::cerr << colorize(signal_name(signal_number), ansi::bold, colored) << " (" << signal_number << ")\n";
    std::cerr << format_frames(capture_frames(2), colored);
    std::_Exit(128 + signal_number);
}

inline void install_signal_handlers()
{
    std::signal(SIGABRT, signal_handler);
    std::signal(SIGFPE, signal_handler);
    std::signal(SIGILL, signal_handler);
#ifdef SIGBUS
    std::signal(SIGBUS, signal_handler);
#endif
    std::signal(SIGSEGV, signal_handler);
}

[[noreturn]] inline void terminate_handler()
{
    const bool colored = should_use_colors(std::cerr);
    std::cerr << colorize("Fatal", ansi::red, colored) << ": unhandled terminate\n";

    if (const auto current_exception = std::current_exception(); current_exception != nullptr) {
        try {
            std::rethrow_exception(current_exception);
        } catch (const std::exception& exception) {
            print_exception(std::cerr, exception);
        } catch (...) {
            std::cerr << format_frames(capture_frames(2), colored);
        }
    } else {
        std::cerr << format_frames(capture_frames(2), colored);
    }

    std::_Exit(EXIT_FAILURE);
}

inline void install_handlers()
{
    install_signal_handlers();
    std::set_terminate(terminate_handler);
}

} // namespace clean_trace
