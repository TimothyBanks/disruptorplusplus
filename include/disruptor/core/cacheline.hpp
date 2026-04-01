#pragma once

#include <cstddef>
#include <new>

namespace disruptor::core {

#if defined(__cpp_lib_hardware_interference_size)
/// Preferred spacing between unrelated hot data to avoid false sharing on the
/// target platform.
inline constexpr std::size_t destructive_interference_size =
    std::hardware_destructive_interference_size;
/// Preferred spacing for data that benefits from residing in the same cache
/// line.
inline constexpr std::size_t constructive_interference_size =
    std::hardware_constructive_interference_size;
#else
/// Conservative fallback spacing between unrelated hot data when the standard
/// constant is unavailable.
inline constexpr std::size_t destructive_interference_size = 64;
/// Conservative fallback spacing for colocated data when the standard constant
/// is unavailable.
inline constexpr std::size_t constructive_interference_size = 64;
#endif

}  // namespace disruptor::core
