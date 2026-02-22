#include <string>

#include <clean_stacktrace.hpp>

int main()
{
    clean_trace::set_color_mode(clean_trace::color_mode::never);
    const std::string trace = clean_trace::format_current(0, 4);
    return trace.empty() ? 1 : 0;
}
