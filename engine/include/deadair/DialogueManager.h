#pragma once

// DialogueManager drives dialogue scenes node by node, evaluates conditional
// choices via DecisionManager, applies choice and node effects, and splits the
// current dialogue text into ~4-word chunks via TextChunker.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

class DialogueManager {
public:
    // Begins dialogue at scene.startNodeId and applies that node's onEnter
    // effects. Sets state.phase = GamePhase::Scene.
    Result startDialogue(const ContentLibrary& content, GameState& state,
                         const std::string& sceneId, std::string* requestedSceneId = nullptr) const;

    const DialogueNodeDef* getCurrentNode(const ContentLibrary& content,
                                          const GameState& state) const;

    // Splits the current node's dialogue text into ~4-word groups.
    std::vector<std::string> getCurrentChunks(const ContentLibrary& content,
                                              const GameState& state) const;

    bool isChoiceAvailable(const GameState& state, const ChoiceDef& choice) const;

    // Returns only the choices on the current node whose conditions pass.
    std::vector<const ChoiceDef*> getAvailableChoices(const ContentLibrary& content,
                                                      const GameState& state) const;

    // True when the player can call advance() (in Scene phase, no choices).
    bool canAdvance(const ContentLibrary& content, const GameState& state) const;

    // Advances a linear dialogue node to nextNodeId (or ends the scene if
    // nextNodeId is empty). Rejected if choices are currently available.
    Result advance(const ContentLibrary& content, GameState& state,
                   std::string* requestedSceneId = nullptr) const;

    // Selects a choice on the current node, validates availability, records
    // the decision, applies effects, and moves to choice.nextNodeId (or ends
    // the scene if empty).
    Result choose(const ContentLibrary& content, GameState& state, const std::string& choiceId,
                  std::string* requestedSceneId = nullptr) const;

private:
    Result enterNode(const ContentLibrary& content, GameState& state, const std::string& nodeId,
                     std::string* requestedSceneId) const;
    void endDialogue(GameState& state) const;
};

} // namespace deadair
