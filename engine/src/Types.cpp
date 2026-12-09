#include "deadair/Types.h"

namespace deadair {

const char* toString(ResultCode code) {
    switch (code) {
    case ResultCode::Ok:
        return "ok";
    case ResultCode::InvalidArgument:
        return "invalid_argument";
    case ResultCode::UnknownId:
        return "unknown_id";
    case ResultCode::NotAvailable:
        return "not_available";
    case ResultCode::InvalidState:
        return "invalid_state";
    case ResultCode::DuplicateId:
        return "duplicate_id";
    case ResultCode::Ambiguous:
        return "ambiguous";
    case ResultCode::NotImplemented:
        return "not_implemented";
    case ResultCode::InternalError:
        return "internal_error";
    }
    return "internal_error"; // unreachable for valid enum values
}

const char* toString(GamePhase phase) {
    switch (phase) {
    case GamePhase::NotStarted:
        return "not_started";
    case GamePhase::Scene:
        return "scene";
    case GamePhase::Investigation:
        return "investigation";
    case GamePhase::Accusation:
        return "accusation";
    case GamePhase::Ending:
        return "ending";
    }
    return "not_started"; // unreachable for valid enum values
}

bool isValidId(const std::string& id) {
    if (id.empty() || id.size() > kMaxIdLength) {
        return false;
    }
    if (id[0] < 'a' || id[0] > 'z') {
        return false;
    }
    for (char c : id) {
        bool isLower = (c >= 'a' && c <= 'z');
        bool isDigit = (c >= '0' && c <= '9');
        if (!isLower && !isDigit && c != '_') {
            return false;
        }
    }
    return true;
}

} // namespace deadair
