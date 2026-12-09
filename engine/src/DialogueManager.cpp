#include "deadair/DialogueManager.h"

#include "deadair/DecisionManager.h"
#include "deadair/TextChunker.h"

namespace deadair {

void DialogueManager::endDialogue(GameState& state) const {
    state.currentSceneId.clear();
    state.currentDialogueNodeId.clear();
    state.currentCharacterId.clear();
    state.phase = GamePhase::Investigation;
}

Result DialogueManager::enterNode(const ContentLibrary& content, GameState& state,
                                  const std::string& nodeId, std::string* requestedSceneId) const {
    const DialogueNodeDef* node = content.findDialogueNode(state.currentSceneId, nodeId);
    if (node == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown dialogue node '" + nodeId +
                                                          "' in scene '" + state.currentSceneId +
                                                          "'.");
    }

    state.currentDialogueNodeId = node->id;

    DecisionManager decisions;
    return decisions.applyEffects(content, state, node->onEnter, requestedSceneId);
}

Result DialogueManager::startDialogue(const ContentLibrary& content, GameState& state,
                                      const std::string& sceneId,
                                      std::string* requestedSceneId) const {
    if (!isValidId(sceneId)) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Invalid scene ID '" + sceneId + "' (expected lower_snake_case).");
    }

    const SceneDef* scene = content.findScene(sceneId);
    if (scene == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown scene ID '" + sceneId + "'.");
    }

    const DialogueNodeDef* startNode = content.findDialogueNode(scene->id, scene->startNodeId);
    if (startNode == nullptr) {
        return Result::failure(ResultCode::InvalidState, "Scene '" + sceneId +
                                                             "' has invalid start node '" +
                                                             scene->startNodeId + "'.");
    }

    state.currentSceneId = scene->id;
    state.phase = GamePhase::Scene;
    state.sceneChanged = true;

    return enterNode(content, state, startNode->id, requestedSceneId);
}

const DialogueNodeDef* DialogueManager::getCurrentNode(const ContentLibrary& content,
                                                       const GameState& state) const {
    if (state.phase != GamePhase::Scene || state.currentSceneId.empty() ||
        state.currentDialogueNodeId.empty()) {
        return nullptr;
    }
    return content.findDialogueNode(state.currentSceneId, state.currentDialogueNodeId);
}

std::vector<std::string> DialogueManager::getCurrentChunks(const ContentLibrary& content,
                                                           const GameState& state) const {
    const DialogueNodeDef* node = getCurrentNode(content, state);
    if (node == nullptr) {
        return {};
    }
    return chunkText(node->text);
}

bool DialogueManager::isChoiceAvailable(const GameState& state, const ChoiceDef& choice) const {
    DecisionManager decisions;
    return decisions.evaluateConditions(state, choice.conditions);
}

std::vector<const ChoiceDef*> DialogueManager::getAvailableChoices(const ContentLibrary& content,
                                                                   const GameState& state) const {
    std::vector<const ChoiceDef*> available;
    const DialogueNodeDef* node = getCurrentNode(content, state);
    if (node == nullptr) {
        return available;
    }
    for (const ChoiceDef& choice : node->choices) {
        if (isChoiceAvailable(state, choice)) {
            available.push_back(&choice);
        }
    }
    return available;
}

bool DialogueManager::canAdvance(const ContentLibrary& content, const GameState& state) const {
    const DialogueNodeDef* node = getCurrentNode(content, state);
    if (node == nullptr) {
        return false;
    }
    return getAvailableChoices(content, state).empty();
}

Result DialogueManager::advance(const ContentLibrary& content, GameState& state,
                                std::string* requestedSceneId) const {
    if (state.phase != GamePhase::Scene) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot advance: no dialogue scene is currently active.");
    }

    const DialogueNodeDef* node = getCurrentNode(content, state);
    if (node == nullptr) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot advance: current dialogue node is missing.");
    }

    if (!getAvailableChoices(content, state).empty()) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot advance: select an available dialogue choice instead.");
    }

    if (node->nextNodeId.empty()) {
        endDialogue(state);
        return Result::success();
    }

    return enterNode(content, state, node->nextNodeId, requestedSceneId);
}

Result DialogueManager::choose(const ContentLibrary& content, GameState& state,
                               const std::string& choiceId, std::string* requestedSceneId) const {
    if (!isValidId(choiceId)) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Invalid choice ID '" + choiceId + "' (expected lower_snake_case).");
    }

    if (state.phase != GamePhase::Scene) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot choose: no dialogue scene is currently active.");
    }

    const DialogueNodeDef* node = getCurrentNode(content, state);
    if (node == nullptr) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot choose: current dialogue node is missing.");
    }

    const ChoiceDef* matched = nullptr;
    for (const ChoiceDef& candidate : node->choices) {
        if (candidate.id == choiceId) {
            matched = &candidate;
            break;
        }
    }

    if (matched == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown choice ID '" + choiceId +
                                                          "' on dialogue node '" + node->id + "'.");
    }

    if (!isChoiceAvailable(state, *matched)) {
        return Result::failure(ResultCode::NotAvailable,
                               "Choice '" + choiceId +
                                   "' is locked because its requirements are not met.");
    }

    DecisionManager decisions;
    decisions.recordDecision(state, state.currentSceneId + ":" + node->id + ":" + matched->id);

    std::string pendingScene;
    Result effectResult = decisions.applyEffects(content, state, matched->effects, &pendingScene);
    if (!effectResult.ok()) {
        return effectResult;
    }

    if (!pendingScene.empty()) {
        if (requestedSceneId != nullptr) {
            *requestedSceneId = pendingScene;
        }
        return Result::success();
    }

    if (matched->nextNodeId.empty()) {
        endDialogue(state);
        return Result::success();
    }

    return enterNode(content, state, matched->nextNodeId, requestedSceneId);
}

} // namespace deadair
