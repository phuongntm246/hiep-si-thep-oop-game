#include "doctest/doctest.h"
#include "game/core/DeckManager.h"
#include "support/FakeRandom.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

namespace {

// Owns `n` plain cards with ids "c0".."c{n-1}".
struct Cards {
    explicit Cards(int n) {
        for (int i = 0; i < n; ++i) owned.push_back(plainCard("c" + std::to_string(i)));
    }
    std::vector<const Card*> view() const {
        std::vector<const Card*> v;
        for (const auto& c : owned) v.push_back(c.get());
        return v;
    }
    std::vector<std::unique_ptr<Card>> owned;
};

std::vector<std::string> ids(const std::vector<const Card*>& cards) {
    std::vector<std::string> out;
    for (const Card* c : cards) out.push_back(c->id());
    return out;
}

}  // namespace

TEST_CASE("Shuffle_FisherYatesWithScriptedRng") {
    Cards cards(4);
    std::vector<const Card*> v = cards.view();
    FakeRandom rng({0, 2, 0});

    DeckManager::shuffle(v, rng);

    // i=3,j=0: c3 c1 c2 c0 | i=2,j=2: same | i=1,j=0: c1 c3 c2 c0
    CHECK(ids({v.begin(), v.end()}) == std::vector<std::string>{"c1", "c3", "c2", "c0"});
    CHECK(rng.calls() == std::vector<std::pair<int, int>>{{0, 3}, {0, 2}, {0, 1}});
}

TEST_CASE("StartBattle_DrawPileIsMasterCopy") {
    Cards cards(10);
    FakeRandom rng;  // identity shuffle
    DeckManager deck(cards.view(), rng, 10);

    deck.startBattle();
    CHECK(deck.size(Pile::Draw) == 10);
    CHECK(deck.size(Pile::Hand) == 0);
    const std::vector<const Card*> master = cards.view();
    CHECK(ids(deck.cards(Pile::Draw)) == ids({master.begin(), master.end()}));

    deck.draw(5);
    deck.exhaust(*deck.takeFromHand(0));
    deck.discardHand();
    deck.startBattle();  // a new battle starts from the master deck again
    CHECK(deck.size(Pile::Draw) == 10);
    CHECK(deck.size(Pile::Discard) == 0);
    CHECK(deck.size(Pile::Exhaust) == 0);
}

TEST_CASE("Draw_ReshufflesDiscardWhenEmpty_FlagSet") {
    Cards cards(3);
    FakeRandom rng;
    DeckManager deck(cards.view(), rng, 10);
    deck.startBattle();

    const DrawResult first = deck.draw(3);
    CHECK(first.drawn() == 3);
    CHECK_FALSE(first.reshuffled());

    deck.discardHand();
    const DrawResult second = deck.draw(2);
    CHECK(second.drawn() == 2);
    CHECK(second.reshuffled());
    CHECK(deck.size(Pile::Draw) == 1);
    CHECK(deck.size(Pile::Discard) == 0);
}

TEST_CASE("Draw_StopsAtHandLimit10_CardStaysInDraw") {
    Cards cards(12);
    FakeRandom rng;
    DeckManager deck(cards.view(), rng, 10);
    deck.startBattle();

    const DrawResult r = deck.draw(12);
    CHECK(r.drawn() == 10);
    CHECK(deck.size(Pile::Hand) == 10);
    CHECK(deck.size(Pile::Draw) == 2);
    CHECK(deck.draw(1).drawn() == 0);
}

TEST_CASE("Draw_BothEmpty_ReturnsFewer") {
    Cards cards(3);
    FakeRandom rng;
    DeckManager deck(cards.view(), rng, 10);
    deck.startBattle();

    const DrawResult r = deck.draw(5);
    CHECK(r.drawn() == 3);
    CHECK_FALSE(r.reshuffled());
    CHECK(deck.size(Pile::Hand) == 3);
}

TEST_CASE("DiscardHand_MovesAll") {
    Cards cards(6);
    FakeRandom rng;
    DeckManager deck(cards.view(), rng, 10);
    deck.startBattle();
    deck.draw(4);
    const std::vector<std::string> hand = ids(deck.cards(Pile::Hand));

    deck.discardHand();

    CHECK(deck.size(Pile::Hand) == 0);
    CHECK(ids(deck.cards(Pile::Discard)) == hand);  // order kept
}

TEST_CASE("MasterDeckUnchangedAfterExhaust") {
    Player player = makePlayer();
    for (int i = 0; i < 5; ++i) player.addCard(plainCard("c" + std::to_string(i)));
    FakeRandom rng;
    DeckManager deck(player.masterDeckView(), rng, 10);
    deck.startBattle();
    deck.draw(5);

    const Card* card = deck.takeFromHand(0);
    REQUIRE(card != nullptr);
    deck.exhaust(*card);

    CHECK(deck.size(Pile::Exhaust) == 1);
    CHECK(deck.size(Pile::Hand) == 4);
    CHECK(deck.masterSize() == 5);
    CHECK(player.deckSize() == 5);
    deck.startBattle();
    CHECK(deck.size(Pile::Draw) == 5);
}

TEST_CASE("TakeFromHand_OutOfRangeIsNull") {
    Cards cards(2);
    FakeRandom rng;
    DeckManager deck(cards.view(), rng, 10);
    deck.startBattle();
    deck.draw(1);
    CHECK(deck.takeFromHand(1) == nullptr);
    CHECK(deck.size(Pile::Hand) == 1);
}
