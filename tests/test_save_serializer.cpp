#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"
#include "deadair/SaveSerializer.h"
#include "deadair/Version.h"

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>

namespace {

using deadair::GameManager;
using deadair::GamePhase;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

// Helper to recompute the FNV-1a 64-bit checksum when constructing valid-framed
// negative test fixtures (e.g., version mismatches or unknown content IDs).
std::string recomputePayloadWithModifiedLine(const std::string& original,
                                             const std::string& keyPrefix,
                                             const std::string& newLine) {
    std::istringstream iss(original);
    std::ostringstream body;
    std::string line;
    bool replaced = false;
    while (std::getline(iss, line)) {
        if (line.rfind("checksum=", 0) == 0 || line == "END_DEADAIR_SAVE") {
            break;
        }
        if (line.rfind(keyPrefix, 0) == 0) {
            body << newLine << '\n';
            replaced = true;
        } else {
            body << line << '\n';
        }
    }
    if (!replaced) {
        body << newLine << '\n';
    }
    const std::string bodyStr = body.str();
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char ch : bodyStr) {
        hash ^= static_cast<std::uint64_t>(ch);
        hash *= 1099511628211ULL;
    }
    std::ostringstream hex;
    hex << std::hex << std::nouppercase << std::setfill('0') << std::setw(16) << hash;
    return bodyStr + "checksum=" + hex.str() + "\nEND_DEADAIR_SAVE\n";
}

void skipProductionIntro(TestContext& ctx, GameManager& game) {
    CHECK(ctx, game.newGame().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Investigation);
}

void testExportBeforeStartRejected(TestContext& ctx) {
    GameManager game;
    std::string payload;
    Result res = game.exportSave(payload);
    CHECK(ctx, !res.ok());
    CHECK_EQ(ctx, res.code, ResultCode::InvalidState);
    CHECK(ctx, payload.empty());
}

void testDeterministicExportAndExactMidDialogueRestore(TestContext& ctx) {
    GameManager original;
    skipProductionIntro(ctx, original);

    // Build rich mid-game progress: clues, travel, flags, interrogation mid-scene!
    CHECK(ctx, original.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, original.travelTo("audio_archive").ok());
    CHECK(ctx, original.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, original.inspectEvidence("edit_order_slip").ok());
    CHECK(ctx, original.interrogate("felix_marr").ok());
    CHECK(ctx, original.choose("felix_confront_order").ok());
    CHECK(ctx, original.advance().ok()); // on felix_handover (grants sixth_voice_fragment)

    CHECK_EQ(ctx, original.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, original.state().currentLocationId, std::string("audio_archive"));
    CHECK_EQ(ctx, original.state().currentSceneId, std::string("felix_interrogation"));
    CHECK_EQ(ctx, original.state().currentDialogueNodeId, std::string("felix_handover"));
    CHECK_EQ(ctx, original.state().currentCharacterId, std::string("felix_marr"));
    CHECK(ctx, original.hasFlag("felix_admitted_hale_order"));
    CHECK_EQ(ctx, original.getDiscoveredEvidence().size(), std::size_t{4});

    std::string saveA;
    std::string saveB;
    CHECK(ctx, original.exportSave(saveA).ok());
    CHECK(ctx, original.exportSave(saveB).ok());
    CHECK_EQ(ctx, saveA, saveB); // deterministic serialization!
    CHECK_STR_CONTAINS(ctx, saveA, "DEADAIR_SAVE_V1");
    CHECK_STR_CONTAINS(ctx, saveA, "END_DEADAIR_SAVE");

    // Restore into a completely fresh GameManager and verify exact state parity.
    GameManager restored;
    CHECK(ctx, restored.importSave(saveA).ok());
    CHECK_EQ(ctx, restored.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, restored.state().currentLocationId, std::string("audio_archive"));
    CHECK_EQ(ctx, restored.state().currentSceneId, std::string("felix_interrogation"));
    CHECK_EQ(ctx, restored.state().currentDialogueNodeId, std::string("felix_handover"));
    CHECK_EQ(ctx, restored.state().currentCharacterId, std::string("felix_marr"));
    CHECK(ctx, restored.state().discoveredEvidence == original.state().discoveredEvidence);
    CHECK(ctx, restored.state().visitedLocations == original.state().visitedLocations);
    CHECK(ctx, restored.state().interrogatedCharacters == original.state().interrogatedCharacters);
    CHECK(ctx, restored.state().revealedSecrets == original.state().revealedSecrets);
    CHECK(ctx, restored.state().decisionLog == original.state().decisionLog);
    CHECK(ctx, restored.hasFlag("felix_admitted_hale_order"));
    CHECK_EQ(ctx, restored.getCurrentDialogueNode()->id, std::string("felix_handover"));

    // Continuing gameplay from the restored mid-dialogue state must work seamlessly.
    CHECK(ctx, restored.advance().ok()); // felix_handover_note
    CHECK(ctx, restored.advance().ok()); // felix_hub
    CHECK(ctx, restored.choose("felix_leave").ok());
    CHECK_EQ(ctx, restored.phase(), GamePhase::Investigation);

    // Starting a new game after restoring must cleanly reset every piece of restored state.
    CHECK(ctx, restored.newGame().ok());
    CHECK_EQ(ctx, restored.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, restored.state().currentSceneId, std::string("intro_arrival"));
    CHECK(ctx, restored.getDiscoveredEvidence().empty());
    CHECK(ctx, !restored.hasFlag("felix_admitted_hale_order"));
    CHECK(ctx, restored.state().decisionLog.empty());
}

void testAccusationAndFinalizedEndingSaveRestore(TestContext& ctx) {
    GameManager game;
    skipProductionIntro(ctx, game);
    CHECK(ctx, game.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, game.travelTo("audio_archive").ok());
    CHECK(ctx, game.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, game.inspectEvidence("edit_order_slip").ok());
    CHECK(ctx, game.travelTo("basement").ok());
    CHECK(ctx, game.inspectEvidence("cctv_override_log").ok());
    CHECK(ctx, game.travelTo("records_office").ok());
    CHECK(ctx, game.inspectEvidence("sealed_case_file").ok());
    CHECK(ctx, game.openAccusation().ok());

    // Save in Accusation phase and verify restore.
    std::string accusationSave;
    CHECK(ctx, game.exportSave(accusationSave).ok());
    GameManager restoredAcc;
    CHECK(ctx, restoredAcc.importSave(accusationSave).ok());
    CHECK_EQ(ctx, restoredAcc.phase(), GamePhase::Accusation);
    CHECK_EQ(ctx, restoredAcc.getDiscoveredEvidence().size(), std::size_t{5});

    // Complete & finalize, save in Ending phase, and verify score/timing restore.
    CHECK(ctx, restoredAcc.accuse("arthur_hale").ok());
    CHECK(ctx, restoredAcc.finalizeRun(88500).ok());

    std::string endingSave;
    CHECK(ctx, restoredAcc.exportSave(endingSave).ok());

    GameManager restoredEnd;
    CHECK(ctx, restoredEnd.importSave(endingSave).ok());
    CHECK_EQ(ctx, restoredEnd.phase(), GamePhase::Ending);
    CHECK(ctx, restoredEnd.state().runCompleted);
    CHECK(ctx, restoredEnd.state().runFinalized);
    CHECK_EQ(ctx, restoredEnd.state().currentEndingId, std::string("the_last_broadcast"));
    CHECK_EQ(ctx, restoredEnd.getFinalResult().completionDurationMs, 88500LL);
    CHECK_EQ(ctx, restoredEnd.getFinalResult().finalScore, 1100);
    CHECK(ctx, restoredEnd.getFinalResult().speedrunEligible);
}

void testCorruptedTruncatedIncompatibleAndUnknownIdsRejectedAtomically(TestContext& ctx) {
    GameManager live;
    skipProductionIntro(ctx, live);
    CHECK(ctx, live.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, live.travelTo("audio_archive").ok());
    CHECK(ctx, live.inspectEvidence("spliced_master_tape").ok());

    std::string validSave;
    CHECK(ctx, live.exportSave(validSave).ok());
    const std::string liveViewBefore = live.getView();

    // 1. Empty and garbage payloads.
    CHECK_EQ(ctx, live.importSave("").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, live.importSave("not a save file").code, ResultCode::InvalidArgument);

    // 2. Truncated save (missing footer).
    const std::string truncated = validSave.substr(0, validSave.size() - 25);
    CHECK_EQ(ctx, live.importSave(truncated).code, ResultCode::InvalidArgument);

    // 3. Single-character corruption (checksum mismatch).
    std::string corrupted = validSave;
    const std::size_t pos = corrupted.find("audio_archive");
    CHECK(ctx, pos != std::string::npos);
    corrupted[pos] = 'b';
    Result corruptRes = live.importSave(corrupted);
    CHECK_EQ(ctx, corruptRes.code, ResultCode::InvalidArgument);
    CHECK_STR_CONTAINS(ctx, corruptRes.message, "checksum");

    // 4. Control character injection.
    std::string withNul = validSave;
    withNul.push_back('\0');
    CHECK_EQ(ctx, live.importSave(withNul).code, ResultCode::InvalidArgument);

    // 5. Incompatible save format version (even with valid checksum!).
    const std::string badSaveVer =
        recomputePayloadWithModifiedLine(validSave, "save_version=", "save_version=99");
    Result saveVerRes = live.importSave(badSaveVer);
    CHECK_EQ(ctx, saveVerRes.code, ResultCode::InvalidArgument);
    CHECK_STR_CONTAINS(ctx, saveVerRes.message, "save format version");

    // 6. Game version mismatch (even with valid checksum!).
    const std::string badGameVer =
        recomputePayloadWithModifiedLine(validSave, "game_version=", "game_version=9.9.9");
    Result gameVerRes = live.importSave(badGameVer);
    CHECK_EQ(ctx, gameVerRes.code, ResultCode::InvalidArgument);
    CHECK_STR_CONTAINS(ctx, gameVerRes.message, "game version");

    // 7. Content version mismatch: prototype save imported into production engine!
    GameManager proto(deadair::buildPrototypeContent());
    CHECK(ctx, proto.newGame().ok());
    std::string protoSave;
    CHECK(ctx, proto.exportSave(protoSave).ok());
    Result contentVerRes = live.importSave(protoSave);
    CHECK_EQ(ctx, contentVerRes.code, ResultCode::InvalidArgument);
    CHECK_STR_CONTAINS(ctx, contentVerRes.message, "content version");

    // 8. Unknown content IDs (even with valid checksum!).
    const std::string badClue = recomputePayloadWithModifiedLine(
        validSave, "discovered_evidence=", "discovered_evidence=ghost_clue_xyz");
    Result badClueRes = live.importSave(badClue);
    CHECK_EQ(ctx, badClueRes.code, ResultCode::UnknownId);
    CHECK_STR_CONTAINS(ctx, badClueRes.message, "ghost_clue_xyz");

    const std::string badLoc = recomputePayloadWithModifiedLine(
        validSave, "current_location=", "current_location=nonexistent_room");
    Result badLocRes = live.importSave(badLoc);
    CHECK_EQ(ctx, badLocRes.code, ResultCode::UnknownId);
    CHECK_STR_CONTAINS(ctx, badLocRes.message, "nonexistent_room");

    // 9. Atomicity guarantee: live GameState must remain 100% untouched after all failures!
    CHECK_EQ(ctx, live.phase(), GamePhase::Investigation);
    CHECK_EQ(ctx, live.state().currentLocationId, std::string("audio_archive"));
    CHECK_EQ(ctx, live.getDiscoveredEvidence().size(), std::size_t{2});
    CHECK(ctx, liveViewBefore.find("audio_archive") != std::string::npos);
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testExportBeforeStartRejected);
    RUN_TEST(ctx, testDeterministicExportAndExactMidDialogueRestore);
    RUN_TEST(ctx, testAccusationAndFinalizedEndingSaveRestore);
    RUN_TEST(ctx, testCorruptedTruncatedIncompatibleAndUnknownIdsRejectedAtomically);
    return ctx.exitCode();
}
