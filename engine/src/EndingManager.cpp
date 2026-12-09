#include "deadair/EndingManager.h"

#include "deadair/DecisionManager.h"

#include <vector>

namespace deadair {

namespace {

bool matchesAccusationOutcome(AccusationMatch matchRule, bool accusationCorrect) {
    switch (matchRule) {
    case AccusationMatch::Any:
        return true;
    case AccusationMatch::Correct:
        return accusationCorrect;
    case AccusationMatch::Incorrect:
        return !accusationCorrect;
    }
    return false;
}

} // namespace

Result EndingManager::evaluate(const ContentLibrary& content, const GameState& state,
                               const std::string& accusedSuspectId, bool accusationCorrect,
                               std::string& outEndingId) const {
    outEndingId.clear();

    if (content.endings().empty() || content.endingRules().empty()) {
        return Result::failure(ResultCode::InvalidState,
                               "No endings or ending rules are configured.");
    }

    // Validate every ending rule before resolution so broken configurations
    // cannot silently affect ending selection.
    for (std::size_t i = 0; i < content.endingRules().size(); ++i) {
        const EndingRule& rule = content.endingRules()[i];
        if (!isValidId(rule.endingId) || content.findEnding(rule.endingId) == nullptr) {
            return Result::failure(ResultCode::UnknownId, "Ending rule [" + std::to_string(i) +
                                                              "] references missing ending '" +
                                                              rule.endingId + "'.");
        }
        if (rule.accusedId != "*" &&
            (!isValidId(rule.accusedId) || content.findCharacter(rule.accusedId) == nullptr)) {
            return Result::failure(ResultCode::UnknownId, "Ending rule [" + std::to_string(i) +
                                                              "] references missing character '" +
                                                              rule.accusedId + "'.");
        }
        if (rule.minCluesFound < 0) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Ending rule [" + std::to_string(i) +
                                       "] has negative minCluesFound.");
        }
        if (rule.maxCluesFound >= 0 && rule.maxCluesFound < rule.minCluesFound) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Ending rule [" + std::to_string(i) +
                                       "] has maxCluesFound less than minCluesFound.");
        }
    }

    DecisionManager decisions;
    const int discoveredClues = static_cast<int>(state.discoveredEvidence.size());

    std::vector<const EndingRule*> topMatches;
    int highestPriority = 0;

    for (const EndingRule& rule : content.endingRules()) {
        if (discoveredClues < rule.minCluesFound) {
            continue;
        }
        if (rule.maxCluesFound >= 0 && discoveredClues > rule.maxCluesFound) {
            continue;
        }
        if (rule.accusedId != "*" && rule.accusedId != accusedSuspectId) {
            continue;
        }
        if (!matchesAccusationOutcome(rule.accusationMatch, accusationCorrect)) {
            continue;
        }
        if (!decisions.evaluateConditions(state, rule.conditions)) {
            continue;
        }

        if (topMatches.empty() || rule.priority > highestPriority) {
            topMatches.clear();
            topMatches.push_back(&rule);
            highestPriority = rule.priority;
        } else if (rule.priority == highestPriority) {
            topMatches.push_back(&rule);
        }
    }

    if (topMatches.empty()) {
        return Result::failure(ResultCode::InvalidState,
                               "No ending rule matched the current accusation and game state.");
    }

    if (topMatches.size() > 1) {
        std::string names;
        for (std::size_t i = 0; i < topMatches.size(); ++i) {
            if (i > 0) {
                names += ", ";
            }
            names += topMatches[i]->endingId;
        }
        return Result::failure(ResultCode::Ambiguous,
                               "Ambiguous ending resolution: multiple rules matched at priority " +
                                   std::to_string(highestPriority) + " (" + names + ").");
    }

    outEndingId = topMatches.front()->endingId;
    return Result::success();
}

} // namespace deadair
