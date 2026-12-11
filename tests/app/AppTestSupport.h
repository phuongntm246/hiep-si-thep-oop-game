#pragma once

// Fakes and fixtures for the raylib-free presentation tests.

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/infra/save/ISaveRepository.h"
#include "game/infra/save/SaveManager.h"
#include "game/infra/save/SettingsStore.h"
#include "run/RunTestSupport.h"

namespace game::test {

// Records navigation requests instead of performing them.
class RecordingNavigator final : public app::SceneNavigator {
public:
    struct Call {
        std::string op;
        app::SceneId id;
        bool operator==(const Call& other) const { return op == other.op && id == other.id; }
    };
    void push(app::SceneId id) override { calls.push_back({"push", id}); }
    void pop() override { calls.push_back({"pop", app::SceneId::MainMenu}); }
    void replace(app::SceneId id) override { calls.push_back({"replace", id}); }
    void resetTo(app::SceneId id) override { calls.push_back({"resetTo", id}); }
    void quit() override { calls.push_back({"quit", app::SceneId::MainMenu}); }
    std::vector<Call> calls;
};

// In-memory ISaveRepository (DIP seam of StageFlow / MainMenuController): no files; writes can be made to fail.
class FakeSaveRepository final : public infra::ISaveRepository {
public:
    infra::SaveProbe probe() const override {
        return stored ? infra::SaveProbe{infra::SaveStatus::Valid, {}} : infra::SaveProbe{infra::SaveStatus::Missing, "none"};
    }
    void save(const core::RunSession& session) const override {
        ++writes;
        if (failWrites) throw infra::SaveError("fake: write refused");
        stored = session.toSnapshot();
    }
    std::optional<infra::RunBundle> load(const infra::RunFactory& runs) const override {
        if (!stored) return std::nullopt;
        return runs.restore(*stored);
    }
    void erase() const override {
        ++writes;
        if (failWrites) throw infra::SaveError("fake: erase refused");
        stored.reset();
    }

    bool failWrites = false;
    mutable int writes = 0;                          // save + erase attempts
    mutable std::optional<core::RunSnapshot> stored;  // what a real repository would hold
};

// One application context over a temp dir: save.json and settings.json never touch the repo.
struct AppFixture {
    AppFixture()
        : saves(dir / "save.json", services().content()),
          store(dir / "settings.json", dataDir() / "settings.default.json"),
          settings(store.load()),
          app{services(), saves, store, settings, [] { return std::uint32_t{777}; }} {}

    // Holds a run (restored from setup) and writes it to save.json, as the game would have at that stage.
    void startAt(const RunSetup& setup) {
        run.start(makeRun(setup));
        saves.save(run.session());
    }

    TempDir dir;
    infra::SaveManager saves;
    infra::SettingsStore store;
    infra::GameSettings settings;
    app::AppServices app;
    app::ActiveRun run;
    RecordingNavigator nav;
};

}  // namespace game::test
