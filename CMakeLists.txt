cmake_minimum_required(VERSION 3.25)
project(OOPCardGame VERSION 1.0 LANGUAGES C CXX)   # C is needed to build raylib

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Warnings shared by every first-party target. -Werror=non-virtual-dtor makes a
# polymorphic base without a virtual destructor a build error.
add_library(project_options INTERFACE)
target_compile_options(project_options INTERFACE
  -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual
  -Werror=switch -Werror=return-type -Werror=non-virtual-dtor
  -finput-charset=UTF-8 -fexec-charset=UTF-8)
target_link_options(project_options INTERFACE -static)   # exe runs without MinGW DLLs

# Vendored single-header libraries (third_party/).
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE third_party)
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE third_party)

option(GAME_BUILD_TESTS "Build unit tests" ON)
if(GAME_BUILD_TESTS)
  enable_testing()
endif()

# Layers, one-way dependencies: presentation -> infrastructure -> core. tools/ = developer executables.
foreach(layer core infrastructure presentation tests tools)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${layer}/CMakeLists.txt)
    add_subdirectory(${layer})
  endif()
endforeach()
