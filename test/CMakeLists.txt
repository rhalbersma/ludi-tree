#          Copyright Rein Halbersma 2019-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

add_library(ludi_tree_test_options INTERFACE)

set(cxx_compile_definitions
    BOOST_CONFIG_SUPPRESS_OUTDATED_MESSAGE  # https://github.com/boostorg/config/issues/207
    BOOST_ALL_NO_LIB
    BOOST_TEST_MAIN
    $<$<CXX_COMPILER_ID:MSVC>:
        _SCL_SECURE_NO_WARNINGS
    >
)

target_compile_definitions(
    ludi_tree_test_options INTERFACE
    ${cxx_compile_definitions}
)
target_link_libraries(
    ludi_tree_test_options INTERFACE
    ludi_tree_warnings
)

# A fixed level, so that every machine runs the same code: native would change the inputs of every test from one CI runner
# to the next. A cross build, a 32-bit MSVC one, and a caller whose flags name a level keep their own.
if(
    CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$"
    AND NOT CMAKE_CROSSCOMPILING
    AND NOT CMAKE_CXX_FLAGS MATCHES "[-/](march=|arch:)"
    AND (NOT MSVC OR CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
)
    set(ludi_tree_test_arch_default x86-64-v3)
else()
    set(ludi_tree_test_arch_default "")
endif()
set(LUDI_TREE_TEST_ARCH "${ludi_tree_test_arch_default}" CACHE STRING "The tests' -march: x86-64-v3, which has AVX2 and BMI2 and is /arch:AVX2 to MSVC, on x86-64; x86-64 on a processor without them; empty for the compiler's own default")
target_compile_options(
    ludi_tree_test_options INTERFACE
    $<$<AND:$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:GNU>>,$<BOOL:${LUDI_TREE_TEST_ARCH}>>:-march=${LUDI_TREE_TEST_ARCH}>
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<STREQUAL:${LUDI_TREE_TEST_ARCH},x86-64-v3>>:/arch:AVX2>
)

# The games the tests run on are fixtures, not part of the installed interface.
target_include_directories(
    ludi_tree_test_options INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Each public header is compiled as its own translation unit (linked against
# the same warning flags as the unit tests), proving it is self-sufficient.
set(public_header_dir ${PROJECT_SOURCE_DIR}/include)
file(
    GLOB_RECURSE public_headers
    CONFIGURE_DEPENDS
    RELATIVE ${public_header_dir}
    ${public_header_dir}/ludi/*.hpp
)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/header_self_sufficiency)

foreach(h ${public_headers})
    string(REPLACE "/" "." header_test_id ${h})
    string(REGEX REPLACE "[.]hpp$" "" header_test_id ${header_test_id})
    set(header_test_source ${CMAKE_CURRENT_BINARY_DIR}/header_self_sufficiency/${header_test_id}.cpp)
    # An IWYU pragma because clang-tidy runs misc-include-cleaner over these
    # generated sources too, and the one include is by construction unused; a
    # trailing return type because modernize-use-trailing-return-type flags
    # "int main()".
    file(
        WRITE ${header_test_source}
        "#include <${h}> // IWYU pragma: keep\nauto main() -> int {}\n"
    )

    add_executable(header.${header_test_id} ${header_test_source})
    target_link_libraries(
        header.${header_test_id} PRIVATE
        ludi::tree
        ludi_tree_test_options
    )
    add_test(NAME header.${header_test_id} COMMAND header.${header_test_id})
endforeach()

# The test tree mirrors the header tree: every public header is answered by exactly one test source at the same path,
# so ludi/tree/node/history.hpp is answered by test/src/tree/node/history.cpp. A detail header has no contract to
# mirror: it is exercised through the public header that includes it.
list(FILTER public_headers EXCLUDE REGEX "/detail/")
set(unmirrored_headers)
foreach(h ${public_headers})
    string(REGEX REPLACE "^ludi/" "" mirrored ${h})
    string(REGEX REPLACE "[.]hpp$" ".cpp" mirrored ${mirrored})
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/src/${mirrored})
        list(APPEND unmirrored_headers "    include/${h}\n      -> expected test/src/${mirrored}")
    endif()
endforeach()
if(unmirrored_headers)
    list(JOIN unmirrored_headers "\n" unmirrored_report)
    message(FATAL_ERROR "These headers have no mirrored test source:\n${unmirrored_report}")
endif()

# The same headers are the interface line: none of them opens a detail namespace, so what a user never spells sits
# under detail/, where it is excepted from the mirror above.
set(detail_opening_headers)
foreach(h ${public_headers})
    file(STRINGS ${public_header_dir}/${h} detail_namespaces REGEX "^namespace [a-z:]*detail")
    if(detail_namespaces)
        list(APPEND detail_opening_headers "    include/${h}")
    endif()
endforeach()
if(detail_opening_headers)
    list(JOIN detail_opening_headers "\n" detail_opening_report)
    message(FATAL_ERROR "These public headers open a detail namespace:\n${detail_opening_report}\nMove what they define into a header under a detail/ directory and include it from there.")
endif()

if(NOT DEFINED Boost_USE_STATIC_LIBS)
    set(Boost_USE_STATIC_LIBS ON)
endif()

find_package(
    Boost CONFIG REQUIRED COMPONENTS
    unit_test_framework
)

# Each C++ example in the README is compiled as its own translation unit, so the documentation cannot drift from the
# code: readme.example<n> is the README's n-th ```cpp block, with an empty main appended.
set(readme ${PROJECT_SOURCE_DIR}/README.md)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${readme})
file(READ ${readme} readme_text)
# A Windows checkout may carry CRLF line endings, which the fences below are matched without.
string(REPLACE "\r\n" "\n" readme_text "${readme_text}")
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/readme)
set(readme_example 0)
while(TRUE)
    string(FIND "${readme_text}" "\n```cpp\n" fence)
    if(fence EQUAL -1)
        break()
    endif()
    math(EXPR fence "${fence} + 8")
    string(SUBSTRING "${readme_text}" ${fence} -1 readme_text)
    string(FIND "${readme_text}" "\n```\n" fence)
    if(fence EQUAL -1)
        message(FATAL_ERROR "README.md: a ```cpp block is never closed")
    endif()
    math(EXPR fence "${fence} + 1")
    string(SUBSTRING "${readme_text}" 0 ${fence} example_code)
    string(SUBSTRING "${readme_text}" ${fence} -1 readme_text)
    math(EXPR readme_example "${readme_example} + 1")

    set(example_source ${CMAKE_CURRENT_BINARY_DIR}/readme/example${readme_example}.cpp)
    file(WRITE ${example_source} "${example_code}\nauto main() -> int {}\n")
    add_executable(readme.example${readme_example} ${example_source})
    target_link_libraries(
        readme.example${readme_example} PRIVATE
        ludi::tree
        ludi_tree_test_options
    )
    add_test(NAME readme.example${readme_example} COMMAND readme.example${readme_example})
endwhile()
if(readme_example EQUAL 0)
    message(FATAL_ERROR "README.md has no ```cpp block, so no example of it is compiled")
endif()

set(current_source_dir ${CMAKE_CURRENT_SOURCE_DIR}/src)
file(
    GLOB_RECURSE targets
    CONFIGURE_DEPENDS
    RELATIVE ${current_source_dir}
    ${current_source_dir}/*.cpp
)

foreach(t ${targets})
    cmake_path(GET t PARENT_PATH target_path)
    cmake_path(GET t STEM target_name_we)
    string(REPLACE "/" "." target_id ${target_path}/${target_name_we})
    string(REGEX REPLACE "^[.]" "" target_id ${target_id})

    add_executable(${target_id} src/${t})

    target_link_libraries(
        ${target_id} PRIVATE
        ludi::tree
        Boost::unit_test_framework
        ludi_tree_test_options
    )

    add_test(NAME ${target_id} COMMAND ${target_id} --log_level=all)
endforeach()
