#pragma once

// StoryValidator checks a ContentLibrary for structural and referential
// integrity before a game begins.
//
// Detects duplicate IDs, malformed IDs, missing character/location/scene/
// dialogue/evidence/ending references, invalid choice targets, invalid
// condition/effect references, and invalid starting location or scene.

#include "deadair/ContentLibrary.h"
#include "deadair/Types.h"

#include <string>
#include <vector>

namespace deadair {

struct ValidationReport {
    std::vector<std::string> errors;

    bool ok() const { return errors.empty(); }

    // Converts the report into a Result suitable for GameManager::newGame().
    Result toResult() const;
};

class StoryValidator {
public:
    ValidationReport validate(const ContentLibrary& content) const;
};

} // namespace deadair
