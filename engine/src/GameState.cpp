#include "deadair/GameState.h"

namespace deadair {

void GameState::reset() {
    started = false;
    phase = GamePhase::NotStarted;

    currentLocationId.clear();
    currentSceneId.clear();
    currentDialogueNodeId.clear();
    currentCharacterId.clear();
    currentEndingId.clear();

    accusedSuspectId.clear();
    accusationCorrect = false;
    runCompleted = false;
    runFinalized = false;
    completionDurationMs = 0;

    discoveredEvidence.clear();
    visitedLocations.clear();
    unlockedLocations.clear();
    interrogatedCharacters.clear();
    revealedSecrets.clear();
    decisionLog.clear();

    flags.clear();
    characterTrust.clear();

    clearTurnEvents();
}

void GameState::clearTurnEvents() {
    sceneChanged = false;
    newEvidence.clear();
    audioCues.clear();
}

} // namespace deadair
