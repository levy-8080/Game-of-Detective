// DEAD AIR — Embind bridge between C++ (deadair_core) and JavaScript.
//
// Architectural rules enforced here (see docs/ARCHITECTURE.md §5):
//   * Only GameManager is exposed (as DeadAirEngine). Internal managers,
//     GameState, ContentLibrary, and CaseSolutionDef are NEVER exposed.
//   * Commands enter C++ as string IDs / primitives; structured JSON strings
//     come back out ({"ok":bool,"code":string,"message":string} for commands,
//     or full view / run-summary snapshots).
//   * Zero game logic lives in this file.
//   * Exceptions are caught before they can cross into JavaScript.
//   * Safe ownership: factory returns std::unique_ptr<GameManager>; JS calls
//     engine.delete() when finished to release the C++ instance cleanly.

#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"
#include "deadair/JsonWriter.h"

#include <emscripten/bind.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

std::string serializeResult(const deadair::Result& result) {
    deadair::JsonWriter json;
    json.beginObject();
    json.key("ok").value(result.ok());
    json.key("code").value(deadair::toString(result.code));
    json.key("message").value(result.message);
    json.endObject();
    if (!json.isComplete()) {
        return "{\"ok\":false,\"code\":\"internal_error\","
               "\"message\":\"Failed to serialize command result.\"}";
    }
    return json.str();
}

std::string unexpectedErrorJson(const char* context) {
    return serializeResult(
        deadair::Result::failure(deadair::ResultCode::InternalError,
                                 std::string("Unexpected C++ exception in ") + context + "."));
}

std::unique_ptr<deadair::GameManager> createProductionEngine() {
    return std::make_unique<deadair::GameManager>(deadair::buildDefaultContent());
}

std::unique_ptr<deadair::GameManager> createPrototypeEngine() {
    return std::make_unique<deadair::GameManager>(deadair::buildPrototypeContent());
}

std::string wrapNewGame(deadair::GameManager& engine) {
    try {
        return serializeResult(engine.newGame());
    } catch (...) {
        return unexpectedErrorJson("newGame");
    }
}

std::string wrapAdvance(deadair::GameManager& engine) {
    try {
        return serializeResult(engine.advance());
    } catch (...) {
        return unexpectedErrorJson("advance");
    }
}

std::string wrapChoose(deadair::GameManager& engine, const std::string& choiceId) {
    try {
        return serializeResult(engine.choose(choiceId));
    } catch (...) {
        return unexpectedErrorJson("choose");
    }
}

std::string wrapTravelTo(deadair::GameManager& engine, const std::string& locationId) {
    try {
        return serializeResult(engine.travelTo(locationId));
    } catch (...) {
        return unexpectedErrorJson("travelTo");
    }
}

std::string wrapInterrogate(deadair::GameManager& engine, const std::string& characterId) {
    try {
        return serializeResult(engine.interrogate(characterId));
    } catch (...) {
        return unexpectedErrorJson("interrogate");
    }
}

std::string wrapInspectEvidence(deadair::GameManager& engine, const std::string& evidenceId) {
    try {
        return serializeResult(engine.inspectEvidence(evidenceId));
    } catch (...) {
        return unexpectedErrorJson("inspectEvidence");
    }
}

std::string wrapOpenAccusation(deadair::GameManager& engine) {
    try {
        return serializeResult(engine.openAccusation());
    } catch (...) {
        return unexpectedErrorJson("openAccusation");
    }
}

std::string wrapAccuse(deadair::GameManager& engine, const std::string& suspectId) {
    try {
        return serializeResult(engine.accuse(suspectId));
    } catch (...) {
        return unexpectedErrorJson("accuse");
    }
}

std::string wrapFinalizeRun(deadair::GameManager& engine, double elapsedMilliseconds) {
    try {
        if (!std::isfinite(elapsedMilliseconds)) {
            return serializeResult(
                deadair::Result::failure(deadair::ResultCode::InvalidArgument,
                                         "Completion duration must be a finite number."));
        }
        return serializeResult(engine.finalizeRun(static_cast<long long>(elapsedMilliseconds)));
    } catch (...) {
        return unexpectedErrorJson("finalizeRun");
    }
}

std::string wrapExportSave(const deadair::GameManager& engine) {
    try {
        std::string payload;
        const deadair::Result res = engine.exportSave(payload);
        deadair::JsonWriter json;
        json.beginObject();
        json.key("ok").value(res.ok());
        json.key("code").value(deadair::toString(res.code));
        json.key("message").value(res.message);
        json.key("payload").value(res.ok() ? payload : "");
        json.endObject();
        if (!json.isComplete()) {
            return "{\"ok\":false,\"code\":\"internal_error\","
                   "\"message\":\"Failed to serialize save export result.\",\"payload\":\"\"}";
        }
        return json.str();
    } catch (...) {
        return "{\"ok\":false,\"code\":\"internal_error\","
               "\"message\":\"Unexpected C++ exception in exportSave.\",\"payload\":\"\"}";
    }
}

std::string wrapImportSave(deadair::GameManager& engine, const std::string& saveData) {
    try {
        return serializeResult(engine.importSave(saveData));
    } catch (...) {
        return unexpectedErrorJson("importSave");
    }
}

std::string wrapGetView(const deadair::GameManager& engine) {
    try {
        return engine.getView();
    } catch (...) {
        return "{\"apiVersion\":1,\"error\":{\"code\":\"internal_error\","
               "\"message\":\"Unexpected exception while reading view snapshot.\"}}";
    }
}

std::string wrapGetRunSummary(const deadair::GameManager& engine) {
    try {
        return engine.getRunSummary();
    } catch (...) {
        return "{\"error\":\"Unexpected exception while reading run summary.\"}";
    }
}

bool wrapIsAccusationAvailable(const deadair::GameManager& engine) {
    try {
        return engine.isAccusationAvailable();
    } catch (...) {
        return false;
    }
}

std::string wrapGetLastError(const deadair::GameManager& engine) {
    try {
        return engine.getLastError();
    } catch (...) {
        return "Unexpected exception while reading last error.";
    }
}

std::string wrapGetLastErrorCode(const deadair::GameManager& engine) {
    try {
        return engine.getLastErrorCode();
    } catch (...) {
        return "internal_error";
    }
}

std::string wrapGetVersion(const deadair::GameManager& engine) {
    try {
        return engine.getVersion();
    } catch (...) {
        return "unknown";
    }
}

std::string wrapGetContentVersion(const deadair::GameManager& engine) {
    try {
        return engine.getContentVersion();
    } catch (...) {
        return "unknown";
    }
}

int wrapGetSaveFormatVersion(const deadair::GameManager& engine) {
    try {
        return engine.getSaveFormatVersion();
    } catch (...) {
        return 0;
    }
}

} // namespace

EMSCRIPTEN_BINDINGS(dead_air) {
    emscripten::class_<deadair::GameManager>("DeadAirEngine")
        .constructor<>()
        .function("newGame", &wrapNewGame)
        .function("advance", &wrapAdvance)
        .function("choose", &wrapChoose)
        .function("travelTo", &wrapTravelTo)
        .function("interrogate", &wrapInterrogate)
        .function("inspectEvidence", &wrapInspectEvidence)
        .function("openAccusation", &wrapOpenAccusation)
        .function("accuse", &wrapAccuse)
        .function("finalizeRun", &wrapFinalizeRun)
        .function("exportSave", &wrapExportSave)
        .function("importSave", &wrapImportSave)
        .function("getView", &wrapGetView)
        .function("getRunSummary", &wrapGetRunSummary)
        .function("isAccusationAvailable", &wrapIsAccusationAvailable)
        .function("getLastError", &wrapGetLastError)
        .function("getLastErrorCode", &wrapGetLastErrorCode)
        .function("getVersion", &wrapGetVersion)
        .function("getContentVersion", &wrapGetContentVersion)
        .function("getSaveFormatVersion", &wrapGetSaveFormatVersion);

    emscripten::function("createProductionEngine", &createProductionEngine);
    emscripten::function("createPrototypeEngine", &createPrototypeEngine);
}
