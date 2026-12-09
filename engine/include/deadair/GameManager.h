#pragma once

// GameManager is the single entry point ("facade") to the DEAD AIR engine.
//
// Both the native CLI/tests and the future WebAssembly bindings talk only to
// GameManager. It owns the immutable ContentLibrary, the single authoritative
// GameState, and the stateless managers that operate on them.
//
// Hosts send string-ID commands and read back a JSON view snapshot via
// getView(). All gameplay logic (choice availability, evidence discovery,
// condition checks, and story progression) lives strictly in C++.

#include "deadair/CharacterManager.h"
#include "deadair/ContentLibrary.h"
#include "deadair/DecisionManager.h"
#include "deadair/DialogueManager.h"
#include "deadair/EndingManager.h"
#include "deadair/EvidenceManager.h"
#include "deadair/GameState.h"
#include "deadair/LocationManager.h"
#include "deadair/SaveSerializer.h"
#include "deadair/ScoreManager.h"
#include "deadair/StoryManager.h"
#include "deadair/StoryValidator.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

class GameManager {
public:
    // Creates an engine using the default ContentLibrary (empty until M6).
    GameManager();

    // Creates an engine with a caller-supplied ContentLibrary (e.g. prototype
    // content or test fixtures).
    explicit GameManager(ContentLibrary content);

    // ----- Player commands (event-driven, string IDs) -----------------------
    Result newGame();
    Result advance();
    Result choose(const std::string& choiceId);
    Result travelTo(const std::string& locationId);
    Result interrogate(const std::string& characterId);
    Result inspectEvidence(const std::string& evidenceId);
    Result openAccusation();
    Result accuse(const std::string& suspectId);

    // Finalizes a completed run using host-supplied elapsed time (ms).
    // The engine never reads the system clock directly.
    Result finalizeRun(long long elapsedMilliseconds);

    // ----- Save & Restore (opaque versioned C++ payload) --------------------
    Result exportSave(std::string& outSaveData) const;
    Result importSave(const std::string& saveData);

    // ----- Read-only queries ------------------------------------------------

    // Returns a valid JSON snapshot describing the current state for any host.
    std::string getView() const;

    // Returns the structured final run result (finalized == true after finalizeRun).
    FinalRunResult getFinalResult() const;

    // Returns a JSON serialization of getFinalResult() (never exposes secret solution).
    std::string getRunSummary() const;

    void setScoreConfig(ScoreConfig config);
    const ScoreConfig& scoreConfig() const { return m_scoreConfig; }

    GamePhase phase() const { return m_state.phase; }
    bool isStarted() const { return m_state.started; }
    const GameState& state() const { return m_state; }
    const Result& lastResult() const { return m_lastResult; }
    const std::string& getLastError() const { return m_lastResult.message; }
    std::string getLastErrorCode() const { return toString(m_lastResult.code); }
    std::string getVersion() const;
    std::string getContentVersion() const;
    int getSaveFormatVersion() const;

    const ContentLibrary& content() const { return m_content; }

    // Convenience read-only queries (computed by C++ managers, not hosts).
    const DialogueNodeDef* getCurrentDialogueNode() const;
    std::vector<std::string> getCurrentDialogueChunks() const;
    std::vector<const ChoiceDef*> getAvailableChoices() const;
    bool canAdvance() const;
    std::vector<const ClueDef*> getDiscoveredEvidence() const;
    std::vector<const ClueDef*> getAvailableEvidenceAtCurrentLocation() const;
    std::vector<const CharacterDef*> getCharactersAtCurrentLocation() const;
    std::vector<const CharacterDef*> getAvailableSuspects() const;
    bool isAccusationAvailable() const;
    bool hasFlag(const std::string& flagId) const;

private:
    Result recordResult(Result result);

    ContentLibrary m_content;
    GameState m_state;
    ScoreConfig m_scoreConfig;

    EvidenceManager m_evidenceManager;
    CharacterManager m_characterManager;
    LocationManager m_locationManager;
    DecisionManager m_decisionManager;
    DialogueManager m_dialogueManager;
    StoryManager m_storyManager;
    StoryValidator m_validator;
    EndingManager m_endingManager;
    ScoreManager m_scoreManager;
    SaveSerializer m_saveSerializer;

    Result m_lastResult = Result::success();
};

} // namespace deadair
