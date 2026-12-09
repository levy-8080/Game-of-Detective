#pragma once

// EvidenceManager handles discovering, querying, and listing clues (evidence).
//
// It does not store its own state; all mutations go through the authoritative
// GameState owned by GameManager.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

class EvidenceManager {
public:
    // Discovers a clue available at state.currentLocationId.
    // Rejects invalid IDs, unknown clues, clues not at the current location,
    // and duplicate discoveries.
    Result discover(const ContentLibrary& content, GameState& state,
                    const std::string& evidenceId) const;

    // Grants a clue from a story/dialogue effect (bypasses room check, still
    // validates existence and prevents duplicates).
    Result grantEvidence(const ContentLibrary& content, GameState& state,
                         const std::string& evidenceId) const;

    bool hasDiscovered(const GameState& state, const std::string& evidenceId) const;

    // Returns discovered clues in the exact order they were found.
    std::vector<const ClueDef*> getDiscovered(const ContentLibrary& content,
                                              const GameState& state) const;

    // Returns undiscovered clues available for inspection at locationId.
    std::vector<const ClueDef*> getAvailableAtLocation(const ContentLibrary& content,
                                                       const GameState& state,
                                                       const std::string& locationId) const;

    // Returns every clue associated with locationId (discovered or not).
    std::vector<const ClueDef*> getEvidenceAtLocation(const ContentLibrary& content,
                                                      const std::string& locationId) const;
};

} // namespace deadair
