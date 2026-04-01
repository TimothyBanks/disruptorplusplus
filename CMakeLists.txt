cmake_minimum_required(VERSION 3.24)

project(
    disruptorplusplus
    VERSION 0.1.0
    DESCRIPTION "A modern C++ implementation of the LMAX Disruptor"
    LANGUAGES CXX
)

include(GNUInstallDirs)

option(DISRUPTOR_ENABLE_BOOST "Enable Boost integration when Boost is available" ON)
option(DISRUPTOR_ENABLE_NUMA "Enable NUMA integration when libnuma is available" ON)
option(DISRUPTOR_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(disruptor
    src/disruptor/disruptor.cpp
    src/disruptor/version.cpp
    src/disruptor/core/sequence.cpp
    src/disruptor/runtime/thread_policy.cpp
    src/disruptor/topology/topology_builder.cpp
)

add_library(disruptor::disruptor ALIAS disruptor)

target_compile_features(disruptor PUBLIC cxx_std_20)

target_include_directories(disruptor
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(MSVC)
    target_compile_options(disruptor PRIVATE /W4)
    if(DISRUPTOR_WARNINGS_AS_ERRORS)
        target_compile_options(disruptor PRIVATE /WX)
    endif()
else()
    target_compile_options(disruptor PRIVATE -Wall -Wextra -Wpedantic)
    if(DISRUPTOR_WARNINGS_AS_ERRORS)
        target_compile_options(disruptor PRIVATE -Werror)
    endif()
endif()

if(DISRUPTOR_ENABLE_BOOST)
    find_package(Boost QUIET)
    if(Boost_FOUND)
        target_compile_definitions(disruptor PUBLIC DISRUPTOR_HAS_BOOST=1)
        if(TARGET Boost::headers)
            target_link_libraries(disruptor PUBLIC Boost::headers)
        elseif(TARGET Boost::boost)
            target_link_libraries(disruptor PUBLIC Boost::boost)
        endif()
    endif()
endif()

if(DISRUPTOR_ENABLE_NUMA)
    find_path(DISRUPTOR_NUMA_INCLUDE_DIR numa.h)
    find_library(DISRUPTOR_NUMA_LIBRARY numa)

    if(DISRUPTOR_NUMA_INCLUDE_DIR AND DISRUPTOR_NUMA_LIBRARY)
        target_compile_definitions(disruptor PUBLIC DISRUPTOR_HAS_NUMA=1)
        target_include_directories(disruptor PUBLIC ${DISRUPTOR_NUMA_INCLUDE_DIR})
        target_link_libraries(disruptor PUBLIC ${DISRUPTOR_NUMA_LIBRARY})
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
