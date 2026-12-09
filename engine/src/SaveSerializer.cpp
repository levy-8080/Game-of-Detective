#include "deadair/SaveSerializer.h"

#include "deadair/Version.h"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

namespace deadair {

namespace {

constexpr const char* kHeaderLine = "DEADAIR_SAVE_V1";
constexpr const char* kFooterLine = "END_DEADAIR_SAVE";
constexpr const char* kFlagPrefix = "flag.";
constexpr const char* kTrustPrefix = "trust.";
constexpr int kMinTrustValue = -1000;
constexpr int kMaxTrustValue = 1000;

std::string computeFnv1a64Hex(const std::string& text) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char ch : text) {
        hash ^= static_cast<std::uint64_t>(ch);
        hash *= 1099511628211ULL;
    }
    std::ostringstream oss;
    oss << std::hex << std::nouppercase << std::setfill('0') << std::setw(16) << hash;
    return oss.str();
}

std::string joinList(const std::vector<std::string>& items) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out.push_back(',');
        }
        out += items[i];
    }
    return out;
}

Result splitCommaList(const std::string& raw, std::size_t maxEntries,
                      std::vector<std::string>& out) {
    out.clear();
    if (raw.empty()) {
        return Result::success();
    }
    std::size_t start = 0;
    while (true) {
        const std::size_t comma = raw.find(',', start);
        const std::string item =
            (comma == std::string::npos) ? raw.substr(start) : raw.substr(start, comma - start);
        if (item.empty()) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Corrupted save: empty list entry.");
        }
        if (out.size() >= maxEntries) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Corrupted save: list exceeds maximum allowed length.");
        }
        out.push_back(item);
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    return Result::success();
}

bool parseBoolDigit(const std::string& value, bool& out) {
    if (value == "1") {
        out = true;
        return true;
    }
    if (value == "0") {
        out = false;
        return true;
    }
    return false;
}

bool parseStrictLongLong(const std::string& value, long long& out) {
    if (value.empty() || value.size() > 20) {
        return false;
    }
    std::size_t idx = 0;
    if (value[0] == '-') {
        if (value.size() == 1) {
            return false;
        }
        idx = 1;
    }
    for (; idx < value.size(); ++idx) {
        if (value[idx] < '0' || value[idx] > '9') {
            return false;
        }
    }
    std::istringstream iss(value);
    long long parsed = 0;
    char trailing = '\0';
    if (!(iss >> parsed) || (iss >> trailing)) {
        return false;
    }
    out = parsed;
    return true;
}

bool parsePhase(const std::string& text, GamePhase& out) {
    if (text == "not_started") {
        out = GamePhase::NotStarted;
        return true;
    }
    if (text == "scene") {
        out = GamePhase::Scene;
        return true;
    }
    if (text == "investigation") {
        out = GamePhase::Investigation;
        return true;
    }
    if (text == "accusation") {
        out = GamePhase::Accusation;
        return true;
    }
    if (text == "ending") {
        out = GamePhase::Ending;
        return true;
    }
    return false;
}

bool containsId(const std::vector<std::string>& items, const std::string& id) {
    return std::find(items.begin(), items.end(), id) != items.end();
}

Result validateUniqueIds(const std::vector<std::string>& items, const char* label) {
    std::set<std::string> seen;
    for (const std::string& id : items) {
        if (!isValidId(id)) {
            return Result::failure(ResultCode::InvalidArgument,
                                   std::string("Corrupted save: invalid ") + label + " ID '" + id +
                                       "'.");
        }
        if (!seen.insert(id).second) {
            return Result::failure(ResultCode::InvalidArgument,
                                   std::string("Corrupted save: duplicate ") + label + " ID '" +
                                       id + "'.");
        }
    }
    return Result::success();
}

Result validateDecisionEntry(const ContentLibrary& content, const std::string& entry) {
    const std::size_t first = entry.find(':');
    if (first == std::string::npos) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Corrupted save: malformed decision log entry.");
    }
    const std::size_t second = entry.find(':', first + 1);
    if (second == std::string::npos || entry.find(':', second + 1) != std::string::npos) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Corrupted save: malformed decision log entry.");
    }
    const std::string sceneId = entry.substr(0, first);
    const std::string nodeId = entry.substr(first + 1, second - first - 1);
    const std::string choiceId = entry.substr(second + 1);
    if (!isValidId(sceneId) || !isValidId(nodeId) || !isValidId(choiceId)) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Corrupted save: invalid ID in decision log.");
    }
    const DialogueNodeDef* node = content.findDialogueNode(sceneId, nodeId);
    if (node == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Save references unknown dialogue node '" +
                                                          sceneId + ":" + nodeId +
                                                          "' in decision log.");
    }
    for (const ChoiceDef& choice : node->choices) {
        if (choice.id == choiceId) {
            return Result::success();
        }
    }
    return Result::failure(ResultCode::UnknownId, "Save references unknown choice '" + choiceId +
                                                      "' on node '" + nodeId + "'.");
}

Result validateRestoredState(const ContentLibrary& content, const GameState& state) {
    if (!state.started || state.phase == GamePhase::NotStarted) {
        return Result::failure(ResultCode::InvalidState,
                               "Save does not represent an active investigation.");
    }

    if (state.currentLocationId.empty() ||
        content.findLocation(state.currentLocationId) == nullptr) {
        return Result::failure(ResultCode::UnknownId, "Save references unknown current location '" +
                                                          state.currentLocationId + "'.");
    }

    Result check = validateUniqueIds(state.discoveredEvidence, "evidence");
    if (!check.ok()) {
        return check;
    }
    for (const std::string& clueId : state.discoveredEvidence) {
        if (content.findClue(clueId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown clue '" + clueId + "'.");
        }
    }

    check = validateUniqueIds(state.visitedLocations, "visited location");
    if (!check.ok()) {
        return check;
    }
    for (const std::string& locId : state.visitedLocations) {
        if (content.findLocation(locId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown visited location '" + locId + "'.");
        }
    }

    check = validateUniqueIds(state.unlockedLocations, "unlocked location");
    if (!check.ok()) {
        return check;
    }
    for (const std::string& locId : state.unlockedLocations) {
        if (content.findLocation(locId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown unlocked location '" + locId + "'.");
        }
    }
    if (!containsId(state.unlockedLocations, state.currentLocationId)) {
        return Result::failure(ResultCode::InvalidState, "Save current location '" +
                                                             state.currentLocationId +
                                                             "' is not unlocked.");
    }

    check = validateUniqueIds(state.interrogatedCharacters, "interrogated character");
    if (!check.ok()) {
        return check;
    }
    for (const std::string& charId : state.interrogatedCharacters) {
        if (content.findCharacter(charId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown interrogated character '" + charId +
                                       "'.");
        }
    }

    check = validateUniqueIds(state.revealedSecrets, "revealed secret");
    if (!check.ok()) {
        return check;
    }
    for (const std::string& charId : state.revealedSecrets) {
        if (content.findCharacter(charId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown secret character '" + charId + "'.");
        }
    }

    for (const std::string& entry : state.decisionLog) {
        check = validateDecisionEntry(content, entry);
        if (!check.ok()) {
            return check;
        }
    }

    for (const auto& entry : state.flags) {
        if (!isValidId(entry.first)) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Save contains invalid flag ID '" + entry.first + "'.");
        }
    }

    for (const auto& entry : state.characterTrust) {
        if (content.findCharacter(entry.first) == nullptr) {
            return Result::failure(ResultCode::UnknownId, "Save references unknown character '" +
                                                              entry.first + "' in trust table.");
        }
        if (entry.second < kMinTrustValue || entry.second > kMaxTrustValue) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Save trust value out of range for '" + entry.first + "'.");
        }
    }

    if (state.completionDurationMs < 0) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Save contains negative completion duration.");
    }

    if (state.phase == GamePhase::Scene) {
        if (state.currentSceneId.empty() || content.findScene(state.currentSceneId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown scene '" + state.currentSceneId + "'.");
        }
        if (state.currentDialogueNodeId.empty() ||
            content.findDialogueNode(state.currentSceneId, state.currentDialogueNodeId) ==
                nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown dialogue node '" +
                                       state.currentDialogueNodeId + "' in scene '" +
                                       state.currentSceneId + "'.");
        }
        if (!state.currentCharacterId.empty() &&
            content.findCharacter(state.currentCharacterId) == nullptr) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references unknown active character '" +
                                       state.currentCharacterId + "'.");
        }
    } else {
        if (!state.currentSceneId.empty() || !state.currentDialogueNodeId.empty() ||
            !state.currentCharacterId.empty()) {
            return Result::failure(ResultCode::InvalidState,
                                   "Save has scene/character state outside Scene phase.");
        }
    }

    if (state.phase == GamePhase::Accusation) {
        if (!content.hasCaseSolution()) {
            return Result::failure(ResultCode::InvalidState,
                                   "Save is in Accusation phase but content has no case solution.");
        }
    }

    if (state.phase == GamePhase::Ending) {
        if (!state.runCompleted) {
            return Result::failure(ResultCode::InvalidState,
                                   "Save in Ending phase must have runCompleted=true.");
        }
        if (state.currentEndingId.empty() || content.findEnding(state.currentEndingId) == nullptr) {
            return Result::failure(ResultCode::UnknownId, "Save references unknown ending '" +
                                                              state.currentEndingId + "'.");
        }
        const CharacterDef* accused = state.accusedSuspectId.empty()
                                          ? nullptr
                                          : content.findCharacter(state.accusedSuspectId);
        if (accused == nullptr || !accused->isSuspect) {
            return Result::failure(ResultCode::UnknownId,
                                   "Save references invalid accused suspect '" +
                                       state.accusedSuspectId + "'.");
        }
        if (content.hasCaseSolution()) {
            const bool expectedCorrect =
                (state.accusedSuspectId == content.caseSolution().correctSuspectId);
            if (state.accusationCorrect != expectedCorrect) {
                return Result::failure(ResultCode::InvalidState,
                                       "Save accusationCorrect disagrees with case solution.");
            }
        }
        if (!state.runFinalized && state.completionDurationMs != 0) {
            return Result::failure(ResultCode::InvalidState,
                                   "Unfinalized ending save cannot carry non-zero duration.");
        }
    } else {
        if (state.runCompleted || state.runFinalized || !state.currentEndingId.empty() ||
            !state.accusedSuspectId.empty() || state.accusationCorrect ||
            state.completionDurationMs != 0) {
            return Result::failure(ResultCode::InvalidState,
                                   "Save has ending/accusation fields outside Ending phase.");
        }
    }

    return Result::success();
}

} // namespace

Result SaveSerializer::serialize(const ContentLibrary& content, const GameState& state,
                                 std::string& outPayload) const {
    if (!state.started || state.phase == GamePhase::NotStarted) {
        return Result::failure(ResultCode::InvalidState,
                               "Cannot export save: no active investigation has started.");
    }
    Result stateCheck = validateRestoredState(content, state);
    if (!stateCheck.ok()) {
        return stateCheck;
    }

    std::ostringstream body;
    body << kHeaderLine << '\n';
    body << "save_version=" << kSaveFormatVersion << '\n';
    body << "game_version=" << kEngineVersion << '\n';
    body << "content_version=" << content.contentVersion() << '\n';
    body << "started=" << (state.started ? 1 : 0) << '\n';
    body << "phase=" << toString(state.phase) << '\n';
    body << "current_location=" << state.currentLocationId << '\n';
    body << "current_scene=" << state.currentSceneId << '\n';
    body << "current_node=" << state.currentDialogueNodeId << '\n';
    body << "current_character=" << state.currentCharacterId << '\n';
    body << "current_ending=" << state.currentEndingId << '\n';
    body << "accused_suspect=" << state.accusedSuspectId << '\n';
    body << "accusation_correct=" << (state.accusationCorrect ? 1 : 0) << '\n';
    body << "run_completed=" << (state.runCompleted ? 1 : 0) << '\n';
    body << "run_finalized=" << (state.runFinalized ? 1 : 0) << '\n';
    body << "completion_duration_ms=" << state.completionDurationMs << '\n';
    body << "discovered_evidence=" << joinList(state.discoveredEvidence) << '\n';
    body << "visited_locations=" << joinList(state.visitedLocations) << '\n';
    body << "unlocked_locations=" << joinList(state.unlockedLocations) << '\n';
    body << "interrogated_characters=" << joinList(state.interrogatedCharacters) << '\n';
    body << "revealed_secrets=" << joinList(state.revealedSecrets) << '\n';
    body << "decision_log=" << joinList(state.decisionLog) << '\n';

    for (const auto& entry : state.flags) {
        body << kFlagPrefix << entry.first << '=' << (entry.second ? 1 : 0) << '\n';
    }
    for (const auto& entry : state.characterTrust) {
        body << kTrustPrefix << entry.first << '=' << entry.second << '\n';
    }

    const std::string bodyStr = body.str();
    const std::string checksum = computeFnv1a64Hex(bodyStr);

    std::string full = bodyStr + "checksum=" + checksum + "\n" + kFooterLine + "\n";
    if (full.size() > kMaxSaveBytes) {
        return Result::failure(ResultCode::InternalError,
                               "Serialized save exceeds maximum allowed size.");
    }
    outPayload = std::move(full);
    return Result::success();
}

Result SaveSerializer::deserialize(const ContentLibrary& content, const std::string& payload,
                                   GameState& outState) const {
    if (payload.empty()) {
        return Result::failure(ResultCode::InvalidArgument, "Save payload is empty.");
    }
    if (payload.size() > kMaxSaveBytes) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Save payload exceeds maximum allowed size.");
    }

    // Reject NUL bytes and disallowed control characters before parsing.
    for (unsigned char ch : payload) {
        if (ch == '\n' || ch == '\r') {
            continue;
        }
        if (ch < 0x20 || ch == 0x7f) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Corrupted save: unexpected control character.");
        }
    }

    // Normalize line endings (\r\n -> \n) into a bounded line vector.
    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos < payload.size()) {
        const std::size_t nl = payload.find('\n', pos);
        std::string line =
            (nl == std::string::npos) ? payload.substr(pos) : payload.substr(pos, nl - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(std::move(line));
        if (lines.size() > kMaxSaveLines) {
            return Result::failure(ResultCode::InvalidArgument, "Corrupted save: too many lines.");
        }
        if (nl == std::string::npos) {
            break;
        }
        pos = nl + 1;
    }

    if (lines.size() < 4) {
        return Result::failure(ResultCode::InvalidArgument, "Corrupted or truncated save payload.");
    }
    if (lines.front() != kHeaderLine) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Invalid save header (unrecognized save format).");
    }
    if (lines.back() != kFooterLine) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Truncated save payload (missing end marker).");
    }

    const std::string& checksumLine = lines[lines.size() - 2];
    const std::string checksumPrefix = "checksum=";
    if (checksumLine.compare(0, checksumPrefix.size(), checksumPrefix) != 0) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Corrupted save: missing integrity checksum.");
    }
    const std::string expectedChecksum = checksumLine.substr(checksumPrefix.size());

    // Recompute deterministic canonical body before checksum line.
    std::ostringstream canonicalBody;
    for (std::size_t i = 0; i < lines.size() - 2; ++i) {
        canonicalBody << lines[i] << '\n';
    }
    const std::string actualChecksum = computeFnv1a64Hex(canonicalBody.str());
    if (expectedChecksum != actualChecksum) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Corrupted save: integrity checksum mismatch.");
    }

    GameState candidate;
    candidate.reset();

    std::set<std::string> seenKeys;
    bool hasSaveVersion = false;
    bool hasGameVersion = false;
    bool hasContentVersion = false;
    bool hasStarted = false;
    bool hasPhase = false;
    bool hasCurrentLocation = false;
    long long saveVersion = 0;
    std::string gameVersion;
    std::string contentVersion;

    for (std::size_t i = 1; i < lines.size() - 2; ++i) {
        const std::string& line = lines[i];
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos || eq == 0) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Corrupted save: malformed key=value line.");
        }
        const std::string key = line.substr(0, eq);
        const std::string value = line.substr(eq + 1);

        if (!seenKeys.insert(key).second) {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Corrupted save: duplicate key '" + key + "'.");
        }

        if (key == "save_version") {
            if (!parseStrictLongLong(value, saveVersion)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid save_version.");
            }
            hasSaveVersion = true;
        } else if (key == "game_version") {
            gameVersion = value;
            hasGameVersion = true;
        } else if (key == "content_version") {
            contentVersion = value;
            hasContentVersion = true;
        } else if (key == "started") {
            if (!parseBoolDigit(value, candidate.started)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid started flag.");
            }
            hasStarted = true;
        } else if (key == "phase") {
            if (!parsePhase(value, candidate.phase)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: unknown phase '" + value + "'.");
            }
            hasPhase = true;
        } else if (key == "current_location") {
            candidate.currentLocationId = value;
            hasCurrentLocation = true;
        } else if (key == "current_scene") {
            candidate.currentSceneId = value;
        } else if (key == "current_node") {
            candidate.currentDialogueNodeId = value;
        } else if (key == "current_character") {
            candidate.currentCharacterId = value;
        } else if (key == "current_ending") {
            candidate.currentEndingId = value;
        } else if (key == "accused_suspect") {
            candidate.accusedSuspectId = value;
        } else if (key == "accusation_correct") {
            if (!parseBoolDigit(value, candidate.accusationCorrect)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid accusation_correct.");
            }
        } else if (key == "run_completed") {
            if (!parseBoolDigit(value, candidate.runCompleted)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid run_completed.");
            }
        } else if (key == "run_finalized") {
            if (!parseBoolDigit(value, candidate.runFinalized)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid run_finalized.");
            }
        } else if (key == "completion_duration_ms") {
            if (!parseStrictLongLong(value, candidate.completionDurationMs)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid completion_duration_ms.");
            }
        } else if (key == "discovered_evidence") {
            Result r = splitCommaList(value, kMaxListEntries, candidate.discoveredEvidence);
            if (!r.ok()) {
                return r;
            }
        } else if (key == "visited_locations") {
            Result r = splitCommaList(value, kMaxListEntries, candidate.visitedLocations);
            if (!r.ok()) {
                return r;
            }
        } else if (key == "unlocked_locations") {
            Result r = splitCommaList(value, kMaxListEntries, candidate.unlockedLocations);
            if (!r.ok()) {
                return r;
            }
        } else if (key == "interrogated_characters") {
            Result r = splitCommaList(value, kMaxListEntries, candidate.interrogatedCharacters);
            if (!r.ok()) {
                return r;
            }
        } else if (key == "revealed_secrets") {
            Result r = splitCommaList(value, kMaxListEntries, candidate.revealedSecrets);
            if (!r.ok()) {
                return r;
            }
        } else if (key == "decision_log") {
            Result r = splitCommaList(value, kMaxListEntries, candidate.decisionLog);
            if (!r.ok()) {
                return r;
            }
        } else if (key.compare(0, 5, kFlagPrefix) == 0) {
            const std::string flagId = key.substr(5);
            bool flagVal = false;
            if (!isValidId(flagId) || !parseBoolDigit(value, flagVal)) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid flag entry '" + key + "'.");
            }
            candidate.flags[flagId] = flagVal;
        } else if (key.compare(0, 6, kTrustPrefix) == 0) {
            const std::string charId = key.substr(6);
            long long trustVal = 0;
            if (!isValidId(charId) || !parseStrictLongLong(value, trustVal) ||
                trustVal < static_cast<long long>(std::numeric_limits<int>::min()) ||
                trustVal > static_cast<long long>(std::numeric_limits<int>::max())) {
                return Result::failure(ResultCode::InvalidArgument,
                                       "Corrupted save: invalid trust entry '" + key + "'.");
            }
            candidate.characterTrust[charId] = static_cast<int>(trustVal);
        } else {
            return Result::failure(ResultCode::InvalidArgument,
                                   "Corrupted save: unrecognized key '" + key + "'.");
        }
    }

    if (!hasSaveVersion || !hasGameVersion || !hasContentVersion || !hasStarted || !hasPhase ||
        !hasCurrentLocation) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Corrupted save: missing required metadata fields.");
    }

    if (saveVersion != kSaveFormatVersion) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Incompatible save format version " + std::to_string(saveVersion) +
                                   " (expected " + std::to_string(kSaveFormatVersion) + ").");
    }

    if (gameVersion != kEngineVersion) {
        return Result::failure(ResultCode::InvalidArgument, "Incompatible game version '" +
                                                                gameVersion + "' (expected '" +
                                                                kEngineVersion + "').");
    }

    if (contentVersion != content.contentVersion()) {
        return Result::failure(ResultCode::InvalidArgument, "Incompatible content version '" +
                                                                contentVersion + "' (expected '" +
                                                                content.contentVersion() + "').");
    }

    Result semanticCheck = validateRestoredState(content, candidate);
    if (!semanticCheck.ok()) {
        return semanticCheck;
    }

    // Atomic commit: only replace outState after 100% of validation passes.
    candidate.clearTurnEvents();
    candidate.sceneChanged = true;
    outState = std::move(candidate);
    return Result::success();
}

} // namespace deadair
