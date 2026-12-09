#include "deadair/GameManager.h"

#include "deadair/ContentRegistry.h"
#include "deadair/JsonWriter.h"
#include "deadair/Version.h"

#include <utility>

namespace deadair {

namespace {

bool choiceHasClueCondition(const ChoiceDef& choice) {
    for (const Condition& condition : choice.conditions) {
        if (condition.type == ConditionType::HasClue) {
            return true;
        }
    }
    return false;
}

} // namespace

GameManager::GameManager() : m_content(buildDefaultContent()) {}

GameManager::GameManager(ContentLibrary content) : m_content(std::move(content)) {}

Result GameManager::recordResult(Result result) {
    m_lastResult = std::move(result);
    return m_lastResult;
}

Result GameManager::newGame() {
    // Always validate content integrity before starting a new session.
    ValidationReport validation = m_validator.validate(m_content);
    if (!validation.ok()) {
        m_state.reset();
        return recordResult(validation.toResult());
    }

    return recordResult(m_storyManager.startStory(m_content, m_state));
}

Result GameManager::advance() {
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    m_state.clearTurnEvents();
    return recordResult(m_storyManager.advanceDialogue(m_content, m_state));
}

Result GameManager::choose(const std::string& choiceId) {
    if (!isValidId(choiceId)) {
        return recordResult(
            Result::failure(ResultCode::InvalidArgument,
                            "Invalid choice ID '" + choiceId + "' (expected lower_snake_case)."));
    }
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    m_state.clearTurnEvents();
    return recordResult(m_storyManager.selectChoice(m_content, m_state, choiceId));
}

Result GameManager::travelTo(const std::string& locationId) {
    if (!isValidId(locationId)) {
        return recordResult(
            Result::failure(ResultCode::InvalidArgument, "Invalid location ID '" + locationId +
                                                             "' (expected lower_snake_case)."));
    }
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    m_state.clearTurnEvents();
    return recordResult(m_storyManager.travelToLocation(m_content, m_state, locationId));
}

Result GameManager::interrogate(const std::string& characterId) {
    if (!isValidId(characterId)) {
        return recordResult(
            Result::failure(ResultCode::InvalidArgument, "Invalid character ID '" + characterId +
                                                             "' (expected lower_snake_case)."));
    }
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    m_state.clearTurnEvents();
    return recordResult(m_storyManager.startCharacterDialogue(m_content, m_state, characterId));
}

Result GameManager::inspectEvidence(const std::string& evidenceId) {
    if (!isValidId(evidenceId)) {
        return recordResult(
            Result::failure(ResultCode::InvalidArgument, "Invalid evidence ID '" + evidenceId +
                                                             "' (expected lower_snake_case)."));
    }
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    if (m_state.phase != GamePhase::Investigation) {
        return recordResult(
            Result::failure(ResultCode::InvalidState,
                            "Cannot inspect evidence right now; finish the current scene first."));
    }
    m_state.clearTurnEvents();
    return recordResult(m_evidenceManager.discover(m_content, m_state, evidenceId));
}

Result GameManager::openAccusation() {
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    if (m_state.runCompleted || m_state.phase == GamePhase::Ending) {
        return recordResult(Result::failure(
            ResultCode::InvalidState, "Cannot open accusation after the investigation has ended."));
    }
    if (m_state.phase == GamePhase::Accusation) {
        return recordResult(
            Result::failure(ResultCode::InvalidState, "Already in the accusation phase."));
    }
    if (m_state.phase != GamePhase::Investigation) {
        return recordResult(
            Result::failure(ResultCode::InvalidState,
                            "Cannot open accusation right now; finish the current scene first."));
    }
    if (!m_content.hasCaseSolution()) {
        return recordResult(Result::failure(
            ResultCode::InvalidState, "Cannot open accusation: no case solution is configured."));
    }
    if (getAvailableSuspects().empty()) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Cannot open accusation: no suspects are available."));
    }

    const CaseSolutionDef& solution = m_content.caseSolution();
    const int discoveredClues = static_cast<int>(m_state.discoveredEvidence.size());
    if (discoveredClues < solution.minCluesToOpenAccusation) {
        return recordResult(Result::failure(ResultCode::NotAvailable,
                                            "Accusation is not yet available: discover at least " +
                                                std::to_string(solution.minCluesToOpenAccusation) +
                                                " clue(s) first."));
    }
    if (!m_decisionManager.evaluateConditions(m_state, solution.openConditions)) {
        return recordResult(Result::failure(
            ResultCode::NotAvailable,
            "Accusation is not yet available: required investigation leads are incomplete."));
    }

    m_state.clearTurnEvents();
    m_state.currentSceneId.clear();
    m_state.currentDialogueNodeId.clear();
    m_state.currentCharacterId.clear();
    m_state.phase = GamePhase::Accusation;
    m_state.sceneChanged = true;
    return recordResult(Result::success());
}

Result GameManager::accuse(const std::string& suspectId) {
    if (!isValidId(suspectId)) {
        return recordResult(
            Result::failure(ResultCode::InvalidArgument,
                            "Invalid suspect ID '" + suspectId + "' (expected lower_snake_case)."));
    }
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    if (m_state.runCompleted || m_state.phase == GamePhase::Ending) {
        return recordResult(
            Result::failure(ResultCode::InvalidState,
                            "Cannot make another accusation after the investigation has ended."));
    }
    if (m_state.phase != GamePhase::Accusation) {
        return recordResult(Result::failure(
            ResultCode::InvalidState, "Accusation is only allowed in the accusation phase. Call "
                                      "openAccusation() first."));
    }
    if (!m_content.hasCaseSolution()) {
        return recordResult(
            Result::failure(ResultCode::InvalidState,
                            "Cannot evaluate accusation: no case solution is configured."));
    }

    const CharacterDef* suspect = m_characterManager.findCharacter(m_content, suspectId);
    if (suspect == nullptr) {
        return recordResult(
            Result::failure(ResultCode::UnknownId, "Unknown suspect ID '" + suspectId + "'."));
    }
    if (!suspect->isSuspect) {
        return recordResult(Result::failure(ResultCode::NotAvailable,
                                            "Character '" + suspectId +
                                                "' is not an available accusation target."));
    }

    const bool correct = (suspectId == m_content.caseSolution().correctSuspectId);

    std::string endingId;
    Result evalResult = m_endingManager.evaluate(m_content, m_state, suspectId, correct, endingId);
    if (!evalResult.ok()) {
        return recordResult(evalResult);
    }

    m_state.clearTurnEvents();
    m_state.accusedSuspectId = suspectId;
    m_state.accusationCorrect = correct;
    m_state.currentEndingId = endingId;
    m_state.phase = GamePhase::Ending;
    m_state.runCompleted = true;
    m_state.runFinalized = false;
    m_state.completionDurationMs = 0;
    m_state.sceneChanged = true;
    return recordResult(Result::success());
}

Result GameManager::finalizeRun(long long elapsedMilliseconds) {
    if (!m_state.started) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Game has not started. Call newGame() first."));
    }
    if (!m_state.runCompleted || m_state.phase != GamePhase::Ending) {
        return recordResult(Result::failure(ResultCode::InvalidState,
                                            "Cannot finalize run before an ending is reached."));
    }
    if (m_state.runFinalized) {
        return recordResult(
            Result::failure(ResultCode::InvalidState, "Run has already been finalized."));
    }

    Result durationCheck = m_scoreManager.validateDuration(elapsedMilliseconds);
    if (!durationCheck.ok()) {
        return recordResult(durationCheck);
    }

    m_state.clearTurnEvents();
    m_state.completionDurationMs = elapsedMilliseconds;
    m_state.runFinalized = true;
    return recordResult(Result::success());
}

Result GameManager::exportSave(std::string& outSaveData) const {
    return m_saveSerializer.serialize(m_content, m_state, outSaveData);
}

Result GameManager::importSave(const std::string& saveData) {
    ValidationReport validation = m_validator.validate(m_content);
    if (!validation.ok()) {
        return recordResult(validation.toResult());
    }

    GameState restored;
    Result res = m_saveSerializer.deserialize(m_content, saveData, restored);
    if (!res.ok()) {
        return recordResult(res);
    }

    m_state = std::move(restored);
    return recordResult(Result::success());
}

FinalRunResult GameManager::getFinalResult() const {
    return m_scoreManager.buildFinalResult(m_content, m_state, m_scoreConfig);
}

std::string GameManager::getRunSummary() const {
    return m_scoreManager.serializeResultJson(getFinalResult());
}

void GameManager::setScoreConfig(ScoreConfig config) {
    m_scoreConfig = std::move(config);
}

const DialogueNodeDef* GameManager::getCurrentDialogueNode() const {
    return m_dialogueManager.getCurrentNode(m_content, m_state);
}

std::vector<std::string> GameManager::getCurrentDialogueChunks() const {
    return m_dialogueManager.getCurrentChunks(m_content, m_state);
}

std::vector<const ChoiceDef*> GameManager::getAvailableChoices() const {
    return m_dialogueManager.getAvailableChoices(m_content, m_state);
}

bool GameManager::canAdvance() const {
    return m_dialogueManager.canAdvance(m_content, m_state);
}

std::vector<const ClueDef*> GameManager::getDiscoveredEvidence() const {
    return m_evidenceManager.getDiscovered(m_content, m_state);
}

std::vector<const ClueDef*> GameManager::getAvailableEvidenceAtCurrentLocation() const {
    if (!m_state.started || m_state.currentLocationId.empty()) {
        return {};
    }
    return m_evidenceManager.getAvailableAtLocation(m_content, m_state, m_state.currentLocationId);
}

std::vector<const CharacterDef*> GameManager::getCharactersAtCurrentLocation() const {
    if (!m_state.started || m_state.currentLocationId.empty()) {
        return {};
    }
    return m_characterManager.getCharactersAtLocation(m_content, m_state.currentLocationId);
}

std::vector<const CharacterDef*> GameManager::getAvailableSuspects() const {
    std::vector<const CharacterDef*> suspects;
    for (const CharacterDef& ch : m_content.characters()) {
        if (ch.isSuspect) {
            suspects.push_back(&ch);
        }
    }
    return suspects;
}

bool GameManager::isAccusationAvailable() const {
    if (!m_state.started || m_state.runCompleted || m_state.phase != GamePhase::Investigation) {
        return false;
    }
    if (!m_content.hasCaseSolution() || getAvailableSuspects().empty()) {
        return false;
    }
    const CaseSolutionDef& solution = m_content.caseSolution();
    const int discoveredClues = static_cast<int>(m_state.discoveredEvidence.size());
    if (discoveredClues < solution.minCluesToOpenAccusation) {
        return false;
    }
    return m_decisionManager.evaluateConditions(m_state, solution.openConditions);
}

bool GameManager::hasFlag(const std::string& flagId) const {
    return m_decisionManager.hasFlag(m_state, flagId);
}

std::string GameManager::getView() const {
    JsonWriter json;
    json.beginObject();
    json.key("apiVersion").value(kViewSchemaVersion);
    json.key("engineVersion").value(kEngineVersion);
    json.key("contentVersion").value(m_content.contentVersion());
    json.key("saveFormatVersion").value(kSaveFormatVersion);
    json.key("started").value(m_state.started);
    json.key("phase").value(toString(m_state.phase));

    // Current location.
    const LocationDef* currentLoc =
        m_state.currentLocationId.empty()
            ? nullptr
            : m_locationManager.findLocation(m_content, m_state.currentLocationId);
    if (currentLoc == nullptr) {
        json.key("currentLocation").nullValue();
    } else {
        json.key("currentLocation").beginObject();
        json.key("id").value(currentLoc->id);
        json.key("name").value(currentLoc->name);
        json.key("background").value(currentLoc->backgroundId);
        json.key("description").value(currentLoc->description);
        json.endObject();
    }

    // Current scene.
    const SceneDef* currentScene =
        m_state.currentSceneId.empty() ? nullptr : m_content.findScene(m_state.currentSceneId);
    if (currentScene == nullptr) {
        json.key("scene").nullValue();
    } else {
        json.key("scene").beginObject();
        json.key("id").value(currentScene->id);
        json.key("locationId").value(currentScene->locationId);
        json.key("background").value(currentScene->backgroundId);
        json.key("changed").value(m_state.sceneChanged);
        json.endObject();
    }

    // Current character being interrogated (if any).
    const CharacterDef* currentChar =
        m_state.currentCharacterId.empty()
            ? nullptr
            : m_characterManager.findCharacter(m_content, m_state.currentCharacterId);
    if (currentChar == nullptr) {
        json.key("currentCharacter").nullValue();
    } else {
        json.key("currentCharacter").beginObject();
        json.key("id").value(currentChar->id);
        json.key("name").value(currentChar->name);
        json.key("role").value(currentChar->role);
        json.key("interrogated")
            .value(m_characterManager.hasInterrogated(m_state, currentChar->id));
        json.endObject();
    }

    // Current dialogue line and ~4-word chunks.
    const DialogueNodeDef* currentNode = m_dialogueManager.getCurrentNode(m_content, m_state);
    if (currentNode == nullptr) {
        json.key("line").nullValue();
    } else {
        const CharacterDef* speaker =
            currentNode->speakerId.empty()
                ? nullptr
                : m_characterManager.findCharacter(m_content, currentNode->speakerId);
        const std::string speakerName = (speaker != nullptr) ? speaker->name : "";
        const double voicePitch = (speaker != nullptr) ? speaker->voicePitch : 1.0;

        json.key("line").beginObject();
        json.key("nodeId").value(currentNode->id);
        json.key("speakerId").value(currentNode->speakerId);
        json.key("speakerName").value(speakerName);
        json.key("expression").value(currentNode->expression);
        json.key("voicePitch").value(voicePitch);
        json.key("text").value(currentNode->text);
        json.key("chunks").beginArray();
        for (const std::string& chunk : m_dialogueManager.getCurrentChunks(m_content, m_state)) {
            json.value(chunk);
        }
        json.endArray();
        json.endObject();
    }

    // Available choices (strictly filtered by C++ conditions).
    json.key("choices").beginArray();
    for (const ChoiceDef* choice : m_dialogueManager.getAvailableChoices(m_content, m_state)) {
        json.beginObject();
        json.key("id").value(choice->id);
        json.key("text").value(choice->text);
        json.key("unlockedByClue").value(choiceHasClueCondition(*choice));
        json.endObject();
    }
    json.endArray();

    json.key("canAdvance").value(m_dialogueManager.canAdvance(m_content, m_state));

    // All locations with unlock / visited / current status.
    json.key("locations").beginArray();
    if (m_state.started) {
        for (const LocationDef* loc : m_locationManager.getAllLocations(m_content)) {
            json.beginObject();
            json.key("id").value(loc->id);
            json.key("name").value(loc->name);
            json.key("unlocked").value(m_locationManager.isUnlocked(m_state, loc->id));
            json.key("visited").value(m_locationManager.hasVisited(m_state, loc->id));
            json.key("current").value(m_state.currentLocationId == loc->id);
            json.endObject();
        }
    }
    json.endArray();

    // Inspectable evidence hotspots at the current location.
    json.key("hotspots").beginArray();
    if (m_state.started && !m_state.currentLocationId.empty()) {
        for (const ClueDef* clue :
             m_evidenceManager.getEvidenceAtLocation(m_content, m_state.currentLocationId)) {
            json.beginObject();
            json.key("id").value(clue->id);
            json.key("name").value(clue->name);
            json.key("discovered").value(m_evidenceManager.hasDiscovered(m_state, clue->id));
            json.endObject();
        }
    }
    json.endArray();

    // Characters present at the current location.
    json.key("charactersPresent").beginArray();
    if (m_state.started && !m_state.currentLocationId.empty()) {
        for (const CharacterDef* ch :
             m_characterManager.getCharactersAtLocation(m_content, m_state.currentLocationId)) {
            json.beginObject();
            json.key("id").value(ch->id);
            json.key("name").value(ch->name);
            json.key("role").value(ch->role);
            json.key("interrogated").value(m_characterManager.hasInterrogated(m_state, ch->id));
            json.endObject();
        }
    }
    json.endArray();

    // Discovered evidence inventory.
    json.key("evidence").beginArray();
    for (const ClueDef* clue : m_evidenceManager.getDiscovered(m_content, m_state)) {
        json.beginObject();
        json.key("id").value(clue->id);
        json.key("name").value(clue->name);
        json.key("description").value(clue->description);
        json.key("locationId").value(clue->locationId);
        json.endObject();
    }
    json.endArray();

    json.key("newEvidence").beginArray();
    for (const std::string& id : m_state.newEvidence) {
        json.value(id);
    }
    json.endArray();

    json.key("visitedLocations").beginArray();
    for (const std::string& id : m_state.visitedLocations) {
        json.value(id);
    }
    json.endArray();

    json.key("interrogatedCharacters").beginArray();
    for (const std::string& id : m_state.interrogatedCharacters) {
        json.value(id);
    }
    json.endArray();

    json.key("flags").beginObject();
    for (const auto& entry : m_state.flags) {
        json.key(entry.first).value(entry.second);
    }
    json.endObject();

    json.key("audioCues").beginArray();
    for (const std::string& cue : m_state.audioCues) {
        json.value(cue);
    }
    json.endArray();

    json.key("accusationAvailable").value(isAccusationAvailable());

    json.key("availableSuspects").beginArray();
    if (m_state.started) {
        for (const CharacterDef* suspect : getAvailableSuspects()) {
            json.beginObject();
            json.key("id").value(suspect->id);
            json.key("name").value(suspect->name);
            json.key("role").value(suspect->role);
            json.endObject();
        }
    }
    json.endArray();

    if (m_state.accusedSuspectId.empty()) {
        json.key("accusation").nullValue();
    } else {
        json.key("accusation").beginObject();
        json.key("accusedSuspectId").value(m_state.accusedSuspectId);
        json.key("correct").value(m_state.accusationCorrect);
        json.endObject();
    }

    json.key("runCompleted").value(m_state.runCompleted);
    json.key("runFinalized").value(m_state.runFinalized);

    if (m_state.currentEndingId.empty()) {
        json.key("ending").nullValue();
    } else {
        const EndingDef* ending = m_content.findEnding(m_state.currentEndingId);
        if (ending == nullptr) {
            json.key("ending").nullValue();
        } else {
            json.key("ending").beginObject();
            json.key("id").value(ending->id);
            json.key("title").value(ending->title);
            json.key("description").value(ending->description);
            json.endObject();
        }
    }

    if (m_state.runFinalized) {
        const FinalRunResult finalResult = getFinalResult();
        json.key("finalScore").value(finalResult.finalScore);
        json.key("completionDurationMs").value(finalResult.completionDurationMs);
        json.key("speedrunEligible").value(finalResult.speedrunEligible);
        json.key("finalResult");
        m_scoreManager.writeResultJson(json, finalResult);
    } else {
        json.key("finalScore").nullValue();
        json.key("completionDurationMs").nullValue();
        json.key("speedrunEligible").value(false);
        json.key("finalResult").nullValue();
    }

    if (m_lastResult.ok()) {
        json.key("error").nullValue();
    } else {
        json.key("error").beginObject();
        json.key("code").value(toString(m_lastResult.code));
        json.key("message").value(m_lastResult.message);
        json.endObject();
    }

    json.endObject();

    if (!json.isComplete()) {
        return "{\"apiVersion\":1,\"error\":{\"code\":\"internal_error\","
               "\"message\":\"Failed to serialize view snapshot.\"}}";
    }
    return json.str();
}

std::string GameManager::getVersion() const {
    return kEngineVersion;
}

std::string GameManager::getContentVersion() const {
    return m_content.contentVersion();
}

int GameManager::getSaveFormatVersion() const {
    return kSaveFormatVersion;
}

} // namespace deadair
