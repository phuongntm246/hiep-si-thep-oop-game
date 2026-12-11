# Plays the greedy bot through whole runs (headless, real data) and prints the win rate and where runs end.
add_executable(balance_sim main.cpp)
target_include_directories(balance_sim PRIVATE ${PROJECT_SOURCE_DIR}/tests/support)
target_link_libraries(balance_sim PRIVATE game_app project_options)
target_compile_definitions(balance_sim PRIVATE GAME_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
