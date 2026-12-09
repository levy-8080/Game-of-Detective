#pragma once

// GameState is the single authoritative record of player progress.
//
// Owned exclusively by GameManager: managers never keep their own separate
// copies of game progress. Instead, every manager reads from or updates this
// struct together with the immutable ContentLibrary.
//
// All collections use deterministic ordering:
//   * std::vector preserves chronological discovery / visit order.
//   * std::map preserves alphabetical key order across compilers and platforms.

#include "deadair/Types.h"

#include <map>
#include <string>
#include <vector>

namespace deadair {

struct GameState {
    bool started = false;
    GamePhase phase = GamePhase::NotStarted;

    std::string currentLocationId;
    std::string currentSceneId;
    std::string currentDialogueNodeId;
    std::string currentCharacterId;
    std::string currentEndingId;

    // Accusation and run-completion tracking (authoritative single source).
    std::string accusedSuspectId;
    bool accusationCorrect = false;
    bool runCompleted = false;
    bool runFinalized = false;
    long long completionDurationMs = 0;

    // Preserved in discovery / visit / interrogation order.
    std::vector<std::string> discoveredEvidence;
    std::vector<std::string> visitedLocations;
    std::vector<std::string> unlockedLocations;
    std::vector<std::string> interrogatedCharacters;
    std::vector<std::string> revealedSecrets;
    std::vector<std::string> decisionLog;

    // Deterministic alphabetical iteration order.
    std::map<std::string, bool> flags;
    std::map<std::string, int> characterTrust;

    // Per-command transient UI hints, cleared at the start of each command.
    bool sceneChanged = false;
    std::vector<std::string> newEvidence;
    std::vector<std::string> audioCues;

    // Resets every field back to its initial NotStarted state.
    void reset();

    // Clears per-command UI hints without modifying persistent progress.
    void clearTurnEvents();
};

} // namespace deadair
