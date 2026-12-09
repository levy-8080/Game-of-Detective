#include "deadair/ScoreManager.h"

namespace deadair {

Result ScoreManager::validateDuration(long long elapsedMilliseconds) const {
    if (elapsedMilliseconds < 0) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Completion duration must not be negative (got " +
                                   std::to_string(elapsedMilliseconds) + " ms).");
    }
    return Result::success();
}

int ScoreManager::calculateScore(const ContentLibrary& content, const GameState& state,
                                 const ScoreConfig& config) const {
    const int cluesFound = static_cast<int>(state.discoveredEvidence.size());
    const int locationsVisited = static_cast<int>(state.visitedLocations.size());
    const int charactersInterrogated = static_cast<int>(state.interrogatedCharacters.size());

    int score = 0;
    score += cluesFound * config.pointsPerClue;
    score += locationsVisited * config.pointsPerVisitedLocation;
    score += charactersInterrogated * config.pointsPerInterrogation;

    const bool isCompleted = state.runCompleted && state.phase == GamePhase::Ending;
    if (!isCompleted) {
        return score;
    }

    score += config.baseCompletionPoints;

    const EndingDef* ending =
        state.currentEndingId.empty() ? nullptr : content.findEnding(state.currentEndingId);
    const bool solvedEnding = (ending == nullptr) || ending->countsAsSolved;

    if (state.accusationCorrect && solvedEnding) {
        score += config.correctAccusationPoints;
    }

    if (!content.clues().empty() && state.discoveredEvidence.size() >= content.clues().size()) {
        score += config.fullEvidenceBonus;
    }

    if (!content.locations().empty() &&
        state.visitedLocations.size() >= content.locations().size()) {
        score += config.fullExplorationBonus;
    }

    if (ending != nullptr && ending->scoreBonus > 0) {
        score += ending->scoreBonus;
    }

    return score;
}

bool ScoreManager::isSpeedrunEligible(const GameState& state, long long elapsedMilliseconds) const {
    if (!state.runCompleted || state.phase != GamePhase::Ending) {
        return false;
    }
    if (!state.accusationCorrect) {
        return false;
    }
    if (state.currentEndingId.empty() || state.accusedSuspectId.empty()) {
        return false;
    }
    // Zero or negative durations cannot qualify for a real-time speedrun.
    if (elapsedMilliseconds <= 0) {
        return false;
    }
    return true;
}

FinalRunResult ScoreManager::buildFinalResult(const ContentLibrary& content, const GameState& state,
                                              const ScoreConfig& config) const {
    FinalRunResult result;
    result.finalized = state.runFinalized;
    result.completed = state.runCompleted && state.phase == GamePhase::Ending;
    result.scoreFormulaVersion = config.formulaVersion;
    result.finalScore = calculateScore(content, state, config);
    result.completionDurationMs = state.runFinalized ? state.completionDurationMs : 0;
    result.endingId = state.currentEndingId;
    result.accusedSuspectId = state.accusedSuspectId;
    result.accusationCorrect = state.accusationCorrect;
    result.discoveredCluesCount = static_cast<int>(state.discoveredEvidence.size());
    result.discoveredClueIds = state.discoveredEvidence;
    result.visitedLocationsCount = static_cast<int>(state.visitedLocations.size());
    const EndingDef* ending =
        state.currentEndingId.empty() ? nullptr : content.findEnding(state.currentEndingId);
    const bool solvedEnding = (ending != nullptr) && ending->countsAsSolved;
    result.speedrunEligible =
        state.runFinalized && solvedEnding && isSpeedrunEligible(state, state.completionDurationMs);
    return result;
}

void ScoreManager::writeResultJson(JsonWriter& json, const FinalRunResult& result) const {
    json.beginObject();
    json.key("finalized").value(result.finalized);
    json.key("completed").value(result.completed);
    json.key("finalScore").value(result.finalScore);
    json.key("scoreFormulaVersion").value(result.scoreFormulaVersion);
    json.key("completionDurationMs").value(result.completionDurationMs);
    if (result.endingId.empty()) {
        json.key("endingId").nullValue();
    } else {
        json.key("endingId").value(result.endingId);
    }
    if (result.accusedSuspectId.empty()) {
        json.key("accusedSuspectId").nullValue();
    } else {
        json.key("accusedSuspectId").value(result.accusedSuspectId);
    }
    json.key("accusationCorrect").value(result.accusationCorrect);
    json.key("discoveredCluesCount").value(result.discoveredCluesCount);
    json.key("discoveredClueIds").beginArray();
    for (const std::string& id : result.discoveredClueIds) {
        json.value(id);
    }
    json.endArray();
    json.key("visitedLocationsCount").value(result.visitedLocationsCount);
    json.key("speedrunEligible").value(result.speedrunEligible);
    json.endObject();
}

std::string ScoreManager::serializeResultJson(const FinalRunResult& result) const {
    JsonWriter json;
    writeResultJson(json, result);
    if (!json.isComplete()) {
        return "{\"error\":\"Failed to serialize run result.\"}";
    }
    return json.str();
}

} // namespace deadair
