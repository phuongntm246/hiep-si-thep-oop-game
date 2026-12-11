cmake_minimum_required(VERSION 3.28)   # 3.28: FetchContent_Declare(... EXCLUDE_FROM_ALL) in cmake/Raylib.cmake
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

# Packaging (`cmake --install` / `cpack`): exe + data/ + assets/ (rules next to oop_game in presentation/raylib),
# plus the README and every third-party licence. The ZIP unpacks to OOPCardGame-win64/ and runs in place.
install(FILES README.md DESTINATION .)
install(FILES third_party/nlohmann/LICENSE.MIT DESTINATION licenses RENAME nlohmann-json-LICENSE.MIT.txt)
install(FILES third_party/doctest/LICENSE.txt DESTINATION licenses RENAME doctest-LICENSE.txt)
install(FILES assets/fonts/OFL.txt DESTINATION licenses RENAME BeVietnamPro-OFL.txt)
install(FILES assets/sfx/LICENSE.txt DESTINATION licenses RENAME sfx-CC0.txt)
if(TARGET raylib)
  include(FetchContent)
  FetchContent_GetProperties(raylib SOURCE_DIR GAME_RAYLIB_SOURCE_DIR)
  install(FILES ${GAME_RAYLIB_SOURCE_DIR}/LICENSE DESTINATION licenses RENAME raylib-zlib-LICENSE.txt)
endif()

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME OOPCardGame)
set(CPACK_PACKAGE_VENDOR "MI4090 OOP project")
set(CPACK_PACKAGE_FILE_NAME OOPCardGame-win64)
set(CPACK_PACKAGE_DIRECTORY ${PROJECT_SOURCE_DIR}/dist)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
