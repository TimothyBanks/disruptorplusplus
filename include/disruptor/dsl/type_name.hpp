#pragma once

#include <string>
#include <type_traits>
#include <typeinfo>

namespace disruptor::dsl::detail {

/// Generates a fallback display name from a type when no explicit user-facing
/// name is supplied.
template <typename T>
[[nodiscard]] inline auto default_type_name() -> std::string {
  return typeid(std::decay_t<T>).name();
}

}  // namespace disruptor::dsl::detail
