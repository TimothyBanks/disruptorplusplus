#pragma once

#include <string_view>

namespace disruptor {

/// Returns the stable library name reported in diagnostics and package
/// metadata.
[[nodiscard]] auto library_name() noexcept -> std::string_view;
/// Returns the semantic version string for the currently built library.
[[nodiscard]] auto version_string() noexcept -> std::string_view;

}  // namespace disruptor
