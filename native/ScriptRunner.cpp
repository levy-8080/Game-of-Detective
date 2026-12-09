#include "ScriptRunner.h"

#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace deadair {
namespace cli {

namespace {

bool parseBoolToken(const std::string& token, bool& outValue) {
    if (token == "true") {
        outValue = true;
        return true;
    }
    if (token == "false") {
        outValue = false;
        return true;
    }
    return false;
}

bool parseLongLongToken(const std::string& token, long long& outValue) {
    if (token.empty()) {
        return false;
    }
    std::istringstream iss(token);
    long long parsed = 0;
    char trailing = '\0';
    if (!(iss >> parsed) || (iss >> trailing)) {
        return false;
    }
    outValue = parsed;
    return true;
}

void reportScriptError(const std::string& scriptPath, int lineNumber, const std::string& rawLine,
                       const std::string& detail) {
    std::cerr << "Script error at " << scriptPath << ":" << lineNumber << " ('" << rawLine
              << "'): " << detail << '\n';
}

bool hasDiscoveredClue(const GameManager& game, const std::string& clueId) {
    const auto& list = game.state().discoveredEvidence;
    return std::find(list.begin(), list.end(), clueId) != list.end();
}

} // namespace

int runScriptFile(const std::string& scriptPath) {
    std::ifstream file(scriptPath);
    if (!file.is_open()) {
        std::cerr << "Script error: failed to open '" << scriptPath << "'.\n";
        return 1;
    }

    // Default dataset is the M2 prototype unless the script declares `dataset ...`.
    GameManager game(buildPrototypeContent());
    bool gameStartedOnce = false;
    std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();

    std::string rawLine;
    int lineNumber = 0;
    int commandsExecuted = 0;

    while (std::getline(file, rawLine)) {
        ++lineNumber;

        // Strip trailing CR if the script has CRLF line endings.
        if (!rawLine.empty() && rawLine.back() == '\r') {
            rawLine.pop_back();
        }

        std::istringstream iss(rawLine);
        std::string cmd;
        if (!(iss >> cmd) || cmd[0] == '#') {
            continue;
        }

        ++commandsExecuted;

        // ----- Setup directive ----------------------------------------------
        if (cmd == "dataset") {
            std::string name;
            iss >> name;
            if (gameStartedOnce) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "'dataset' must appear before 'new'.");
                return 1;
            }
            if (name == "prototype") {
                game = GameManager(buildPrototypeContent());
            } else if (name == "synthetic") {
                game = GameManager(buildSyntheticEndingTestContent());
            } else if (name == "default") {
                game = GameManager(buildDefaultContent());
            } else {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Unknown dataset '" + name +
                                      "' (expected prototype, synthetic, or default).");
                return 1;
            }
            continue;
        }

        // ----- Gameplay commands --------------------------------------------
        if (cmd == "new") {
            Result res = game.newGame();
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            gameStartedOnce = true;
            startTime = std::chrono::steady_clock::now();
            continue;
        }

        if (cmd == "advance") {
            Result res = game.advance();
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "open_accusation") {
            Result res = game.openAccusation();
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        std::string arg1;
        std::string arg2;
        iss >> arg1 >> arg2;

        if (cmd == "travel") {
            Result res = game.travelTo(arg1);
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "inspect") {
            Result res = game.inspectEvidence(arg1);
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "talk") {
            Result res = game.interrogate(arg1);
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "choose") {
            Result res = game.choose(arg1);
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "accuse") {
            Result res = game.accuse(arg1);
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "finalize") {
            long long durationMs = 0;
            if (arg1 == "auto") {
                const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startTime);
                durationMs = elapsed.count() > 0 ? elapsed.count() : 1;
            } else if (!parseLongLongToken(arg1, durationMs)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Invalid duration '" + arg1 + "' (expected integer ms or auto).");
                return 1;
            }
            Result res = game.finalizeRun(durationMs);
            if (!res.ok()) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  std::string("[") + toString(res.code) + "] " + res.message);
                return 1;
            }
            continue;
        }

        // ----- Assertions ---------------------------------------------------
        if (cmd == "expect_phase") {
            const std::string actual = toString(game.phase());
            if (actual != arg1) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected phase '" + arg1 + "', got '" + actual + "'.");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_location") {
            const std::string& actual = game.state().currentLocationId;
            if (actual != arg1) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected location '" + arg1 + "', got '" + actual + "'.");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_clue") {
            if (!hasDiscoveredClue(game, arg1)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected clue '" + arg1 + "' to be discovered.");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_flag") {
            bool expected = false;
            if (arg1.empty() || !parseBoolToken(arg2, expected)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Usage: expect_flag <flag_id> <true|false>");
                return 1;
            }
            const bool actual = game.hasFlag(arg1);
            if (actual != expected) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected flag '" + arg1 + "' to be " + arg2 + ".");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_choice_locked") {
            Result res = game.choose(arg1);
            if (res.code != ResultCode::NotAvailable) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected choice '" + arg1 +
                                      "' to be locked (not_available), got [" + toString(res.code) +
                                      "] " + res.message);
                return 1;
            }
            continue;
        }

        if (cmd == "expect_ending") {
            const std::string& actual = game.state().currentEndingId;
            if (actual != arg1) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected ending '" + arg1 + "', got '" + actual + "'.");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_accused") {
            const std::string& actual = game.state().accusedSuspectId;
            if (actual != arg1) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected accused '" + arg1 + "', got '" + actual + "'.");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_accusation_correct") {
            bool expected = false;
            if (!parseBoolToken(arg1, expected)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Usage: expect_accusation_correct <true|false>");
                return 1;
            }
            const FinalRunResult summary = game.getFinalResult();
            if (summary.accusationCorrect != expected) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected accusationCorrect=" + arg1 + ".");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_score") {
            long long expected = 0;
            if (!parseLongLongToken(arg1, expected)) {
                reportScriptError(scriptPath, lineNumber, rawLine, "Usage: expect_score <integer>");
                return 1;
            }
            const FinalRunResult summary = game.getFinalResult();
            if (static_cast<long long>(summary.finalScore) != expected) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected score " + std::to_string(expected) + ", got " +
                                      std::to_string(summary.finalScore) + ".");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_speedrun_eligible") {
            bool expected = false;
            if (!parseBoolToken(arg1, expected)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Usage: expect_speedrun_eligible <true|false>");
                return 1;
            }
            const FinalRunResult summary = game.getFinalResult();
            if (summary.speedrunEligible != expected) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected speedrunEligible=" + arg1 + ".");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_duration") {
            long long expected = 0;
            if (!parseLongLongToken(arg1, expected)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Usage: expect_duration <milliseconds>");
                return 1;
            }
            const FinalRunResult summary = game.getFinalResult();
            if (summary.completionDurationMs != expected) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected duration " + std::to_string(expected) + " ms, got " +
                                      std::to_string(summary.completionDurationMs) + " ms.");
                return 1;
            }
            continue;
        }

        if (cmd == "expect_finalized") {
            bool expected = false;
            if (!parseBoolToken(arg1, expected)) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Usage: expect_finalized <true|false>");
                return 1;
            }
            if (game.state().runFinalized != expected) {
                reportScriptError(scriptPath, lineNumber, rawLine,
                                  "Expected runFinalized=" + arg1 + ".");
                return 1;
            }
            continue;
        }

        reportScriptError(scriptPath, lineNumber, rawLine, "Unknown script command '" + cmd + "'.");
        return 1;
    }

    if (commandsExecuted == 0) {
        std::cerr << "Script error: '" << scriptPath << "' contained no commands.\n";
        return 1;
    }

    std::cout << "SCRIPT PASS: " << scriptPath << " (" << commandsExecuted << " commands)\n";
    if (game.state().runFinalized) {
        std::cout << game.getRunSummary() << '\n';
    }
    return 0;
}

} // namespace cli
} // namespace deadair
