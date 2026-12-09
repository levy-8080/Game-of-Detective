#include "deadair/EvidenceManager.h"

#include <algorithm>

namespace deadair {

bool EvidenceManager::hasDiscovered(const GameState& state, const std::string& evidenceId) const {
    return std::find(state.discoveredEvidence.begin(), state.discoveredEvidence.end(),
                     evidenceId) != state.discoveredEvidence.end();
}

Result EvidenceManager::discover(const ContentLibrary& content, GameState& state,
                                 const std::string& evidenceId) const {
    if (!isValidId(evidenceId)) {
        return Result::failure(ResultCode::InvalidArgument, "Invalid evidence ID '" + evidenceId +
                                                                "' (expected lower_snake_case).");
    }

    const ClueDef* clue = content.findClue(evidenceId);
    if (clue == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown evidence ID '" + evidenceId + "'.");
    }

    if (clue->locationId.empty() || clue->locationId != state.currentLocationId) {
        return Result::failure(ResultCode::NotAvailable,
                               "Evidence '" + evidenceId +
                                   "' is not available at the current location.");
    }

    if (hasDiscovered(state, evidenceId)) {
        return Result::failure(ResultCode::DuplicateId,
                               "Evidence '" + evidenceId + "' has already been discovered.");
    }

    state.discoveredEvidence.push_back(evidenceId);
    state.newEvidence.push_back(evidenceId);
    return Result::success();
}

Result EvidenceManager::grantEvidence(const ContentLibrary& content, GameState& state,
                                      const std::string& evidenceId) const {
    if (!isValidId(evidenceId)) {
        return Result::failure(ResultCode::InvalidArgument, "Invalid evidence ID '" + evidenceId +
                                                                "' (expected lower_snake_case).");
    }

    if (content.findClue(evidenceId) == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Unknown evidence ID '" + evidenceId + "'.");
    }

    if (hasDiscovered(state, evidenceId)) {
        return Result::success();
    }

    state.discoveredEvidence.push_back(evidenceId);
    state.newEvidence.push_back(evidenceId);
    return Result::success();
}

std::vector<const ClueDef*> EvidenceManager::getDiscovered(const ContentLibrary& content,
                                                           const GameState& state) const {
    std::vector<const ClueDef*> result;
    result.reserve(state.discoveredEvidence.size());
    for (const std::string& id : state.discoveredEvidence) {
        const ClueDef* clue = content.findClue(id);
        if (clue != nullptr) {
            result.push_back(clue);
        }
    }
    return result;
}

std::vector<const ClueDef*>
EvidenceManager::getAvailableAtLocation(const ContentLibrary& content, const GameState& state,
                                        const std::string& locationId) const {
    std::vector<const ClueDef*> result;
    for (const ClueDef& clue : content.clues()) {
        if (clue.locationId == locationId && !hasDiscovered(state, clue.id)) {
            result.push_back(&clue);
        }
    }
    return result;
}

std::vector<const ClueDef*>
EvidenceManager::getEvidenceAtLocation(const ContentLibrary& content,
                                       const std::string& locationId) const {
    std::vector<const ClueDef*> result;
    for (const ClueDef& clue : content.clues()) {
        if (clue.locationId == locationId) {
            result.push_back(&clue);
        }
    }
    return result;
}

} // namespace deadair
