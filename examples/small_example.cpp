#include <cstdlib>
#include <iostream>
#include <string_view>

#include <clean_stacktrace.hpp>

[[noreturn]] void parse_configuration()
{
    clean_trace::throw_traced_runtime_error("Unable to parse settings.json");
}

void initialize_runtime()
{
    parse_configuration();
}

[[noreturn]] void trigger_segfault()
{
    auto* invalid = static_cast<volatile int*>(nullptr);
    *invalid = 42;
    std::abort();
}

int main(int argc, char** argv)
{
    clean_trace::install_handlers();

    if (argc > 1) {
        const std::string_view arg = argv[1];

        if (arg == "--ok") {
            std::cout << "clean_trace example: success path\n";
            return EXIT_SUCCESS;
        }

        if (arg == "--segfault") {
            std::cout << "Triggering deliberate SIGSEGV to demonstrate crash stacktrace...\n";
            trigger_segfault();
        }
    }

    try {
        initialize_runtime();
    } catch (const std::exception& exception) {
        clean_trace::print_exception(std::cerr, exception);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
