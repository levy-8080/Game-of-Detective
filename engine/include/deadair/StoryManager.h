#pragma once

// StoryManager coordinates high-level story progression across locations,
// interrogations, and scene transitions while operating on the single shared
// GameState owned by GameManager.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>

namespace deadair {

class StoryManager {
public:
    // Resets state and initializes a new game from content.startLocationId()
    // (and content.startSceneId() if defined). Assumes content was validated.
    Result startStory(const ContentLibrary& content, GameState& state) const;

    // Enters a scene and follows any chained GoToScene effects safely.
    Result enterScene(const ContentLibrary& content, GameState& state,
                      const std::string& sceneId) const;

    // Moves to another location (valid in Investigation phase) and activates
    // its entry scene if one is configured.
    Result travelToLocation(const ContentLibrary& content, GameState& state,
                            const std::string& locationId) const;

    // Starts an interrogation with a character present at the current location.
    Result startCharacterDialogue(const ContentLibrary& content, GameState& state,
                                  const std::string& characterId) const;

    // Advances linear dialogue and processes any resulting scene transition.
    Result advanceDialogue(const ContentLibrary& content, GameState& state) const;

    // Processes a dialogue choice and any resulting scene transition.
    Result selectChoice(const ContentLibrary& content, GameState& state,
                        const std::string& choiceId) const;
};

} // namespace deadair
