cmake_minimum_required(VERSION 3.21)
project(learn_cpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

option(LEARN_CPP_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Shared warning and sanitizer flags, attached to every target below.
add_library(learn_cpp_options INTERFACE)
if(MSVC)
  target_compile_options(learn_cpp_options INTERFACE /W4 /WX /permissive-)
else()
  target_compile_options(learn_cpp_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Werror)
  # Clang (and so Apple Clang on ARM) fuses a * b + c into one FMA
  # instruction by default, which rounds differently from GCC. Turning
  # that off keeps a seed's show identical on every compiler.
  target_compile_options(learn_cpp_options INTERFACE -ffp-contract=off)
  if(LEARN_CPP_SANITIZE)
    target_compile_options(learn_cpp_options INTERFACE
      -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(learn_cpp_options INTERFACE -fsanitize=address,undefined)
  endif()
endif()

# The ECS is header-only: templates must be visible where they are used.
add_library(ecs INTERFACE)
target_include_directories(ecs INTERFACE include)
target_compile_features(ecs INTERFACE cxx_std_20)

add_library(fireworks_lib STATIC src/fireworks.cpp)
target_include_directories(fireworks_lib PUBLIC include)
target_link_libraries(fireworks_lib PUBLIC ecs PRIVATE learn_cpp_options)

add_executable(fireworks src/main.cpp)
target_link_libraries(fireworks PRIVATE fireworks_lib learn_cpp_options)

set(LEARN_CPP_EXAMPLES
  values classes raii ownership templates stl entities sparse-set registry zero-cost dangling)
foreach(example IN LISTS LEARN_CPP_EXAMPLES)
  add_executable(${example} examples/${example}.cpp)
  target_link_libraries(${example} PRIVATE fireworks_lib learn_cpp_options)
  set_target_properties(${example} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/examples)
endforeach()

include(CTest)
if(BUILD_TESTING)
  add_executable(tests
    tests/main.cpp tests/test_vec2.cpp tests/test_sparse_set.cpp
    tests/test_registry.cpp tests/test_view.cpp tests/test_fireworks.cpp)
  target_link_libraries(tests PRIVATE fireworks_lib learn_cpp_options)
  add_test(NAME unit COMMAND tests)

  add_test(NAME fireworks-plain COMMAND fireworks --plain --no-colour --frames 60)
  set_tests_properties(fireworks-plain PROPERTIES PASS_REGULAR_EXPRESSION "ticks 60, rockets 10")
  add_test(NAME fireworks-bad-option COMMAND fireworks --frames lots)
  set_tests_properties(fireworks-bad-option PROPERTIES WILL_FAIL TRUE)

  foreach(example IN LISTS LEARN_CPP_EXAMPLES)
    add_test(NAME example-${example} COMMAND ${example})
  endforeach()
endif()
