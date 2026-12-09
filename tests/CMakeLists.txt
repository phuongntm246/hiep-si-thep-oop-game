file(GLOB_RECURSE GAME_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(game_tests ${GAME_TEST_SOURCES})
target_include_directories(game_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(game_tests PRIVATE game_core game_infra doctest project_options)
target_compile_definitions(game_tests PRIVATE
  GAME_DATA_DIR="${PROJECT_SOURCE_DIR}/data"
  GAME_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
add_test(NAME game_tests COMMAND game_tests)
