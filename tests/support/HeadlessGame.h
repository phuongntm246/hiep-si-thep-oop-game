#pragma once

// Headless stand-in for the raylib layer: the real SceneManager, AppServices and controllers, with an IPlayerBot
// (Strategy) as the input device instead of mouse and keyboard. Shared by tests/app/FullRunTests.cpp and the
// tools/balance_sim executable, so it depends on game_app only (no doctest, no test data macros).

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/BattleController.h"
#include "game/app/EventController.h"
#include "game/app/ISceneFactory.h"
#include "game/app/InputSnapshot.h"
#include "game/app/MainMenuController.h"
#include "game/app/MapController.h"
#include "game/app/RestSiteController.h"
#include "game/app/RewardController.h"
#include "game/app/Scene.h"
#include "game/app/SceneId.h"
#include "game/app/SceneManager.h"
#include "game/app/SceneNavigator.h"
#include "game/app/ShopController.h"
#include "game/app/VisualEventQueue.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/ScoreCalculator.h"
#include "game/infra/GameServices.h"
#include "game/infra/save/SaveManager.h"
#include "game/infra/save/SettingsStore.h"

namespace game::sim {

// Strategy: what a scripted player does on each screen. Each hook is called once per frame while its screen is
// on top; the screen changes at the end of the frame, exactly as in the game loop.
class IPlayerBot {
public:
    virtual ~IPlayerBot() = default;
    virtual void onMainMenu(app::MainMenuController& menu) = 0;
    virtual void onMap(app::MapController& map) = 0;
    virtual void onBattleStart() {}
    // Next frame of input for the battle screen; only asked while the battle accepts input.
    virtual app::InputSnapshot battleInput(const app::BattleController& battle, const core::RunSession& session) = 0;
    virtual void onResult(app::RewardController& result) = 0;  // reward panel or run summary
    virtual void onRestSite(app::RestSiteController& rest) = 0;
    virtual void onShop(app::ShopController& shop) = 0;
    virtual void onEvent(app::EventController& event) = 0;
};

// One navigation request made by a controller. stage = the run's current stage at that moment (0 without a run).
struct NavCall {
    std::string op;
    app::SceneId id;
    int stage;
};

// What happened during the session, for assertions and statistics.
struct RunLog {
    std::vector<app::SceneId> entered;                     // every scene created, in order
    std::vector<std::pair<int, app::SceneId>> nodeScenes;  // (stage, scene) for each node opened from the map
    std::vector<NavCall> calls;                            // every navigation request
    std::optional<core::RunSummary> summary;               // set when Result opens in summary mode
    std::optional<core::RunStatus> finalStatus;
    int finalStage = 0;           // current stage when the summary opened (the stage of death on defeat)
    bool bossPhase2 = false;      // the HUD view animated a boss phase change to 2
    int rejectedCommands = 0;     // battle commands the engine refused
};

// Records every request, then forwards it to the real scene stack.
class TracingNavigator final : public app::SceneNavigator {
public:
    TracingNavigator(app::SceneNavigator& target, const app::ActiveRun& run, RunLog& log) noexcept
        : target_(target), run_(run), log_(log) {}

    std::function<void(const NavCall&)> listener;  // optional extra hook (called before forwarding)

    void push(app::SceneId id) override {
        record("push", id);
        target_.push(id);
    }
    void pop() override {
        record("pop", app::SceneId::MainMenu);
        target_.pop();
    }
    void replace(app::SceneId id) override {
        record("replace", id);
        target_.replace(id);
    }
    void resetTo(app::SceneId id) override {
        record("resetTo", id);
        target_.resetTo(id);
    }
    void quit() override {
        record("quit", app::SceneId::MainMenu);
        target_.quit();
    }

private:
    void record(const char* op, app::SceneId id) {
        const NavCall call{op, id, run_.has() ? run_.session().currentStage() : 0};
        const bool nodeScene = id == app::SceneId::Battle || id == app::SceneId::RestSite ||
                               id == app::SceneId::Shop || id == app::SceneId::Event;
        if (call.op == "replace" && nodeScene) log_.nodeScenes.emplace_back(call.stage, id);
        log_.calls.push_back(call);
        if (listener) listener(call);
    }

    app::SceneNavigator& target_;
    const app::ActiveRun& run_;
    RunLog& log_;
};

// Everything a headless scene borrows.
struct HeadlessContext {
    app::AppServices& services;
    app::ActiveRun& run;
    TracingNavigator& nav;
    IPlayerBot& bot;
    RunLog& log;
    float dtSeconds;
};

namespace detail {

// Base of the headless scenes: no drawing; the bot acts during update().
class BotScene : public app::Scene {
protected:
    BotScene(app::SceneNavigator& manager, HeadlessContext& ctx) noexcept : Scene(manager), ctx_(ctx) {}
    void handleInput(const app::InputSnapshot& /*input*/) override {}
    void draw() const override {}
    HeadlessContext& ctx_;
};

class MainMenuScene final : public BotScene {
public:
    MainMenuScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.services, ctx.run, ctx.nav) {}
    void onEnter() override { controller_.refresh(); }
    void update(float /*dt*/) override { ctx_.bot.onMainMenu(controller_); }

private:
    app::MainMenuController controller_;
};

class MapScene final : public BotScene {
public:
    MapScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.run, ctx.nav) {}
    void update(float /*dt*/) override { ctx_.bot.onMap(controller_); }

private:
    app::MapController controller_;
};

class BattleScene final : public BotScene {
public:
    BattleScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.services, ctx.run, ctx.nav) {}
    void onEnter() override {
        controller_.start();
        ctx_.bot.onBattleStart();
        watch();
    }
    void update(float dtSeconds) override {
        if (!controller_.inputLocked()) {
            controller_.handleInput(ctx_.bot.battleInput(controller_, ctx_.run.session()));
            if (controller_.takeRejection()) ++ctx_.log.rejectedCommands;
            watch();
        }
        controller_.update(dtSeconds);
        watch();
    }

private:
    // The HUD view animates one event at a time; every event becomes current() for at least one frame as long
    // as dt * speed is shorter than the shortest animation.
    void watch() {
        const auto* event = controller_.hudView().queue().current();
        if (event != nullptr && event->kind == app::VisualEventQueue::Kind::BossPhase && event->amount == 2)
            ctx_.log.bossPhase2 = true;
    }

    app::BattleController controller_;
};

class ResultScene final : public BotScene {
public:
    ResultScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.services, ctx.run, ctx.nav) {}
    void onEnter() override {
        if (controller_.mode() != app::RewardController::Mode::Summary) return;
        const core::RunSession& session = ctx_.run.session();
        ctx_.log.summary.emplace(controller_.summary());
        ctx_.log.finalStatus = session.status();
        ctx_.log.finalStage = session.currentStage();
    }
    void update(float /*dt*/) override { ctx_.bot.onResult(controller_); }

private:
    app::RewardController controller_;
};

class RestSiteScene final : public BotScene {
public:
    RestSiteScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.services, ctx.run, ctx.nav) {}
    void update(float /*dt*/) override { ctx_.bot.onRestSite(controller_); }

private:
    app::RestSiteController controller_;
};

class ShopScene final : public BotScene {
public:
    ShopScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.services, ctx.run, ctx.nav) {}
    void update(float /*dt*/) override { ctx_.bot.onShop(controller_); }

private:
    app::ShopController controller_;
};

class EventScene final : public BotScene {
public:
    EventScene(app::SceneNavigator& manager, HeadlessContext& ctx)
        : BotScene(manager, ctx), controller_(ctx.services, ctx.run, ctx.nav) {}
    void update(float /*dt*/) override { ctx_.bot.onEvent(controller_); }

private:
    app::EventController controller_;
};

// Factory Method: the headless counterpart of the raylib SceneLoader.
class BotSceneFactory final : public app::ISceneFactory {
public:
    explicit BotSceneFactory(HeadlessContext& ctx) noexcept : ctx_(ctx) {}

    std::unique_ptr<app::Scene> create(app::SceneId id, app::SceneNavigator& manager) override {
        ctx_.log.entered.push_back(id);
        switch (id) {
            case app::SceneId::MainMenu: return std::make_unique<MainMenuScene>(manager, ctx_);
            case app::SceneId::Map: return std::make_unique<MapScene>(manager, ctx_);
            case app::SceneId::Battle: return std::make_unique<BattleScene>(manager, ctx_);
            case app::SceneId::Result: return std::make_unique<ResultScene>(manager, ctx_);
            case app::SceneId::RestSite: return std::make_unique<RestSiteScene>(manager, ctx_);
            case app::SceneId::Shop: return std::make_unique<ShopScene>(manager, ctx_);
            case app::SceneId::Event: return std::make_unique<EventScene>(manager, ctx_);
            case app::SceneId::Pause:
            case app::SceneId::DeckView:
            case app::SceneId::Settings: break;
        }
        throw std::logic_error("headless game: the bots never open overlay scenes");
    }

private:
    HeadlessContext& ctx_;
};

}  // namespace detail

// One application instance over workDir (save.json, settings.json), started at the main menu, as GameApp does.
// Destroying it and building a new one on the same workDir simulates quitting and restarting the game.
class HeadlessGame final {
public:
    HeadlessGame(const infra::GameServices& game, const std::filesystem::path& dataDir,
                 const std::filesystem::path& workDir, std::uint32_t seed, IPlayerBot& bot, float dtSeconds)
        : saves_(workDir / "save.json", game.content()),
          store_(workDir / "settings.json", dataDir / "settings.default.json"),
          settings_(store_.load()),
          services_{game, saves_, store_, settings_, [seed] { return seed; }},
          nav_(scenes_, run_, log_),
          ctx_{services_, run_, nav_, bot, log_, dtSeconds},
          factory_(ctx_),
          scenes_(factory_) {
        scenes_.push(app::SceneId::MainMenu);
        scenes_.applyPending();
    }
    HeadlessGame(const HeadlessGame&) = delete;
    HeadlessGame& operator=(const HeadlessGame&) = delete;

    // One iteration of the game loop: input (the bot acts in update), update, end-of-frame scene changes.
    void frame() {
        scenes_.handleInput(app::InputSnapshot{});
        scenes_.update(ctx_.dtSeconds);
        scenes_.applyPending();
    }

    // Runs frames until done() holds (checked after every frame); false if maxFrames ran out first.
    bool runUntil(const std::function<bool()>& done, long maxFrames = 1000000) {
        for (long i = 0; i < maxFrames; ++i) {
            if (done()) return true;
            frame();
        }
        return done();
    }

    // The run finished (summary shown) and the player is back at the main menu.
    bool runOver() const { return log_.summary.has_value() && current() == app::SceneId::MainMenu; }
    bool playRun(long maxFrames = 1000000) {
        return runUntil([this] { return runOver(); }, maxFrames);
    }

    app::SceneId current() const { return log_.entered.back(); }  // the bots only replace/reset, never push
    const RunLog& log() const noexcept { return log_; }
    app::ActiveRun& run() noexcept { return run_; }
    const infra::SaveManager& saves() const noexcept { return saves_; }
    TracingNavigator& nav() noexcept { return nav_; }

private:
    infra::SaveManager saves_;
    infra::SettingsStore store_;
    infra::GameSettings settings_;
    app::AppServices services_;
    app::ActiveRun run_;
    RunLog log_;
    TracingNavigator nav_;
    HeadlessContext ctx_;
    detail::BotSceneFactory factory_;
    app::SceneManager scenes_;  // last: its scenes (and their controllers) go first
};

}  // namespace game::sim
