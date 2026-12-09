// End-to-end automated integration test for the Milestone 2 playable prototype.
//
// Walks through the full prototype sequence:
//   1. Start new investigation in Broadcasting Studio.
//   2. Confirm Felix's confrontation choice is locked before finding the clue.
//   3. Travel to Audio Archive and inspect the 17-second gap recording clue.
//   4. Return to Broadcasting Studio and interrogate Felix Marr.
//   5. Confirm confrontation option unlocks, select it, advance through Felix's
//      response, and verify persistent GameState + JSON snapshots.
//   6. Restart with newGame() and confirm full state reset.

#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"

#include <string>

namespace {

using deadair::ChoiceDef;
using deadair::GameManager;
using deadair::GamePhase;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

bool hasChoiceId(const std::vector<const ChoiceDef*>& choices, const std::string& id) {
    for (const ChoiceDef* choice : choices) {
        if (choice->id == id) {
            return true;
        }
    }
    return false;
}

void testFullPrototypePlaythroughAndReset(TestContext& ctx) {
    GameManager game(deadair::buildPrototypeContent());

    // Before newGame(), commands are rejected.
    CHECK_EQ(ctx, game.phase(), GamePhase::NotStarted);
    CHECK_EQ(ctx, game.travelTo("audio_archive").code, ResultCode::InvalidState);

    // STEP 1: Start investigation in Broadcasting Studio (intro scene).
    CHECK(ctx, game.newGame().ok());
    CHECK(ctx, game.isStarted());
    CHECK_EQ(ctx, game.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, game.state().currentLocationId, std::string("broadcasting_studio"));
    CHECK_EQ(ctx, game.state().currentSceneId, std::string("prototype_intro"));
    CHECK(ctx, game.canAdvance());
    CHECK(ctx, !game.getCurrentDialogueChunks().empty());

    const std::string introView = game.getView();
    CHECK_STR_CONTAINS(ctx, introView, "\"phase\":\"scene\"");
    CHECK_STR_CONTAINS(ctx, introView, "\"id\":\"broadcasting_studio\"");
    CHECK_STR_CONTAINS(ctx, introView, "\"chunks\":[");

    // Advance out of intro into Investigation phase.
    CHECK(ctx, game.advance().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Investigation);

    // Negative check: cannot inspect Audio Archive clue from Broadcasting Studio.
    CHECK_EQ(ctx, game.inspectEvidence("recording_gap_17s").code, ResultCode::NotAvailable);

    // STEP 6 (before clue): interrogate Felix and verify confrontation is LOCKED.
    CHECK(ctx, game.interrogate("felix_marr").ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, game.state().currentCharacterId, std::string("felix_marr"));
    CHECK(ctx, !hasChoiceId(game.getAvailableChoices(), "confront_17_seconds"));
    CHECK(ctx, hasChoiceId(game.getAvailableChoices(), "ask_role"));
    CHECK(ctx, hasChoiceId(game.getAvailableChoices(), "end_conversation"));

    // Attempting to force the locked choice is rejected by C++.
    Result forced = game.choose("confront_17_seconds");
    CHECK(ctx, !forced.ok());
    CHECK_EQ(ctx, forced.code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, game.getView().find("\"id\":\"confront_17_seconds\""), std::string::npos);

    // Ask general question, advance back to greeting, then leave conversation.
    CHECK(ctx, game.choose("ask_role").ok());
    CHECK(ctx, game.state().flags.at("asked_felix_role"));
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("end_conversation").ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Investigation);

    // STEP 2: Travel to Audio Archive.
    CHECK(ctx, game.travelTo("audio_archive").ok());
    CHECK_EQ(ctx, game.state().currentLocationId, std::string("audio_archive"));
    CHECK_EQ(ctx, game.state().visitedLocations.size(), std::size_t{2});

    // STEP 3: Inspect the original recording and discover the 17-second gap clue.
    CHECK(ctx, game.inspectEvidence("recording_gap_17s").ok());
    CHECK_EQ(ctx, game.getDiscoveredEvidence().size(), std::size_t{1});
    CHECK_EQ(ctx, game.getDiscoveredEvidence()[0]->id, std::string("recording_gap_17s"));
    CHECK_STR_CONTAINS(ctx, game.getView(), "\"id\":\"recording_gap_17s\"");
    CHECK_STR_CONTAINS(ctx, game.getView(), "\"newEvidence\":[\"recording_gap_17s\"]");

    // Duplicate discovery must be rejected.
    CHECK_EQ(ctx, game.inspectEvidence("recording_gap_17s").code, ResultCode::DuplicateId);

    // STEP 4: Return to Broadcasting Studio.
    CHECK(ctx, game.travelTo("broadcasting_studio").ok());
    CHECK_EQ(ctx, game.state().currentLocationId, std::string("broadcasting_studio"));

    // STEP 5 & 7: Interrogate Felix Marr — confrontation option is now UNLOCKED.
    CHECK(ctx, game.interrogate("felix_marr").ok());
    CHECK(ctx, hasChoiceId(game.getAvailableChoices(), "confront_17_seconds"));
    const std::string unlockedView = game.getView();
    CHECK_STR_CONTAINS(ctx, unlockedView, "\"id\":\"confront_17_seconds\"");
    CHECK_STR_CONTAINS(ctx, unlockedView, "\"unlockedByClue\":true");

    // STEP 8: Select confrontation option and read Felix's response.
    CHECK(ctx, game.choose("confront_17_seconds").ok());
    CHECK_EQ(ctx, game.state().currentDialogueNodeId, std::string("felix_gap_reply"));
    CHECK(ctx, game.state().flags.at("confronted_felix_gap"));
    CHECK(ctx, game.state().flags.at("felix_admitted_17s_edit"));
    CHECK_STR_CONTAINS(ctx, game.getView(), "17 seconds of audio");

    // Advance through follow-up back to Investigation.
    CHECK(ctx, game.advance().ok());
    CHECK_EQ(ctx, game.state().currentDialogueNodeId, std::string("felix_gap_followup"));
    CHECK(ctx, game.state().flags.at("prototype_confrontation_done"));

    CHECK(ctx, game.advance().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Investigation);

    // STEP 9: Verify all consequences persist in GameState and JSON snapshot.
    CHECK_EQ(ctx, game.state().discoveredEvidence.size(), std::size_t{1});
    CHECK_EQ(ctx, game.state().visitedLocations.size(), std::size_t{2});
    CHECK_EQ(ctx, game.state().interrogatedCharacters.size(), std::size_t{1});
    CHECK(ctx, game.state().flags.at("confronted_felix_gap"));
    CHECK(ctx, game.state().flags.at("felix_admitted_17s_edit"));
    CHECK(ctx, game.state().flags.at("prototype_confrontation_done"));
    CHECK_STR_CONTAINS(ctx, game.getView(), "\"prototype_confrontation_done\":true");

    // Starting a new game must cleanly reset all previous progress.
    CHECK(ctx, game.newGame().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, game.state().currentLocationId, std::string("broadcasting_studio"));
    CHECK(ctx, game.state().discoveredEvidence.empty());
    CHECK(ctx, game.state().interrogatedCharacters.empty());
    CHECK(ctx, game.state().flags.empty());
    CHECK(ctx, game.state().decisionLog.empty());
    CHECK_EQ(ctx, game.state().visitedLocations.size(), std::size_t{1});
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testFullPrototypePlaythroughAndReset);
    return ctx.exitCode();
}
