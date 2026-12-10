#include "game/app/SceneManager.h"

namespace game::app {

SceneManager::~SceneManager() {
    while (!stack_.empty()) popTop();
}

void SceneManager::push(SceneId id) { pending_.emplace_back(Op::Push, id); }
void SceneManager::pop() { pending_.emplace_back(Op::Pop, SceneId::MainMenu); }
void SceneManager::replace(SceneId id) { pending_.emplace_back(Op::Replace, id); }
void SceneManager::resetTo(SceneId id) { pending_.emplace_back(Op::ResetTo, id); }
void SceneManager::quit() { quit_ = true; }

void SceneManager::handleInput(const InputSnapshot& input) {
    if (!stack_.empty()) stack_.back()->handleInput(input);
}

void SceneManager::update(float dtSeconds) {
    if (!stack_.empty()) stack_.back()->update(dtSeconds);
}

void SceneManager::draw() const {
    if (stack_.empty()) return;
    std::size_t first = stack_.size() - 1;
    while (first > 0 && stack_[first]->isOverlay()) --first;
    for (std::size_t i = first; i < stack_.size(); ++i) stack_[i]->draw();
}

void SceneManager::applyPending() {
    // Hooks may queue more transitions; they are applied in the same pass.
    for (std::size_t i = 0; i < pending_.size(); ++i) {
        const auto [op, id] = pending_[i];
        apply(op, id);
    }
    pending_.clear();
}

void SceneManager::popTop() {
    stack_.back()->onExit();
    stack_.pop_back();
}

void SceneManager::apply(Op op, SceneId id) {
    switch (op) {
        case Op::Push: {
            auto scene = factory_.create(id, *this);
            if (!stack_.empty()) stack_.back()->onPause();
            stack_.push_back(std::move(scene));
            stack_.back()->onEnter();
            return;
        }
        case Op::Pop:
            if (stack_.empty()) return;
            popTop();
            if (!stack_.empty()) stack_.back()->onResume();
            return;
        case Op::Replace:
            if (!stack_.empty()) popTop();
            stack_.push_back(factory_.create(id, *this));
            stack_.back()->onEnter();
            return;
        case Op::ResetTo:
            while (!stack_.empty()) popTop();
            stack_.push_back(factory_.create(id, *this));
            stack_.back()->onEnter();
            return;
    }
}

}  // namespace game::app
