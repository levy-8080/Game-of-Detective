#include "deadair/StoryManager.h"

#include "deadair/CharacterManager.h"
#include "deadair/DialogueManager.h"
#include "deadair/LocationManager.h"

namespace deadair {

namespace {

// Prevents infinite loops if malformed scenes chain GoToScene in a cycle.
constexpr int kMaxSceneTransitionDepth = 8;

} // namespace

Result StoryManager::enterScene(const ContentLibrary& content, GameState& state,
                                const std::string& sceneId) const {
    DialogueManager dialogue;
    LocationManager locations;

    std::string targetSceneId = sceneId;
    for (int depth = 0; depth < kMaxSceneTransitionDepth; ++depth) {
        const SceneDef* scene = content.findScene(targetSceneId);
        if (scene == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Unknown scene ID '" + targetSceneId + "'.");
        }

        if (!scene->locationId.empty()) {
            state.currentLocationId = scene->locationId;
            locations.markVisited(state, scene->locationId);
        }

        std::string nextSceneId;
        Result result = dialogue.startDialogue(content, state, targetSceneId, &nextSceneId);
        if (!result.ok()) {
            return result;
        }
        if (nextSceneId.empty()) {
            return Result::success();
        }
        targetSceneId = nextSceneId;
    }

    return Result::failure(ResultCode::InternalError,
                           "Exceeded maximum chained scene transition depth.");
}

Result StoryManager::startStory(const ContentLibrary& content, GameState& state) const {
    LocationManager locations;

    state.reset();
    locations.initializeUnlockedLocations(content, state);

    const std::string& startLocId = content.startLocationId();
    const LocationDef* startLoc = content.findLocation(startLocId);
    if (startLoc == nullptr) {
        return Result::failure(ResultCode::InvalidState, "Cannot start story: starting location '" +
                                                             startLocId + "' does not exist.");
    }

    // Ensure the starting location is always unlocked and recorded as visited.
    Result unlockRes = locations.unlockLocation(content, state, startLocId);
    if (!unlockRes.ok()) {
        return unlockRes;
    }

    state.started = true;
    state.currentLocationId = startLocId;
    locations.markVisited(state, startLocId);
    state.sceneChanged = true;

    if (!content.startSceneId().empty()) {
        return enterScene(content, state, content.startSceneId());
    }

    if (!startLoc->entrySceneId.empty()) {
        return enterScene(content, state, startLoc->entrySceneId);
    }

    state.phase = GamePhase::Investigation;
    return Result::success();
}

Result StoryManager::travelToLocation(const ContentLibrary& content, GameState& state,
                                      const std::string& locationId) const {
    if (!state.started) {
        return Result::failure(ResultCode::InvalidState,
                               "Game has not started. Call newGame() first.");
    }
    if (state.phase != GamePhase::Investigation) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot travel right now; finish the current scene first.");
    }

    LocationManager locations;
    Result travelRes = locations.travelTo(content, state, locationId);
    if (!travelRes.ok()) {
        return travelRes;
    }

    const LocationDef* destination = content.findLocation(locationId);
    if (destination != nullptr && !destination->entrySceneId.empty()) {
        return enterScene(content, state, destination->entrySceneId);
    }

    state.phase = GamePhase::Investigation;
    return Result::success();
}

Result StoryManager::startCharacterDialogue(const ContentLibrary& content, GameState& state,
                                            const std::string& characterId) const {
    if (!state.started) {
        return Result::failure(ResultCode::InvalidState,
                               "Game has not started. Call newGame() first.");
    }
    if (state.phase != GamePhase::Investigation) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot start an interrogation right now; finish the current scene "
                               "first.");
    }

    CharacterManager characters;
    Result startRes = characters.startInterrogation(content, state, characterId);
    if (!startRes.ok()) {
        return startRes;
    }

    const CharacterDef* character = content.findCharacter(characterId);
    return enterScene(content, state, character->dialogueSceneId);
}

Result StoryManager::advanceDialogue(const ContentLibrary& content, GameState& state) const {
    if (!state.started) {
        return Result::failure(ResultCode::InvalidState,
                               "Game has not started. Call newGame() first.");
    }

    DialogueManager dialogue;
    std::string nextSceneId;
    Result result = dialogue.advance(content, state, &nextSceneId);
    if (!result.ok()) {
        return result;
    }
    if (!nextSceneId.empty()) {
        return enterScene(content, state, nextSceneId);
    }
    return Result::success();
}

Result StoryManager::selectChoice(const ContentLibrary& content, GameState& state,
                                  const std::string& choiceId) const {
    if (!state.started) {
        return Result::failure(ResultCode::InvalidState,
                               "Game has not started. Call newGame() first.");
    }

    DialogueManager dialogue;
    std::string nextSceneId;
    Result result = dialogue.choose(content, state, choiceId, &nextSceneId);
    if (!result.ok()) {
        return result;
    }
    if (!nextSceneId.empty()) {
        return enterScene(content, state, nextSceneId);
    }
    return Result::success();
}

} // namespace deadair
