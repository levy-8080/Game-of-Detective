#pragma once

// ScoreManager calculates the deterministic Best Detective score and evaluates
// Speedrun eligibility independently of each other.
//
// Architectural rule: the engine NEVER reads the system clock. Completion
// duration is supplied by the host (CLI std::chrono or browser timer) through
// GameManager::finalizeRun(elapsedMilliseconds).

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/JsonWriter.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

// Explicit version identifier for the provisional scoring rules so future
// leaderboards can distinguish runs scored under different rule versions.
constexpr const char* kDefaultScoreFormulaVersion = "1.0-provisional";

// Configurable scoring weights (provisional values — tunable without changing
// scoring logic).
struct ScoreConfig {
    std::string formulaVersion = kDefaultScoreFormulaVersion;
    int baseCompletionPoints = 100;
    int correctAccusationPoints = 500;
    int pointsPerClue = 50;
    int pointsPerVisitedLocation = 25;
    int pointsPerInterrogation = 30;
    int fullEvidenceBonus = 100;
    int fullExplorationBonus = 50;
};

// Structured final result exposed to native CLI, tests, JS frontend, and the
// future online leaderboard. Never exposes internal case solution secrets.
struct FinalRunResult {
    bool finalized = false;
    bool completed = false;
    int finalScore = 0;
    std::string scoreFormulaVersion;
    long long completionDurationMs = 0;
    std::string endingId;
    std::string accusedSuspectId;
    bool accusationCorrect = false;
    int discoveredCluesCount = 0;
    std::vector<std::string> discoveredClueIds;
    int visitedLocationsCount = 0;
    bool speedrunEligible = false;
};

class ScoreManager {
public:
    // Validates host-supplied elapsed duration (negative durations are invalid).
    Result validateDuration(long long elapsedMilliseconds) const;

    // Calculates Best Detective score deterministically from GameState and
    // ContentLibrary. Completely independent of completion duration.
    int calculateScore(const ContentLibrary& content, const GameState& state,
                       const ScoreConfig& config = ScoreConfig{}) const;

    // Speedrun eligibility requires: completed state, correct final accusation,
    // valid ending & accused IDs, and strictly positive duration (> 0 ms).
    bool isSpeedrunEligible(const GameState& state, long long elapsedMilliseconds) const;

    // Builds the structured FinalRunResult from the authoritative GameState.
    FinalRunResult buildFinalResult(const ContentLibrary& content, const GameState& state,
                                    const ScoreConfig& config = ScoreConfig{}) const;

    void writeResultJson(JsonWriter& json, const FinalRunResult& result) const;
    std::string serializeResultJson(const FinalRunResult& result) const;
};

} // namespace deadair
