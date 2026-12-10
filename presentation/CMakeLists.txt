# Game.Presentation (logic half): scene stack, controllers, battle input/animation timing. No raylib here, so
# everything is unit-tested; the raylib executable lives in raylib/.
file(GLOB_RECURSE GAME_APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/app/src/*.cpp)
add_library(game_app STATIC ${GAME_APP_SOURCES})
target_include_directories(game_app PUBLIC app/include)
target_link_libraries(game_app PUBLIC game_infra PRIVATE project_options)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/raylib/CMakeLists.txt)
  add_subdirectory(raylib)
endif()
