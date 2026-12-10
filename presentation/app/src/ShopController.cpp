#include "game/app/ShopController.h"

#include "game/app/UiText.h"
#include "game/core/Random.h"

namespace game::app {

namespace {
core::Shop makeShop(const AppServices& services, const core::RunSession& session) {
    core::Random rng(session.stageSeed(session.currentStage()));
    return services.game.shops().generate(session, rng);
}
}  // namespace

ShopController::ShopController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services), run_(run), nav_(nav), flow_(run, services.saves, nav), shop_(makeShop(services, run.session())) {}

std::string ShopController::offerName(std::size_t index) const {
    const core::ShopOffer& offer = shop_.offers().at(index);
    const auto& content = services_.game.content();
    switch (offer.kind()) {
        case core::ItemKind::Card: return content.card(offer.id()).title();
        case core::ItemKind::Potion: return content.potion(offer.id()).name();
        case core::ItemKind::Relic: return content.relic(offer.id()).name();
    }
    return offer.id();
}

std::string ShopController::offerDescription(std::size_t index) const {
    const core::ShopOffer& offer = shop_.offers().at(index);
    const auto& content = services_.game.content();
    switch (offer.kind()) {
        case core::ItemKind::Card: return content.card(offer.id()).base().description();
        case core::ItemKind::Potion: return content.potion(offer.id()).description();
        case core::ItemKind::Relic: return content.relic(offer.id()).description();
    }
    return {};
}

void ShopController::report(core::ShopResult result) { message_ = text::of(result); }

core::ShopResult ShopController::buy(std::size_t offerIndex) {
    const core::ShopResult result = shop_.buy(run_.session(), offerIndex);
    report(result);
    return result;
}

core::ShopResult ShopController::removeCard(std::size_t masterDeckIndex) {
    const core::ShopResult result = shop_.removeCard(run_.session(), masterDeckIndex);
    report(result);
    return result;
}

void ShopController::leave() { flow_.completeStage(); }

void ShopController::openPause() { nav_.push(SceneId::Pause); }

}  // namespace game::app
