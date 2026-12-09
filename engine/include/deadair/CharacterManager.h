#pragma once

// CharacterManager looks up character definitions, checks presence at the
// current location, starts interrogations, and tracks interrogated characters
// inside the shared GameState.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

class CharacterManager {
public:
    const CharacterDef* findCharacter(const ContentLibrary& content,
                                      const std::string& characterId) const;

    bool isAvailableAtCurrentLocation(const ContentLibrary& content, const GameState& state,
                                      const std::string& characterId) const;

    std::vector<const CharacterDef*> getCharactersAtLocation(const ContentLibrary& content,
                                                             const std::string& locationId) const;

    bool hasInterrogated(const GameState& state, const std::string& characterId) const;

    Result markInterrogated(const ContentLibrary& content, GameState& state,
                            const std::string& characterId) const;

    // Validates that the character exists, is present at the current location,
    // and has an interrogation dialogue scene. Records interrogation state and
    // sets state.currentCharacterId.
    Result startInterrogation(const ContentLibrary& content, GameState& state,
                              const std::string& characterId) const;
};

} // namespace deadair
