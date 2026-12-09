#pragma once

// DecisionManager evaluates data-driven Conditions against GameState and
// applies Effects to GameState using the immutable ContentLibrary.
//
// No scripting language or dynamic code execution is used; every condition and
// effect corresponds to an explicit enum value in ContentTypes.h.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

class DecisionManager {
public:
    bool evaluateCondition(const GameState& state, const Condition& condition) const;

    // Returns true only when ALL conditions in the list pass (empty = true).
    bool evaluateConditions(const GameState& state, const std::vector<Condition>& conditions) const;

    // Applies a single effect to state. If the effect is GoToScene and
    // requestedSceneId is non-null, writes the target scene ID there so
    // StoryManager can complete the scene transition (including onEnter).
    Result applyEffect(const ContentLibrary& content, GameState& state, const Effect& effect,
                       std::string* requestedSceneId = nullptr) const;

    Result applyEffects(const ContentLibrary& content, GameState& state,
                        const std::vector<Effect>& effects,
                        std::string* requestedSceneId = nullptr) const;

    bool hasFlag(const GameState& state, const std::string& flagId) const;
    void recordDecision(GameState& state, const std::string& decisionKey) const;
};

} // namespace deadair
