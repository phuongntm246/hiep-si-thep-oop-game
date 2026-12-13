#include "ScriptedInput.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace game::ui {

namespace {

constexpr float kDefaultDragSeconds = 0.4f;

int framesFor(float seconds) {
    return std::max(1, static_cast<int>(std::lround(seconds / ScriptedInput::kFrameSeconds)));
}

}  // namespace

ScriptedInput::ScriptedInput(const std::filesystem::path& scriptFile) {
    std::ifstream in(scriptFile);
    if (!in) {
        throw std::runtime_error("cannot open script " + scriptFile.string());
    }
    std::string line;
    for (int number = 1; std::getline(in, line); ++number) {
        parseLine(line, number, scriptFile.string());
    }
    Step quit;
    quit.kind = Step::Kind::Quit;
    steps_.push_back(quit);
}

void ScriptedInput::addWait(float seconds) { steps_.insert(steps_.end(), static_cast<std::size_t>(framesFor(seconds)), Step{}); }

void ScriptedInput::addPointer(app::Vec2 pos, bool pressed, bool released, bool right) {
    Step step;
    step.kind = Step::Kind::Pointer;
    step.pos = pos;
    step.leftPressed = pressed;
    step.leftReleased = released;
    step.rightPressed = right;
    steps_.push_back(step);
}

void ScriptedInput::parseLine(const std::string& line, int lineNumber, const std::string& fileName) {
    std::istringstream words(line.substr(0, line.find('#')));
    std::string command;
    if (!(words >> command)) {
        return;  // blank or comment
    }
    const auto fail = [&](const char* why) {
        throw std::runtime_error(fileName + ":" + std::to_string(lineNumber) + ": " + why);
    };
    const auto point = [&]() {
        app::Vec2 p;
        if (!(words >> p.x >> p.y)) {
            fail("expected <x> <y>");
        }
        return p;
    };
    if (command == "wait") {
        float seconds = 0.0f;
        if (!(words >> seconds) || seconds < 0.0f) {
            fail("expected wait <seconds>");
        }
        addWait(seconds);
    } else if (command == "move") {
        addPointer(point());
    } else if (command == "click") {
        const app::Vec2 p = point();
        addPointer(p);  // one hover frame first, like a real pointer arriving
        addPointer(p, true);
        addPointer(p, false, true);
    } else if (command == "rclick") {
        const app::Vec2 p = point();
        addPointer(p);
        addPointer(p, false, false, true);
    } else if (command == "press") {
        const app::Vec2 p = point();
        addPointer(p);
        addPointer(p, true);
    } else if (command == "release") {
        const app::Vec2 p = point();
        addPointer(p);
        addPointer(p, false, true);
    } else if (command == "drag") {
        const app::Vec2 from = point();
        const app::Vec2 to = point();
        float seconds = kDefaultDragSeconds;
        words >> seconds;
        addPointer(from);
        addPointer(from, true);
        const int frames = framesFor(seconds);
        for (int i = 1; i <= frames; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(frames);
            addPointer(app::Vec2{from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t});
        }
        addPointer(to, false, true);
    } else if (command == "key") {
        Step step;
        step.kind = Step::Kind::Key;
        if (!(words >> step.key)) {
            fail("expected key <NAME>");
        }
        std::transform(step.key.begin(), step.key.end(), step.key.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        const bool digit = step.key.size() == 1 && step.key[0] >= '1' && step.key[0] <= '9';
        if (!digit && step.key != "ESC" && step.key != "ENTER" && step.key != "E" && step.key != "F11") {
            fail("unknown key (ESC, ENTER, E, 1..9, F11)");
        }
        steps_.push_back(step);
    } else if (command == "shot") {
        Step step;
        step.kind = Step::Kind::Shot;
        std::string rest;
        std::getline(words >> std::ws, rest);
        while (!rest.empty() && (rest.back() == ' ' || rest.back() == '\r' || rest.back() == '\t')) {
            rest.pop_back();
        }
        if (rest.empty()) {
            fail("expected shot <path.png>");
        }
        step.shot = std::filesystem::u8path(rest);
        steps_.push_back(step);
    } else if (command == "quit") {
        Step step;
        step.kind = Step::Kind::Quit;
        steps_.push_back(step);
    } else {
        fail("unknown command");
    }
}

app::InputSnapshot ScriptedInput::poll() {
    app::InputSnapshot in;
    if (next_ < steps_.size()) {
        const Step& step = steps_[next_++];
        switch (step.kind) {
            case Step::Kind::Idle:
                break;
            case Step::Kind::Pointer:
                mouse_ = step.pos;
                in.leftPressed = step.leftPressed;
                in.leftReleased = step.leftReleased;
                in.rightPressed = step.rightPressed;
                if (step.leftPressed) {
                    leftDown_ = true;
                }
                if (step.leftReleased) {
                    leftDown_ = false;
                }
                break;
            case Step::Kind::Key:
                in.escPressed = step.key == "ESC";
                in.enterPressed = step.key == "ENTER";
                in.endTurnKey = step.key == "E";
                fullscreenToggle_ = step.key == "F11";
                if (step.key.size() == 1 && step.key[0] >= '1' && step.key[0] <= '9') {
                    in.digitPressed = step.key[0] - '0';
                }
                break;
            case Step::Kind::Shot:
                shot_ = step.shot;
                break;
            case Step::Kind::Quit:
                quit_ = true;
                break;
        }
    } else {
        quit_ = true;
    }
    in.mouse = mouse_;
    in.leftDown = leftDown_;
    return in;
}

bool ScriptedInput::takeFullscreenToggle() {
    const bool toggle = fullscreenToggle_;
    fullscreenToggle_ = false;
    return toggle;
}

std::optional<std::filesystem::path> ScriptedInput::takeScreenshotRequest() {
    std::optional<std::filesystem::path> shot = std::move(shot_);
    shot_.reset();
    return shot;
}

}  // namespace game::ui
