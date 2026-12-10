// Entry point of oop_game: builds the composition root and runs it. Data-file errors are shown in-game by
// GameApp (ErrorScene); anything else escaping the loop is reported on stderr.
#include "ExePath.h"
#include "GameApp.h"

#include <exception>
#include <iostream>

int main() {
    try {
        game::ui::GameApp app(game::ui::executableDirectory());
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "oop_game: " << error.what() << '\n';
        return 1;
    }
}
