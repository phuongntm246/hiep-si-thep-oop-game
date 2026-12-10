#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "game/app/ISceneFactory.h"
#include "game/app/InputSnapshot.h"
#include "game/app/Scene.h"
#include "game/app/SceneNavigator.h"

namespace game::app {

// Pushdown automaton of scenes. Transitions are queued and applied by applyPending() at the end of a frame, so a
// scene asking to be replaced from inside its own update() is never destroyed mid-call.
// Lifecycle: push = top.onPause, new.onEnter; pop = top.onExit, destroy, below.onResume;
// replace = top.onExit, destroy, new.onEnter; resetTo = onExit top to bottom, destroy all, new.onEnter.
class SceneManager final : public SceneNavigator {
public:
    explicit SceneManager(ISceneFactory& factory) noexcept : factory_(factory) {}
    ~SceneManager() override;
    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    void push(SceneId id) override;
    void pop() override;
    void replace(SceneId id) override;
    void resetTo(SceneId id) override;
    void quit() override;

    void handleInput(const InputSnapshot& input);  // top scene only
    void update(float dtSeconds);                  // top scene only: an overlay freezes the game below
    void draw() const;                             // from the highest non-overlay scene up to the top
    void applyPending();

    bool quitRequested() const noexcept { return quit_; }
    bool empty() const noexcept { return stack_.empty(); }
    std::size_t size() const noexcept { return stack_.size(); }

private:
    enum class Op { Push, Pop, Replace, ResetTo };
    void apply(Op op, SceneId id);
    void popTop();

    ISceneFactory& factory_;                    // association
    std::vector<std::unique_ptr<Scene>> stack_;  // composition
    std::vector<std::pair<Op, SceneId>> pending_;
    bool quit_ = false;
};

}  // namespace game::app
