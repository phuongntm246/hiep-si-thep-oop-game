#pragma once

namespace game::core {

// Abstraction over randomness so tests can inject a scripted source (DIP).
class IRandom {
public:
    virtual ~IRandom() = default;
    virtual int nextInt(int lo, int hi) = 0;  // both bounds inclusive, lo <= hi
};

}  // namespace game::core
