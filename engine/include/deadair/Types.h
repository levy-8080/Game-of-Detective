#pragma once

// Basic types shared by the whole engine: command results, game phases and
// the rules for content IDs.

#include <cstddef>
#include <string>
#include <utility>

namespace deadair {

// Why a command or content operation failed. ResultCode::Ok means success.
enum class ResultCode {
    Ok,
    InvalidArgument, // malformed input, e.g. an empty or badly formatted ID
    UnknownId,       // well-formed ID that does not exist in the content
    NotAvailable,    // ID exists, but is locked or not at the current location
    InvalidState,    // command not allowed right now (e.g. game not started)
    DuplicateId,     // content or discovery with this ID already exists
    Ambiguous,       // conflicting equal-priority rules prevented resolution
    NotImplemented,  // feature planned for a later milestone
    InternalError    // unexpected failure inside the engine
};

// Outcome of an engine operation. Engine functions return a Result instead of
// throwing exceptions, so failures can safely travel to JavaScript.
struct Result {
    ResultCode code = ResultCode::Ok;
    std::string message; // human-readable explanation, empty on success

    bool ok() const { return code == ResultCode::Ok; }

    static Result success() { return Result{}; }
    static Result failure(ResultCode failureCode, std::string failureMessage) {
        return Result{failureCode, std::move(failureMessage)};
    }
};

// The high-level state of a play session (see docs/ARCHITECTURE.md §4.2).
// Menus and settings are not phases: they are handled by the frontend.
enum class GamePhase {
    NotStarted,    // engine created, newGame() not yet called
    Scene,         // a dialogue scene is playing
    Investigation, // the player chooses locations / hotspots / suspects
    Accusation,    // the final accusation screen
    Ending         // an ending has been reached
};

// Stable lower_snake_case names used in JSON, e.g. "invalid_argument".
const char* toString(ResultCode code);
const char* toString(GamePhase phase);

// Content IDs must be lower_snake_case: start with a letter a-z, then contain
// only a-z, 0-9 and '_', with a maximum length of kMaxIdLength.
constexpr std::size_t kMaxIdLength = 64;
bool isValidId(const std::string& id);

} // namespace deadair
