#include "deadair/CharacterManager.h"

#include <algorithm>

namespace deadair {

const CharacterDef* CharacterManager::findCharacter(const ContentLibrary& content,
                                                    const std::string& characterId) const {
    return content.findCharacter(characterId);
}

bool CharacterManager::isAvailableAtCurrentLocation(const ContentLibrary& content,
                                                    const GameState& state,
                                                    const std::string& characterId) const {
    const CharacterDef* character = content.findCharacter(characterId);
    if (character == nullptr || character->locationId.empty()) {
        return false;
    }
    return character->locationId == state.currentLocationId;
}

std::vector<const CharacterDef*>
CharacterManager::getCharactersAtLocation(const ContentLibrary& content,
                                          const std::string& locationId) const {
    std::vector<const CharacterDef*> result;
    for (const CharacterDef& character : content.characters()) {
        if (!character.locationId.empty() && character.locationId == locationId) {
            result.push_back(&character);
        }
    }
    return result;
}

bool CharacterManager::hasInterrogated(const GameState& state,
                                       const std::string& characterId) const {
    return std::find(state.interrogatedCharacters.begin(), state.interrogatedCharacters.end(),
                     characterId) != state.interrogatedCharacters.end();
}

Result CharacterManager::markInterrogated(const ContentLibrary& content, GameState& state,
                                          const std::string& characterId) const {
    if (!isValidId(characterId)) {
        return Result::failure(ResultCode::InvalidArgument, "Invalid character ID '" + characterId +
                                                                "' (expected lower_snake_case).");
    }
    if (content.findCharacter(characterId) == nullptr) {
        return Result::failure(ResultCode::UnknownId,
                               "Unknown character ID '" + characterId + "'.");
    }
    if (!hasInterrogated(state, characterId)) {
        state.interrogatedCharacters.push_back(characterId);
    }
    return Result::success();
}

Result CharacterManager::startInterrogation(const ContentLibrary& content, GameState& state,
                                            const std::string& characterId) const {
    if (!isValidId(characterId)) {
        return Result::failure(ResultCode::InvalidArgument, "Invalid character ID '" + characterId +
                                                                "' (expected lower_snake_case).");
    }

    const CharacterDef* character = content.findCharacter(characterId);
    if (character == nullptr) {
        return Result::failure(ResultCode::UnknownId,
                               "Unknown character ID '" + characterId + "'.");
    }

    if (character->locationId.empty() || character->locationId != state.currentLocationId) {
        return Result::failure(ResultCode::NotAvailable,
                               "Character '" + characterId +
                                   "' is not present at the current location.");
    }

    if (character->dialogueSceneId.empty() ||
        content.findScene(character->dialogueSceneId) == nullptr) {
        return Result::failure(ResultCode::NotAvailable,
                               "Character '" + characterId +
                                   "' has no available interrogation dialogue.");
    }

    state.currentCharacterId = characterId;
    if (!hasInterrogated(state, characterId)) {
        state.interrogatedCharacters.push_back(characterId);
    }
    return Result::success();
}

} // namespace deadair
