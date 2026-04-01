#include "disruptor/version.hpp"

namespace disruptor {

auto library_name() noexcept -> std::string_view
{
    return "disruptor";
}

auto version_string() noexcept -> std::string_view
{
    return "0.1.0";
}

} // namespace disruptor
