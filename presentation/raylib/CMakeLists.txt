# oop_game: the raylib window UI (namespace game::ui). Views only: every rule lives in game_core, every flow
# decision in game_app; this target draws and translates raw input.
include(${PROJECT_SOURCE_DIR}/cmake/Raylib.cmake)
# GameApp captures F12 itself (wide-path safe, into <exeDir>/screenshots); turn off raylib's built-in F12 capture
# so one key press does not also write screenshotNNN.png into the working directory.
target_compile_definitions(raylib PRIVATE SUPPORT_SCREEN_CAPTURE=0)

file(GLOB_RECURSE GAME_UI_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(oop_game ${GAME_UI_SOURCES})
target_include_directories(oop_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(oop_game PRIVATE game_app raylib project_options)
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  set_target_properties(oop_game PROPERTIES WIN32_EXECUTABLE ON)   # no console window in release
endif()

# data/ and assets/ next to the exe. A separate always-run target re-copies edited JSON/assets even when the
# exe is not relinked (plain output dir, not $<TARGET_FILE_DIR>, which would create a dependency cycle).
add_custom_target(runtime_files ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/data ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/data
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/assets ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets
  COMMENT "Copying data/ and assets/ next to oop_game")
add_dependencies(oop_game runtime_files)

install(TARGETS oop_game RUNTIME DESTINATION .)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/data ${PROJECT_SOURCE_DIR}/assets DESTINATION .)
