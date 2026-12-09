#include "deadair/LocationManager.h"

#include <algorithm>

namespace deadair {

const LocationDef* LocationManager::findLocation(const ContentLibrary& content,
                                                 const std::string& locationId) const {
    return content.findLocation(locationId);
}

std::vector<const LocationDef*>
LocationManager::getAllLocations(const ContentLibrary& content) const {
    std::vector<const LocationDef*> result;
    result.reserve(content.locations().size());
    for (const LocationDef& loc : content.locations()) {
        result.push_back(&loc);
    }
    return result;
}

bool LocationManager::isUnlocked(const GameState& state, const std::string& locationId) const {
    return std::find(state.unlockedLocations.begin(), state.unlockedLocations.end(), locationId) !=
           state.unlockedLocations.end();
}

bool LocationManager::hasVisited(const GameState& state, const std::string& locationId) const {
    return std::find(state.visitedLocations.begin(), state.visitedLocations.end(), locationId) !=
           state.visitedLocations.end();
}

void LocationManager::initializeUnlockedLocations(const ContentLibrary& content,
                                                  GameState& state) const {
    state.unlockedLocations.clear();
    for (const LocationDef& loc : content.locations()) {
        if (loc.initiallyUnlocked) {
            state.unlockedLocations.push_back(loc.id);
        }
    }
}

Result LocationManager::unlockLocation(const ContentLibrary& content, GameState& state,
                                       const std::string& locationId) const {
    if (!isValidId(locationId)) {
        return Result::failure(ResultCode::InvalidArgument, "Invalid location ID '" + locationId +
                                                                "' (expected lower_snake_case).");
    }
    if (content.findLocation(locationId) == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown location ID '" + locationId + "'.");
    }
    if (!isUnlocked(state, locationId)) {
        state.unlockedLocations.push_back(locationId);
    }
    return Result::success();
}

void LocationManager::markVisited(GameState& state, const std::string& locationId) const {
    if (!locationId.empty() && !hasVisited(state, locationId)) {
        state.visitedLocations.push_back(locationId);
    }
}

Result LocationManager::travelTo(const ContentLibrary& content, GameState& state,
                                 const std::string& locationId) const {
    if (!isValidId(locationId)) {
        return Result::failure(ResultCode::InvalidArgument, "Invalid location ID '" + locationId +
                                                                "' (expected lower_snake_case).");
    }

    const LocationDef* location = content.findLocation(locationId);
    if (location == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown location ID '" + locationId + "'.");
    }

    if (!isUnlocked(state, locationId)) {
        return Result::failure(ResultCode::NotAvailable,
                               "Location '" + locationId + "' is not currently available.");
    }

    if (state.currentLocationId == locationId) {
        return Result::failure(ResultCode::InvalidState,
                               "Already at location '" + locationId + "'.");
    }

    state.currentLocationId = locationId;
    state.currentSceneId.clear();
    state.currentDialogueNodeId.clear();
    state.currentCharacterId.clear();
    state.sceneChanged = true;
    markVisited(state, locationId);
    return Result::success();
}

} // namespace deadair
