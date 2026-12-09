#include "deadair/DecisionManager.h"

#include "deadair/CharacterManager.h"
#include "deadair/EvidenceManager.h"
#include "deadair/LocationManager.h"

#include <algorithm>

namespace deadair {

bool DecisionManager::hasFlag(const GameState& state, const std::string& flagId) const {
    const auto it = state.flags.find(flagId);
    return it != state.flags.end() && it->second;
}

void DecisionManager::recordDecision(GameState& state, const std::string& decisionKey) const {
    if (!decisionKey.empty()) {
        state.decisionLog.push_back(decisionKey);
    }
}

bool DecisionManager::evaluateCondition(const GameState& state, const Condition& condition) const {
    EvidenceManager evidence;
    LocationManager locations;
    CharacterManager characters;

    switch (condition.type) {
    case ConditionType::HasClue:
        return evidence.hasDiscovered(state, condition.id);
    case ConditionType::LacksClue:
        return !evidence.hasDiscovered(state, condition.id);
    case ConditionType::FlagSet:
        return hasFlag(state, condition.id);
    case ConditionType::FlagNotSet:
        return !hasFlag(state, condition.id);
    case ConditionType::TrustAtLeast: {
        const auto it = state.characterTrust.find(condition.id);
        const int trust = (it != state.characterTrust.end()) ? it->second : 0;
        return trust >= condition.value;
    }
    case ConditionType::VisitedLocation:
        return locations.hasVisited(state, condition.id);
    case ConditionType::InterrogatedCharacter:
        return characters.hasInterrogated(state, condition.id);
    case ConditionType::NotInterrogatedCharacter:
        return !characters.hasInterrogated(state, condition.id);
    }
    return false; // unreachable for valid enum values
}

bool DecisionManager::evaluateConditions(const GameState& state,
                                         const std::vector<Condition>& conditions) const {
    for (const Condition& condition : conditions) {
        if (!evaluateCondition(state, condition)) {
            return false;
        }
    }
    return true;
}

Result DecisionManager::applyEffect(const ContentLibrary& content, GameState& state,
                                    const Effect& effect, std::string* requestedSceneId) const {
    EvidenceManager evidence;
    LocationManager locations;
    CharacterManager characters;

    switch (effect.type) {
    case EffectType::AddClue:
        return evidence.grantEvidence(content, state, effect.id);

    case EffectType::SetFlag:
        if (!isValidId(effect.id)) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Invalid flag ID '" + effect.id +
                                       "' (expected lower_snake_case).");
        }
        state.flags[effect.id] = true;
        return Result::success();

    case EffectType::ClearFlag:
        if (!isValidId(effect.id)) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Invalid flag ID '" + effect.id +
                                       "' (expected lower_snake_case).");
        }
        state.flags[effect.id] = false;
        return Result::success();

    case EffectType::ChangeTrust:
        if (!isValidId(effect.id)) {
            return Result::failure(ResultCode::InvalidArgument, "Invalid character ID '" +
                                                                    effect.id +
                                                                    "' in ChangeTrust effect.");
        }
        if (content.findCharacter(effect.id) == nullptr) {
            return Result::failure(ResultCode::UnknownId, "Unknown character ID '" + effect.id +
                                                              "' in ChangeTrust effect.");
        }
        state.characterTrust[effect.id] += effect.value;
        return Result::success();

    case EffectType::UnlockLocation:
        return locations.unlockLocation(content, state, effect.id);

    case EffectType::RevealSecret:
        if (!isValidId(effect.id)) {
            return Result::failure(ResultCode::InvalidArgument, "Invalid character ID '" +
                                                                    effect.id +
                                                                    "' in RevealSecret effect.");
        }
        if (content.findCharacter(effect.id) == nullptr) {
            return Result::failure(ResultCode::UnknownId, "Unknown character ID '" + effect.id +
                                                              "' in RevealSecret effect.");
        }
        if (std::find(state.revealedSecrets.begin(), state.revealedSecrets.end(), effect.id) ==
            state.revealedSecrets.end()) {
            state.revealedSecrets.push_back(effect.id);
        }
        return Result::success();

    case EffectType::MarkInterrogated:
        return characters.markInterrogated(content, state, effect.id);

    case EffectType::PlayCue:
        if (!isValidId(effect.id)) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Invalid audio cue ID '" + effect.id +
                                       "' (expected lower_snake_case).");
        }
        state.audioCues.push_back(effect.id);
        return Result::success();

    case EffectType::GoToScene: {
        if (!isValidId(effect.id)) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Invalid scene ID '" + effect.id + "' in GoToScene effect.");
        }
        const SceneDef* targetScene = content.findScene(effect.id);
        if (targetScene == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Unknown scene ID '" + effect.id + "' in GoToScene effect.");
        }
        if (requestedSceneId != nullptr) {
            *requestedSceneId = effect.id;
        } else {
            state.currentSceneId = targetScene->id;
            state.currentDialogueNodeId = targetScene->startNodeId;
            state.phase = GamePhase::Scene;
            state.sceneChanged = true;
            if (!targetScene->locationId.empty()) {
                state.currentLocationId = targetScene->locationId;
                locations.markVisited(state, targetScene->locationId);
            }
        }
        return Result::success();
    }
    }

    return Result::failure(ResultCode::InternalError, "Unhandled effect type.");
}

Result DecisionManager::applyEffects(const ContentLibrary& content, GameState& state,
                                     const std::vector<Effect>& effects,
                                     std::string* requestedSceneId) const {
    for (const Effect& effect : effects) {
        Result result = applyEffect(content, state, effect, requestedSceneId);
        if (!result.ok()) {
            return result;
        }
    }
    return Result::success();
}

} // namespace deadair
