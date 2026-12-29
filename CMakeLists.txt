#          Copyright Rein Halbersma 2019-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

cmake_minimum_required(VERSION 4.2)
project(
    ludi-tree
    VERSION 0.3.1
    DESCRIPTION "Game trees over implicit game graphs"
    # Spelled out: project() expands its arguments before it sets PROJECT_NAME, so ${PROJECT_NAME} here is empty.
    HOMEPAGE_URL "https://github.com/rhalbersma/ludi-tree"
    LANGUAGES CXX
)

include(GNUInstallDirs)

# Keep every target created by this project in the strictly conforming C++
# dialect. This is set before any targets are created so it also covers future
# non-test targets; consumers retain control over their own targets.
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(
    ${PROJECT_NAME} INTERFACE
)
# Consumed as ludi::tree: the package keeps the repository's name (find_package(ludi-tree)) while the target is a component of one umbrella namespace, as xstd::bits sits beside xstd::ints. The alias spells what EXPORT_NAME exports, so add_subdirectory and find_package consumers name it alike.
set_target_properties(${PROJECT_NAME} PROPERTIES EXPORT_NAME tree)
add_library(ludi::tree ALIAS ${PROJECT_NAME})

# No target_include_directories: the HEADERS file set below adds its base
# directory to the build interface, and install(TARGETS ... FILE_SET) adds
# the install destination to the install interface.
target_compile_features(
    ${PROJECT_NAME} INTERFACE
    cxx_std_23
)

target_sources(
    ${PROJECT_NAME} INTERFACE
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
        include/ludi/tree.hpp
        include/ludi/tree/algorithm.hpp
        include/ludi/tree/algorithm/perft.hpp
        include/ludi/tree/concepts.hpp
        include/ludi/tree/concepts/game.hpp
        include/ludi/tree/concepts/transition.hpp
        include/ludi/tree/detail/node.hpp
        include/ludi/tree/detail/score.hpp
        include/ludi/tree/detail/sized_range_of.hpp
        include/ludi/tree/detail/transition.hpp
        include/ludi/tree/detail/transposition.hpp
        include/ludi/tree/node.hpp
        include/ludi/tree/node/history.hpp
        include/ludi/tree/node/node.hpp
        include/ludi/tree/search.hpp
        include/ludi/tree/search/principal_variation.hpp
        include/ludi/tree/search/proof_number.hpp
        include/ludi/tree/search/score.hpp
        include/ludi/tree/search/transposition.hpp
)

# Prefer an installed xstd-misc so install(EXPORT) can record it as a dependency; a FetchContent build tree cannot be exported.
find_package(xstd-misc 0.5.1 CONFIG QUIET)
if(NOT xstd-misc_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        xstd-misc
        GIT_REPOSITORY https://github.com/rhalbersma/xstd-misc.git
        GIT_TAG 04242b2617000ee1c44f873146661ebee3116210 # v0.5.1
        SYSTEM
    )
    FetchContent_MakeAvailable(xstd-misc)
endif()
target_link_libraries(${PROJECT_NAME} INTERFACE xstd::misc)

# Tests (and their Boost.Test dependency) only exist when ludi-tree itself is
# being developed. Consumers vendoring this directory via add_subdirectory or
# FetchContent get just the header-only target, with no BUILD_TESTING
# workaround required on their side.
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    if(BUILD_TESTING)
        include(cmake/${PROJECT_NAME}Warnings.cmake)
        add_subdirectory(test)
    endif()
endif()

install(
    TARGETS ${PROJECT_NAME}
    EXPORT ${PROJECT_NAME}Targets
    FILE_SET HEADERS
)
install(
    EXPORT ${PROJECT_NAME}Targets
    NAMESPACE ludi::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# Package config + version files, so consumers can locate the installed
# package with find_package(ludi-tree CONFIG). ARCH_INDEPENDENT because a
# header-only library has no architecture-specific binaries.
include(CMakePackageConfigHelpers)
configure_package_config_file(
    cmake/${PROJECT_NAME}Config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
    COMPATIBILITY SameMinorVersion
    ARCH_INDEPENDENT
)
install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)
