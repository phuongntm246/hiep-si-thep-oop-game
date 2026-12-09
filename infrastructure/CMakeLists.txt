# Game.Infrastructure: data files, factories, save/settings persistence. Depends on game_core;
# nlohmann_json stays PRIVATE so no public header exposes JSON types.
file(GLOB_RECURSE GAME_INFRA_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(game_infra STATIC ${GAME_INFRA_SOURCES})
target_include_directories(game_infra PUBLIC include PRIVATE src)
target_link_libraries(game_infra PUBLIC game_core PRIVATE nlohmann_json project_options)
