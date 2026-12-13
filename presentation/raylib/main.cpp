// Entry point of oop_game: builds the composition root and runs it. Data-file errors are shown in-game by
// GameApp (ErrorScene); anything else escaping the loop is reported on stderr.
//
//   oop_game.exe                               normal play (real mouse/keyboard)
//   oop_game.exe --script <file> [--seed N]    replay an input script (see ScriptedInput.h and
//                                              tools/README-script.md); --seed fixes the seed of new runs
#include "ExePath.h"
#include "GameApp.h"
#include "RaylibInput.h"
#include "ScriptedInput.h"

#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

int main(int argc, char** argv) {
    try {
        std::unique_ptr<game::ui::IInputSource> input;
        std::optional<std::uint32_t> seed;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--script" && i + 1 < argc) {
                input = std::make_unique<game::ui::ScriptedInput>(argv[++i]);
            } else if (arg == "--seed" && i + 1 < argc) {
                seed = static_cast<std::uint32_t>(std::stoul(argv[++i]));
            } else {
                throw std::invalid_argument("usage: oop_game [--script <file>] [--seed <number>]");
            }
        }
        if (!input) {
            input = std::make_unique<game::ui::RaylibInput>();
        }
        game::ui::GameApp app(game::ui::executableDirectory(), std::move(input), seed);
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "oop_game: " << error.what() << '\n';
        return 1;
    }
}
