# Game.Core: pure game rules. Depends on the C++ standard library only.
file(GLOB_RECURSE GAME_CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(game_core STATIC ${GAME_CORE_SOURCES})
target_include_directories(game_core PUBLIC include)
target_link_libraries(game_core PRIVATE project_options)
