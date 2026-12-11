# Developer tools (not shipped with the game).
option(GAME_BUILD_TOOLS "Build developer tools (balance_sim)" ON)
if(GAME_BUILD_TOOLS)
  add_subdirectory(balance_sim)
endif()
