#pragma once

// EndingManager evaluates data-driven EndingRules from ContentLibrary against
// the authoritative GameState and accusation outcome.
//
// Rules are evaluated deterministically by priority (higher value wins).
// Condition evaluation is delegated to DecisionManager so no condition logic
// is duplicated. Equal-priority ties are rejected with ResultCode::Ambiguous.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>

namespace deadair {

class EndingManager {
public:
    // Evaluates all EndingRules in content against state, accusedSuspectId,
    // and accusationCorrect. On success, writes the winning ending ID to
    // outEndingId. Fails on invalid ending config, zero matching rules, or
    // equal-priority ambiguity.
    Result evaluate(const ContentLibrary& content, const GameState& state,
                    const std::string& accusedSuspectId, bool accusationCorrect,
                    std::string& outEndingId) const;
};

} // namespace deadair
