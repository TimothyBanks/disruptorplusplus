cmake_minimum_required(VERSION 3.24)

project(
    disruptorplusplus
    VERSION 0.1.0
    DESCRIPTION "A modern C++ implementation of the LMAX Disruptor"
    LANGUAGES CXX
)

include(GNUInstallDirs)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

if(NOT CMAKE_PREFIX_PATH)
 set(CMAKE_PREFIX_PATH "/usr/local")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS "-Wall -Wextra -fPIC -DBOOST_LOG_DYN_LINK")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_INSTALL_RPATH "${OPENSSL_ROOT_DIR}/lib;${OPENSSL_ROOT_DIR}/lib64;${CMAKE_INSTALL_RPATH};${CMAKE_CURRENT_BINARY_DIR}")
set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
message(STATUS "CMAKE_PREFIX_PATH provided as ${CMAKE_PREFIX_PATH}")
message(STATUS "CMAKE_INSTALL_PREFIX provided as ${CMAKE_INSTALL_PREFIX}")
message(STATUS "CMAKE_INSTALL_RPATH provided as ${CMAKE_INSTALL_RPATH}")

if(APPLE)
  message(STATUS "Using .so instead of .dylib")
  set(CMAKE_SHARED_LIBRARY_SUFFIX ".so")
endif()

option(WITH_TESTS "Build with tests" ON)
option(WITH_ASAN "Build with ASAN support" OFF)
option(WITH_TSAN "Build with TSAN support" OFF)
option(WITH_UBSAN "Build with UBSAN support" OFF)
option(WITH_STATIC_ANALYZER "Build with clang static analyzer" OFF)
option(WITH_CLANG_TIDY "Enable clang tidy" OFF)
option(WITH_COVERAGE "Enable gcov / llcov support" OFF)
option(WITH_PCH "Enable precompiled headers for heavy dependencies" ON)
option(WITH_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

if(WITH_ASAN)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address")
endif()

if(WITH_TSAN)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=thread")
endif()

if(WITH_UBSAN)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=undefined")
endif()

if(WITH_ASAN OR WITH_TSAN OR WITH_UBSAN)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -rdynamic -g3 -fno-omit-frame-pointer")
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g3 -fno-omit-frame-pointer")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_BUILD_TYPE STREQUAL "DebWithRelInfo")
  message(STATUS "Setting source file path for debugging")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fdebug-prefix-map=/build/agent/work=${CMAKE_SOURCE_DIR} -ffile-prefix-map=/build/agent/work=${CMAKE_SOURCE_DIR}")
endif()

if(WITH_STATIC_ANALYZER)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Xclang -analyze")
endif()

if(WITH_CLANG_TIDY)
  find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy)
  if(CLANG_TIDY_EXECUTABLE)
    message(STATUS "clang-tidy found: ${CLANG_TIDY_EXECUTABLE}")
    set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXECUTABLE};-checks=*")
  else()
    message(WARNING "clang-tidy not found")
  endif()
endif()

if(UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -rdynamic")
endif()

add_library(coverage_config INTERFACE)
if(WITH_COVERAGE)
  target_compile_options(coverage_config INTERFACE -O0 -g -fno-inline -fno-omit-frame-pointer)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(coverage_config INTERFACE --coverage -fprofile-update=atomic)
    target_link_options(coverage_config INTERFACE --coverage)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(coverage_config INTERFACE -fprofile-instr-generate -fcoverage-mapping)
    target_link_options(coverage_config INTERFACE -fprofile-instr-generate)
  endif()
endif()

add_library(disruptor
    src/disruptor/batch_rewind_strategy.cpp
    src/disruptor/disruptor.cpp
    src/disruptor/rewindable_exception.cpp
    src/disruptor/version.cpp
    src/disruptor/core/alert_exception.cpp
    src/disruptor/core/insufficient_capacity.cpp
    src/disruptor/core/sequence.cpp
    src/disruptor/core/timeout_exception.cpp
    src/disruptor/runtime/affinity.cpp
    src/disruptor/runtime/disruptor_runtime.cpp
    src/disruptor/runtime/pooled_consumer_runtime.cpp
    src/disruptor/runtime/thread_policy.cpp
    src/disruptor/topology/node_handle.cpp
    src/disruptor/topology/topology_builder.cpp
    src/disruptor/wait_strategies/blocking_wait_strategy.cpp
    src/disruptor/wait_strategies/busy_spin_wait_strategy.cpp
    src/disruptor/wait_strategies/yielding_wait_strategy.cpp
)

add_library(disruptor::disruptor ALIAS disruptor)

target_include_directories(disruptor
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(MSVC)
    target_compile_options(disruptor PRIVATE /W4)
    if(WITH_WARNINGS_AS_ERRORS)
        target_compile_options(disruptor PRIVATE /WX)
    endif()
else()
    target_compile_options(disruptor PRIVATE -Wall -Wextra -Wpedantic)
    if(WITH_WARNINGS_AS_ERRORS)
        target_compile_options(disruptor PRIVATE -Werror)
    endif()
endif()

if(NOT Boost_FOUND)
    find_package(Boost QUIET)
endif()

if(Boost_FOUND)
    target_compile_definitions(disruptor PUBLIC DISRUPTOR_HAS_BOOST=1)
    if(TARGET Boost::headers)
        target_link_libraries(disruptor PUBLIC Boost::headers)
    elseif(TARGET Boost::boost)
        target_link_libraries(disruptor PUBLIC Boost::boost)
    endif()
endif()

if(NOT NUMA_FOUND)
    find_package(NUMA QUIET)
endif()

if(NUMA_FOUND)
    target_compile_definitions(disruptor PUBLIC DISRUPTOR_HAS_NUMA=1)
    if(TARGET NUMA::NUMA)
        target_link_libraries(disruptor PUBLIC NUMA::NUMA)
    endif()
endif()

set_target_properties(disruptor PROPERTIES
    EXPORT_NAME disruptor
    OUTPUT_NAME disruptor
)

install(
    TARGETS disruptor
    EXPORT disruptorTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
    DIRECTORY ${PROJECT_SOURCE_DIR}/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
    EXPORT disruptorTargets
    FILE disruptorTargets.cmake
    NAMESPACE disruptor::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/disruptor
)
