// DEAD AIR — native CLI entry point.
//
// Modes:
//   deadair_cli                            Prints the default initial JSON view
//                                          snapshot to stdout and exits.
//   deadair_cli --interactive              Interactive terminal interface
//                                          (production story).
//   deadair_cli --interactive --prototype  Interactive terminal interface
//                                          (isolated M2 Felix prototype).
//   deadair_cli --script <file>            Runs a repeatable scripted playthrough.
//
// All terminal I/O, filesystem access, and std::chrono timing live strictly
// here in native/, never inside deadair_core.

#include "ScriptRunner.h"
#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using deadair::CharacterDef;
using deadair::ChoiceDef;
using deadair::ClueDef;
using deadair::DialogueNodeDef;
using deadair::GameManager;
using deadair::GamePhase;
using deadair::LocationDef;
using deadair::Result;

void printHelp() {
    std::cout << "Available commands:\n"
              << "  help                  Show this command list\n"
              << "  new                   Start or restart the prototype investigation\n"
              << "  status                Show phase, location, discovered evidence, and flags\n"
              << "  look                  Inspect the current room or current dialogue\n"
              << "  travel <location_id>  Move to another unlocked location\n"
              << "  inspect <evidence_id> Examine an evidence item in the current room\n"
              << "  talk <character_id>   Interrogate a character in the current room\n"
              << "  choose <choice_id>    Select an available dialogue option\n"
              << "  advance               Continue linear dialogue\n"
              << "  open_accusation       Enter the final accusation phase (when available)\n"
              << "  accuse <suspect_id>   Accuse a suspect during the accusation phase\n"
              << "  finalize [ms]         Finalize completed run (defaults to elapsed clock ms)\n"
              << "  view                  Print the raw JSON view snapshot\n"
              << "  quit                  Exit the CLI\n";
}

void printDialogueView(const GameManager& game) {
    const DialogueNodeDef* node = game.getCurrentDialogueNode();
    if (node == nullptr) {
        return;
    }

    std::string speakerLabel = "Narrator";
    if (!node->speakerId.empty()) {
        const CharacterDef* speaker = game.content().findCharacter(node->speakerId);
        speakerLabel = (speaker != nullptr) ? speaker->name : node->speakerId;
        if (!node->expression.empty()) {
            speakerLabel += " (" + node->expression + ")";
        }
    }

    std::cout << "\n--- " << speakerLabel << " ---\n";
    std::cout << node->text << '\n';

    const std::vector<std::string> chunks = game.getCurrentDialogueChunks();
    if (!chunks.empty()) {
        std::cout << "Chunks:";
        for (const std::string& chunk : chunks) {
            std::cout << " [" << chunk << "]";
        }
        std::cout << '\n';
    }

    const std::vector<const ChoiceDef*> choices = game.getAvailableChoices();
    if (!choices.empty()) {
        std::cout << "\nAvailable choices:\n";
        for (const ChoiceDef* choice : choices) {
            std::cout << "  choose " << choice->id << "  -> " << choice->text << '\n';
        }
    } else if (game.canAdvance()) {
        std::cout << "\n(Type 'advance' to continue.)\n";
    }
}

void printLocationView(const GameManager& game) {
    const deadair::GameState& state = game.state();
    const LocationDef* loc = game.content().findLocation(state.currentLocationId);
    if (loc == nullptr) {
        std::cout << "No active location. Type 'new' to start the prototype.\n";
        return;
    }

    std::cout << "\n=== " << loc->name << " (" << loc->id << ") ===\n";
    if (!loc->description.empty()) {
        std::cout << loc->description << '\n';
    }

    const std::vector<const CharacterDef*> people = game.getCharactersAtCurrentLocation();
    std::cout << "\nCharacters here:\n";
    if (people.empty()) {
        std::cout << "  (none)\n";
    } else {
        for (const CharacterDef* ch : people) {
            std::cout << "  talk " << ch->id << "  -> " << ch->name << " (" << ch->role << ")\n";
        }
    }

    const std::vector<const ClueDef*> availableEvidence =
        game.getAvailableEvidenceAtCurrentLocation();
    std::cout << "\nInspectable evidence here:\n";
    if (availableEvidence.empty()) {
        std::cout << "  (none remaining)\n";
    } else {
        for (const ClueDef* clue : availableEvidence) {
            std::cout << "  inspect " << clue->id << "  -> " << clue->name << '\n';
        }
    }

    std::cout << "\nLocations:\n";
    for (const LocationDef& other : game.content().locations()) {
        std::cout << "  " << other.id << " (" << other.name << ")";
        if (other.id == state.currentLocationId) {
            std::cout << " [current]";
        } else {
            std::cout << "  -> travel " << other.id;
        }
        std::cout << '\n';
    }
}

void printCurrentContext(const GameManager& game) {
    if (!game.isStarted()) {
        std::cout << "Game not started. Type 'new' to begin or 'help' for commands.\n";
        return;
    }
    if (game.phase() == GamePhase::Scene) {
        printDialogueView(game);
    } else if (game.phase() == GamePhase::Accusation) {
        std::cout << "\n=== FINAL ACCUSATION ===\n";
        std::cout << "Available suspects:\n";
        for (const CharacterDef* suspect : game.getAvailableSuspects()) {
            std::cout << "  accuse " << suspect->id << "  -> " << suspect->name << " ("
                      << suspect->role << ")\n";
        }
    } else if (game.phase() == GamePhase::Ending) {
        const deadair::EndingDef* ending = game.content().findEnding(game.state().currentEndingId);
        std::cout << "\n=== ENDING: "
                  << (ending != nullptr ? ending->title : game.state().currentEndingId) << " ===\n";
        if (ending != nullptr && !ending->description.empty()) {
            std::cout << ending->description << '\n';
        }
        if (!game.state().runFinalized) {
            std::cout << "(Type 'finalize' to record duration and compute final score.)\n";
        }
    } else {
        printLocationView(game);
        if (game.isAccusationAvailable()) {
            std::cout << "\n(Final accusation available: type 'open_accusation' when ready.)\n";
        }
    }
}

void printStatus(const GameManager& game) {
    const deadair::GameState& state = game.state();
    std::cout << "\nPhase: " << deadair::toString(state.phase) << '\n';
    std::cout << "Started: " << (state.started ? "yes" : "no") << '\n';
    std::cout << "Current location: "
              << (state.currentLocationId.empty() ? "(none)" : state.currentLocationId) << '\n';

    std::cout << "Visited locations:";
    if (state.visitedLocations.empty()) {
        std::cout << " (none)";
    } else {
        for (const std::string& id : state.visitedLocations) {
            std::cout << ' ' << id;
        }
    }
    std::cout << '\n';

    std::cout << "Interrogated characters:";
    if (state.interrogatedCharacters.empty()) {
        std::cout << " (none)";
    } else {
        for (const std::string& id : state.interrogatedCharacters) {
            std::cout << ' ' << id;
        }
    }
    std::cout << '\n';

    std::cout << "Discovered evidence:\n";
    const std::vector<const ClueDef*> discovered = game.getDiscoveredEvidence();
    if (discovered.empty()) {
        std::cout << "  (none)\n";
    } else {
        for (const ClueDef* clue : discovered) {
            std::cout << "  - " << clue->id << ": " << clue->name << " — " << clue->description
                      << '\n';
        }
    }

    std::cout << "Story flags:\n";
    bool anyFlag = false;
    for (const auto& entry : state.flags) {
        if (entry.second) {
            std::cout << "  - " << entry.first << " = true\n";
            anyFlag = true;
        }
    }
    if (!anyFlag) {
        std::cout << "  (none)\n";
    }
}

void printError(const Result& result) {
    std::cout << "Error [" << deadair::toString(result.code) << "]: " << result.message << '\n';
}

int runInteractive(bool usePrototype) {
    GameManager game(usePrototype ? deadair::buildPrototypeContent()
                                  : deadair::buildDefaultContent());
    const std::string modeLabel = usePrototype ? "Prototype" : "Production";

    std::cout << "DEAD AIR — Native Interactive CLI [" << modeLabel << "] (v" << game.getVersion()
              << ")\n";
    std::cout << "Type 'new' to begin the investigation, or 'help' for commands.\n";

    auto runStartTime = std::chrono::steady_clock::now();
    std::string line;
    while (true) {
        std::cout << "\ndeadair> " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << '\n';
            break;
        }

        std::istringstream input(line);
        std::string cmd;
        if (!(input >> cmd)) {
            continue;
        }

        if (cmd == "quit" || cmd == "exit") {
            std::cout << "Exiting DEAD AIR prototype CLI.\n";
            break;
        }
        if (cmd == "help") {
            printHelp();
            continue;
        }
        if (cmd == "status") {
            printStatus(game);
            continue;
        }
        if (cmd == "look") {
            printCurrentContext(game);
            continue;
        }
        if (cmd == "view") {
            std::cout << game.getView() << '\n';
            continue;
        }
        if (cmd == "new") {
            Result res = game.newGame();
            if (!res.ok()) {
                printError(res);
            } else {
                runStartTime = std::chrono::steady_clock::now();
                std::cout << "Started new investigation.\n";
                printCurrentContext(game);
            }
            continue;
        }
        if (cmd == "open_accusation") {
            Result res = game.openAccusation();
            if (!res.ok()) {
                printError(res);
            } else {
                std::cout << "Entered final accusation phase. Available suspects:\n";
                for (const CharacterDef* suspect : game.getAvailableSuspects()) {
                    std::cout << "  accuse " << suspect->id << "  -> " << suspect->name << '\n';
                }
            }
            continue;
        }
        if (cmd == "advance") {
            Result res = game.advance();
            if (!res.ok()) {
                printError(res);
            } else {
                printCurrentContext(game);
            }
            continue;
        }

        std::string arg;
        input >> arg;

        if (cmd == "travel") {
            if (arg.empty()) {
                std::cout << "Usage: travel <location_id>\n";
                continue;
            }
            Result res = game.travelTo(arg);
            if (!res.ok()) {
                printError(res);
            } else {
                printCurrentContext(game);
            }
            continue;
        }

        if (cmd == "inspect") {
            if (arg.empty()) {
                std::cout << "Usage: inspect <evidence_id>\n";
                continue;
            }
            Result res = game.inspectEvidence(arg);
            if (!res.ok()) {
                printError(res);
            } else {
                const ClueDef* clue = game.content().findClue(arg);
                if (clue != nullptr) {
                    std::cout << "Discovered evidence: " << clue->name << " (" << clue->id << ")\n"
                              << clue->description << '\n';
                }
            }
            continue;
        }

        if (cmd == "talk") {
            if (arg.empty()) {
                std::cout << "Usage: talk <character_id>\n";
                continue;
            }
            Result res = game.interrogate(arg);
            if (!res.ok()) {
                printError(res);
            } else {
                printCurrentContext(game);
            }
            continue;
        }

        if (cmd == "choose") {
            if (arg.empty()) {
                std::cout << "Usage: choose <choice_id>\n";
                continue;
            }
            Result res = game.choose(arg);
            if (!res.ok()) {
                printError(res);
            } else {
                printCurrentContext(game);
            }
            continue;
        }

        if (cmd == "accuse") {
            if (arg.empty()) {
                std::cout << "Usage: accuse <suspect_id>\n";
                continue;
            }
            Result res = game.accuse(arg);
            if (!res.ok()) {
                printError(res);
            } else {
                printCurrentContext(game);
            }
            continue;
        }

        if (cmd == "finalize") {
            long long elapsedMs = 0;
            if (arg.empty()) {
                const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - runStartTime);
                elapsedMs = elapsed.count() > 0 ? elapsed.count() : 1;
            } else {
                std::istringstream numStream(arg);
                if (!(numStream >> elapsedMs)) {
                    std::cout << "Usage: finalize [elapsed_ms]\n";
                    continue;
                }
            }
            Result res = game.finalizeRun(elapsedMs);
            if (!res.ok()) {
                printError(res);
            } else {
                std::cout << "Final run result:\n" << game.getRunSummary() << '\n';
            }
            continue;
        }

        std::cout << "Unknown command '" << cmd << "'. Type 'help' for available commands.\n";
    }

    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        deadair::GameManager game;
        std::cout << game.getView() << '\n';
        return std::cout.good() ? 0 : 1;
    }

    if (argc == 2 && std::string(argv[1]) == "--interactive") {
        return runInteractive(false);
    }

    if (argc == 3 && std::string(argv[1]) == "--interactive" &&
        std::string(argv[2]) == "--prototype") {
        return runInteractive(true);
    }

    if (argc == 3 && std::string(argv[1]) == "--script") {
        return deadair::cli::runScriptFile(argv[2]);
    }

    std::cerr << "Usage: deadair_cli [--interactive [--prototype] | --script <path>]\n";
    return 1;
}
