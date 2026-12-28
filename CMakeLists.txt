cmake_minimum_required(VERSION 3.25)
project(metodos_numericos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Warnings and flags shared by every target. No -ffast-math: it breaks the
# NaN/inf checks the assignment asks for.
add_library(project_options INTERFACE)
if(MSVC)
  target_compile_options(project_options INTERFACE /W4 /permissive-)
else()
  target_compile_options(project_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
  # Bounds-checked std::vector::operator[] in Debug builds.
  target_compile_definitions(project_options INTERFACE $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>)
endif()
if(MINGW)
  # Self-contained .exe files that run without the MinGW DLLs on PATH.
  target_link_options(project_options INTERFACE -static)
endif()

add_library(common INTERFACE)
target_include_directories(common INTERFACE src)
target_link_libraries(common INTERFACE project_options)

add_library(diffusion_lib src/diffusion/diffusion.cpp)
target_link_libraries(diffusion_lib PUBLIC common)
add_executable(diffusion src/diffusion/main.cpp)
target_link_libraries(diffusion PRIVATE diffusion_lib)

add_library(agents_lib src/agents/agents.cpp)
target_link_libraries(agents_lib PUBLIC common)
add_executable(agents src/agents/main.cpp)
target_link_libraries(agents PRIVATE agents_lib)
# Written to summary.csv, so timings (P2.5) record the build they come from.
string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type_upper)
target_compile_definitions(agents PRIVATE
  BUILD_INFO="${CMAKE_BUILD_TYPE} ${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${build_type_upper}}")

include(CTest)
if(BUILD_TESTING)
  foreach(name common diffusion agents)
    add_executable(test_${name} tests/test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE common diffusion_lib agents_lib)
    add_test(NAME ${name} COMMAND test_${name})
  endforeach()

  # Command-line checks of agents, which the unit tests cannot reach.
  set(cli_out ${CMAKE_BINARY_DIR}/cli_tests)
  add_test(NAME agents_track_out_of_range
    COMMAND agents --n 3 --m 3 --t_end 1 --track 0,7 --out ${cli_out}/track_out_of_range)
  set_tests_properties(agents_track_out_of_range PROPERTIES
    PASS_REGULAR_EXPRESSION "--track: agent 7 out of range")
  add_test(NAME agents_default_track_fits_small_sets
    COMMAND agents --n 3 --m 3 --t_end 1 --out ${cli_out}/small_sets)
  add_test(NAME agents_x0_needs_one_value_per_agent
    COMMAND agents --n 3 --m 3 --t_end 1 --x0 0.1,5 --out ${cli_out}/x0_count)
  set_tests_properties(agents_x0_needs_one_value_per_agent PROPERTIES
    PASS_REGULAR_EXPRESSION "--x0: 2 values for a set of 3")
  add_test(NAME agents_unknown_competition
    COMMAND agents --n 3 --m 3 --t_end 1 --competition linear --out ${cli_out}/competition)
  set_tests_properties(agents_unknown_competition PROPERTIES
    PASS_REGULAR_EXPRESSION "--competition must be multiplicative or additive")
endif()

find_program(CLANG_FORMAT clang-format)
if(CLANG_FORMAT)
  file(GLOB_RECURSE FORMAT_SOURCES CONFIGURE_DEPENDS
    ${PROJECT_SOURCE_DIR}/src/*.cpp ${PROJECT_SOURCE_DIR}/src/*.hpp
    ${PROJECT_SOURCE_DIR}/tests/*.cpp ${PROJECT_SOURCE_DIR}/tests/*.hpp)
  add_custom_target(format COMMAND ${CLANG_FORMAT} -i ${FORMAT_SOURCES})
  add_custom_target(format-check COMMAND ${CLANG_FORMAT} --dry-run --Werror ${FORMAT_SOURCES})
endif()
