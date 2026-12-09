#pragma once

#include <memory>
#include <string>

#include "game/core/Card.h"
#include "game/core/Potion.h"
#include "game/core/Relic.h"

namespace game::core {

// Abstract factories (Factory Method, DIP): run services grant items through these; infrastructure
// implements them from data definitions. Unknown ids throw std::out_of_range.
class ICardFactory {
public:
    virtual ~ICardFactory() = default;
    virtual std::unique_ptr<Card> createCard(const std::string& id, bool upgraded) const = 0;
};

class IRelicFactory {
public:
    virtual ~IRelicFactory() = default;
    virtual std::unique_ptr<Relic> createRelic(const std::string& id) const = 0;
};

class IPotionFactory {
public:
    virtual ~IPotionFactory() = default;
    virtual std::unique_ptr<Potion> createPotion(const std::string& id) const = 0;
};

}  // namespace game::core
