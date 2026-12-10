#include <memory>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "game/app/SceneManager.h"
#include "game/app/SceneRouting.h"

using namespace game::app;

namespace {

std::string nameOf(SceneId id) {
    switch (id) {
        case SceneId::MainMenu: return "Menu";
        case SceneId::Map: return "Map";
        case SceneId::Battle: return "Battle";
        case SceneId::Result: return "Result";
        case SceneId::RestSite: return "Rest";
        case SceneId::Shop: return "Shop";
        case SceneId::Event: return "Event";
        case SceneId::Pause: return "Pause";
        case SceneId::DeckView: return "Deck";
        case SceneId::Settings: return "Settings";
    }
    return "?";
}

struct Log {
    std::vector<std::string> lines;
    int alive = 0;
};

class FakeScene final : public Scene {
public:
    FakeScene(SceneNavigator& nav, Log& log, std::string name, bool overlay)
        : Scene(nav), log_(log), name_(std::move(name)), overlay_(overlay) {
        ++log_.alive;
    }
    ~FakeScene() override { --log_.alive; }
    void onEnter() override { log_.lines.push_back(name_ + ".enter"); }
    void onExit() override { log_.lines.push_back(name_ + ".exit"); }
    void onPause() override { log_.lines.push_back(name_ + ".pause"); }
    void onResume() override { log_.lines.push_back(name_ + ".resume"); }
    void handleInput(const InputSnapshot&) override { log_.lines.push_back(name_ + ".input"); }
    void update(float) override {
        log_.lines.push_back(name_ + ".update");
        if (replaceOnUpdate) {
            nav().replace(SceneId::Map);
            log_.lines.push_back(name_ + ".stillAlive");  // the scene is still usable after the request
        }
    }
    void draw() const override { log_.lines.push_back(name_ + ".draw"); }
    bool isOverlay() const override { return overlay_; }

    bool replaceOnUpdate = false;

private:
    Log& log_;
    std::string name_;
    bool overlay_;
};

class FakeFactory final : public ISceneFactory {
public:
    explicit FakeFactory(Log& log) : log_(log) {}
    std::unique_ptr<Scene> create(SceneId id, SceneNavigator& nav) override {
        auto scene = std::make_unique<FakeScene>(nav, log_, nameOf(id), id == SceneId::Pause);
        last = scene.get();
        return scene;
    }
    FakeScene* last = nullptr;

private:
    Log& log_;
};

struct Stack {
    Log log;
    FakeFactory factory{log};
    SceneManager manager{factory};
};

}  // namespace

TEST_CASE("SceneManager push pauses previous and enters new") {
    Stack s;
    s.manager.push(SceneId::MainMenu);
    s.manager.push(SceneId::Settings);
    CHECK(s.log.lines.empty());  // deferred
    s.manager.applyPending();
    CHECK(s.log.lines == std::vector<std::string>{"Menu.enter", "Menu.pause", "Settings.enter"});
    CHECK(s.manager.size() == 2);
}

TEST_CASE("SceneManager pop exits top and resumes below") {
    Stack s;
    s.manager.push(SceneId::Map);
    s.manager.push(SceneId::Pause);
    s.manager.applyPending();
    s.log.lines.clear();
    s.manager.pop();
    s.manager.applyPending();
    CHECK(s.log.lines == std::vector<std::string>{"Pause.exit", "Map.resume"});
    CHECK(s.log.alive == 1);
}

TEST_CASE("SceneManager transition requested during update is deferred") {
    Stack s;
    s.manager.push(SceneId::Battle);
    s.manager.applyPending();
    s.factory.last->replaceOnUpdate = true;
    s.log.lines.clear();
    s.manager.update(0.016f);
    CHECK(s.log.lines == std::vector<std::string>{"Battle.update", "Battle.stillAlive"});
    CHECK(s.log.alive == 1);
    s.manager.applyPending();
    CHECK(s.log.lines.back() == "Map.enter");
    CHECK(s.log.alive == 1);
    CHECK(s.manager.size() == 1);
}

TEST_CASE("SceneManager overlay freezes scene below") {
    Stack s;
    s.manager.push(SceneId::Battle);
    s.manager.push(SceneId::Pause);
    s.manager.applyPending();
    s.log.lines.clear();
    s.manager.handleInput(InputSnapshot{});
    s.manager.update(0.016f);
    s.manager.draw();
    CHECK(s.log.lines == std::vector<std::string>{"Pause.input", "Pause.update", "Battle.draw", "Pause.draw"});
}

TEST_CASE("SceneManager draws only from the highest opaque scene") {
    Stack s;
    s.manager.push(SceneId::Map);
    s.manager.push(SceneId::Shop);
    s.manager.applyPending();
    s.log.lines.clear();
    s.manager.draw();
    CHECK(s.log.lines == std::vector<std::string>{"Shop.draw"});
}

TEST_CASE("SceneManager resetTo exits all scenes top-down") {
    Stack s;
    s.manager.push(SceneId::Map);
    s.manager.push(SceneId::Pause);
    s.manager.push(SceneId::Settings);
    s.manager.applyPending();
    s.log.lines.clear();
    s.manager.resetTo(SceneId::MainMenu);
    s.manager.applyPending();
    CHECK(s.log.lines ==
          std::vector<std::string>{"Settings.exit", "Pause.exit", "Map.exit", "Menu.enter"});
    CHECK(s.manager.size() == 1);
    CHECK(s.log.alive == 1);
}

TEST_CASE("SceneManager quit is reported") {
    Stack s;
    CHECK_FALSE(s.manager.quitRequested());
    s.manager.quit();
    CHECK(s.manager.quitRequested());
}

TEST_CASE("sceneForNode maps all 6 node types") {
    using game::core::NodeType;
    CHECK(sceneForNode(NodeType::NormalCombat) == SceneId::Battle);
    CHECK(sceneForNode(NodeType::EliteCombat) == SceneId::Battle);
    CHECK(sceneForNode(NodeType::Boss) == SceneId::Battle);
    CHECK(sceneForNode(NodeType::RestSite) == SceneId::RestSite);
    CHECK(sceneForNode(NodeType::Shop) == SceneId::Shop);
    CHECK(sceneForNode(NodeType::EventTreasure) == SceneId::Event);
}
