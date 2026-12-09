#pragma once

// LocationManager manages location lookup, unlock state, visited tracking, and
// travelling between locations in the shared GameState.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

class LocationManager {
public:
    const LocationDef* findLocation(const ContentLibrary& content,
                                    const std::string& locationId) const;

    std::vector<const LocationDef*> getAllLocations(const ContentLibrary& content) const;

    bool isUnlocked(const GameState& state, const std::string& locationId) const;
    bool hasVisited(const GameState& state, const std::string& locationId) const;

    // Populates state.unlockedLocations from LocationDef::initiallyUnlocked.
    void initializeUnlockedLocations(const ContentLibrary& content, GameState& state) const;

    Result unlockLocation(const ContentLibrary& content, GameState& state,
                          const std::string& locationId) const;

    void markVisited(GameState& state, const std::string& locationId) const;

    // Moves the player to locationId if it exists, is unlocked, and differs
    // from state.currentLocationId. Updates currentLocationId, visited list,
    // and clears active dialogue/character context.
    Result travelTo(const ContentLibrary& content, GameState& state,
                    const std::string& locationId) const;
};

} // namespace deadair
