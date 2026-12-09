#pragma once

// SaveSerializer exports and restores the authoritative C++ GameState using a
// deterministic, versioned, checksum-verified text format.
//
// Architectural rules:
//   * Completely independent of browser APIs, IndexedDB, filesystem, clocks,
//     and random number generation.
//   * Deserializes into a temporary GameState and validates EVERY version
//     header, checksum, structural boundary, and ContentLibrary reference
//     BEFORE committing — guaranteeing invalid or corrupted saves never
//     partially overwrite live game state.

#include "deadair/ContentLibrary.h"
#include "deadair/GameState.h"
#include "deadair/Types.h"

#include <cstddef>
#include <string>

namespace deadair {

class SaveSerializer {
public:
    static constexpr std::size_t kMaxSaveBytes = 65536;
    static constexpr std::size_t kMaxSaveLines = 2048;
    static constexpr std::size_t kMaxListEntries = 512;

    // Serializes an active GameState into an opaque versioned save string.
    Result serialize(const ContentLibrary& content, const GameState& state,
                     std::string& outPayload) const;

    // Parses, checksum-verifies, version-checks, and semantically validates
    // a save payload against `content`. On failure, `outState` is not modified.
    Result deserialize(const ContentLibrary& content, const std::string& payload,
                       GameState& outState) const;
};

} // namespace deadair
