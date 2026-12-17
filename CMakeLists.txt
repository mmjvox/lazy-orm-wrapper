cmake_minimum_required(VERSION 3.15)
project(lazy-orm-wrapper VERSION 1.0.0 LANGUAGES C CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(LAZYORM_WRAPPER_BUILD_TESTS "Build lazy-orm-wrapper tests" ON)
option(LAZYORM_WRAPPER_USE_INSTALLED_LAZYORM
    "Use an installed lazyorm package instead of the bundled external/lazy-orm-cpp submodule" OFF)

if(NOT TARGET lazyorm::lazyorm AND NOT TARGET lazyorm)
    if(LAZYORM_WRAPPER_USE_INSTALLED_LAZYORM)
        find_package(lazyorm CONFIG REQUIRED)
        message(STATUS "Using installed lazyorm ${lazyorm_VERSION}")
    else()
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/lazy-orm-cpp/CMakeLists.txt")
            message(FATAL_ERROR
                "Bundled lazy-orm-cpp submodule is missing or uninitialized at "
                "'${CMAKE_CURRENT_SOURCE_DIR}/external/lazy-orm-cpp'. "
                "Run 'git submodule update --init --recursive' or configure with "
                "-DLAZYORM_WRAPPER_USE_INSTALLED_LAZYORM=ON to use an installed lazyorm package.")
        endif()
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/lazy-orm-cpp/lazy-variant/CMakeLists.txt")
            message(FATAL_ERROR
                "Bundled lazy-variant submodule is missing or uninitialized at "
                "'${CMAKE_CURRENT_SOURCE_DIR}/external/lazy-orm-cpp/lazy-variant'. "
                "Run 'git submodule update --init --recursive'.")
        endif()
        if(NOT TARGET lazyvariant::lazyvariant AND NOT TARGET lazyvariant)
            message(STATUS "Using bundled external/lazy-orm-cpp/lazy-variant submodule")
            add_subdirectory(external/lazy-orm-cpp/lazy-variant _lazyvariant_submodule)
            target_compile_definitions(lazyvariant PRIVATE $<$<CONFIG:Debug>:DEBUG_MODE>)
        endif()
        message(STATUS "Using bundled external/lazy-orm-cpp submodule")
        add_subdirectory(external/lazy-orm-cpp)
    endif()
endif()

if(NOT TARGET lazyorm::lazyorm)
    if(TARGET lazyorm)
        add_library(lazyorm::lazyorm ALIAS lazyorm)
    else()
        message(FATAL_ERROR "lazyorm target is unavailable")
    endif()
endif()

set(LAZYORM_WRAPPER_HEADERS
    include/lazyorm_c/export.h
    include/lazyorm_c/types.h
    include/lazyorm_c/core.h
    include/lazyorm_c/variant.h
    include/lazyorm_c/result.h
    include/lazyorm_c/filter.h
    include/lazyorm_c/query.h
    include/lazyorm_c/join.h
    include/lazyorm_c/transaction.h
    include/lazyorm_c/lazyorm_c.h
)

set(LAZYORM_WRAPPER_SOURCES
    src/internal.hpp
    src/core.cpp
    src/variant.cpp
    src/result.cpp
    src/filter.cpp
    src/query.cpp
    src/raw_query.cpp
    src/join.cpp
    src/transaction.cpp
)

add_library(lazy-orm-wrapper SHARED
    ${LAZYORM_WRAPPER_HEADERS}
    ${LAZYORM_WRAPPER_SOURCES}
)
add_library(lazy-orm-wrapper::lazy-orm-wrapper ALIAS lazy-orm-wrapper)

set_target_properties(lazy-orm-wrapper PROPERTIES
    OUTPUT_NAME "lazy-orm-wrapper"
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

target_compile_definitions(lazy-orm-wrapper PRIVATE
    LAZYORM_WRAPPER_BUILDING
    WRAPPER_VERSION="${PROJECT_VERSION}"
)

target_include_directories(lazy-orm-wrapper
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(lazy-orm-wrapper PRIVATE lazyorm::lazyorm)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(lazy-orm-wrapper PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(lazy-orm-wrapper PRIVATE -Wl,--exclude-libs,ALL)
endif()

if(LAZYORM_WRAPPER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

set(LAZYORM_WRAPPER_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/lazy-orm-wrapper")

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/Config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/lazy-orm-wrapperConfig.cmake"
    INSTALL_DESTINATION "${LAZYORM_WRAPPER_INSTALL_CMAKEDIR}"
    PATH_VARS CMAKE_INSTALL_INCLUDEDIR
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/lazy-orm-wrapperConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/lazy-orm-wrapperConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/lazy-orm-wrapperConfigVersion.cmake"
    DESTINATION "${LAZYORM_WRAPPER_INSTALL_CMAKEDIR}"
)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/lazyorm_c"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

install(TARGETS lazy-orm-wrapper
    EXPORT lazy-orm-wrapperTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(EXPORT lazy-orm-wrapperTargets
    FILE lazy-orm-wrapperTargets.cmake
    NAMESPACE lazy-orm-wrapper::
    DESTINATION "${LAZYORM_WRAPPER_INSTALL_CMAKEDIR}"
)
