#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"
#include "deadair/ScoreManager.h"

#include <string>

namespace {

using deadair::FinalRunResult;
using deadair::GameManager;
using deadair::GamePhase;
using deadair::ResultCode;
using deadair::ScoreConfig;
using deadair::ScoreManager;
using deadair::test::TestContext;

void reachSyntheticCorrectEnding(GameManager& game) {
    game.newGame();
    game.advance();
    game.inspectEvidence("clue_ledger");
    game.travelTo("test_vault");
    game.inspectEvidence("clue_keycard");
    game.openAccusation();
    game.accuse("suspect_alpha");
}

void testCompletedCorrectRunAndDurationIndependence(TestContext& ctx) {
    GameManager fastGame(deadair::buildSyntheticEndingTestContent());
    reachSyntheticCorrectEnding(fastGame);
    CHECK(ctx, fastGame.finalizeRun(15000).ok());

    GameManager slowGame(deadair::buildSyntheticEndingTestContent());
    reachSyntheticCorrectEnding(slowGame);
    CHECK(ctx, slowGame.finalizeRun(950000).ok());

    FinalRunResult fast = fastGame.getFinalResult();
    FinalRunResult slow = slowGame.getFinalResult();

    // Detective score must be strictly independent of completion duration.
    CHECK(ctx, fast.finalized);
    CHECK(ctx, fast.completed);
    CHECK(ctx, fast.accusationCorrect);
    CHECK(ctx, fast.speedrunEligible);
    CHECK_EQ(ctx, fast.endingId, std::string("the_last_broadcast"));
    CHECK_EQ(ctx, fast.accusedSuspectId, std::string("suspect_alpha"));
    CHECK_EQ(ctx, fast.scoreFormulaVersion, std::string(deadair::kDefaultScoreFormulaVersion));
    CHECK_EQ(ctx, fast.finalScore, 900);
    CHECK_EQ(ctx, slow.finalScore, fast.finalScore);
    CHECK_EQ(ctx, fast.completionDurationMs, 15000LL);
    CHECK_EQ(ctx, slow.completionDurationMs, 950000LL);
    CHECK_EQ(ctx, fast.discoveredCluesCount, 2);
    CHECK_EQ(ctx, fast.discoveredClueIds.size(), std::size_t{2});
    CHECK_EQ(ctx, fast.visitedLocationsCount, 2);

    // Repeated finalization must be rejected so duration cannot be altered.
    CHECK_EQ(ctx, fastGame.finalizeRun(5000).code, ResultCode::InvalidState);
}

void testIncorrectRunNeverSpeedrunEligible(TestContext& ctx) {
    GameManager game(deadair::buildSyntheticEndingTestContent());
    CHECK(ctx, game.newGame().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.inspectEvidence("clue_ledger").ok());
    CHECK(ctx, game.travelTo("test_vault").ok());
    CHECK(ctx, game.inspectEvidence("clue_keycard").ok());
    CHECK(ctx, game.openAccusation().ok());
    CHECK(ctx, game.accuse("suspect_beta").ok());

    // Even a very fast incorrect run must NOT qualify for speedrun leaderboard.
    CHECK(ctx, game.finalizeRun(5000).ok());
    FinalRunResult result = game.getFinalResult();
    CHECK(ctx, result.finalized);
    CHECK(ctx, result.completed);
    CHECK(ctx, !result.accusationCorrect);
    CHECK(ctx, !result.speedrunEligible);
    CHECK_EQ(ctx, result.endingId, std::string("the_wrong_accusation"));
    CHECK_EQ(ctx, result.finalScore, 300);

    // Ensure secret solution (correctSuspectId) is NEVER exposed in JSON!
    const std::string view = game.getView();
    const std::string summary = game.getRunSummary();
    CHECK_EQ(ctx, view.find("correctSuspectId"), std::string::npos);
    CHECK_EQ(ctx, summary.find("correctSuspectId"), std::string::npos);
    CHECK_EQ(ctx, summary.find("suspect_alpha"), std::string::npos);
    CHECK_STR_CONTAINS(ctx, summary, "\"endingId\":\"the_wrong_accusation\"");
    CHECK_STR_CONTAINS(ctx, summary, "\"speedrunEligible\":false");
    CHECK_STR_CONTAINS(ctx, view, "\"finalScore\":300");
    CHECK_STR_CONTAINS(ctx, view, "\"completionDurationMs\":5000");
    CHECK_STR_CONTAINS(ctx, view, "\"speedrunEligible\":false");
}

void testIncompleteRunZeroAndInvalidDurations(TestContext& ctx) {
    GameManager game(deadair::buildSyntheticEndingTestContent());
    CHECK(ctx, game.newGame().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.inspectEvidence("clue_ledger").ok());

    // Incomplete run cannot be finalized and is never speedrun eligible.
    CHECK_EQ(ctx, game.finalizeRun(10000).code, ResultCode::InvalidState);
    FinalRunResult incomplete = game.getFinalResult();
    CHECK(ctx, !incomplete.finalized);
    CHECK(ctx, !incomplete.completed);
    CHECK(ctx, !incomplete.speedrunEligible);
    // Partial progress only: 1 clue (50) + 1 visited location (25) = 75.
    CHECK_EQ(ctx, incomplete.finalScore, 75);

    // Complete the run to test invalid and zero duration edge cases.
    CHECK(ctx, game.travelTo("test_vault").ok());
    CHECK(ctx, game.inspectEvidence("clue_keycard").ok());
    CHECK(ctx, game.openAccusation().ok());
    CHECK(ctx, game.accuse("suspect_alpha").ok());

    // Negative duration is rejected; run remains unfinalized.
    CHECK_EQ(ctx, game.finalizeRun(-1).code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.finalizeRun(-5000).code, ResultCode::InvalidArgument);
    CHECK(ctx, !game.state().runFinalized);

    // Zero duration is accepted for finalizing score, but NOT speedrun eligible.
    CHECK(ctx, game.finalizeRun(0).ok());
    FinalRunResult zeroDur = game.getFinalResult();
    CHECK(ctx, zeroDur.finalized);
    CHECK(ctx, zeroDur.completed);
    CHECK(ctx, zeroDur.accusationCorrect);
    CHECK_EQ(ctx, zeroDur.completionDurationMs, 0LL);
    CHECK_EQ(ctx, zeroDur.finalScore, 900);
    CHECK(ctx, !zeroDur.speedrunEligible);
}

void testConfigurableScoreWeightsAndDeterminism(TestContext& ctx) {
    ScoreConfig custom;
    custom.formulaVersion = "2.0-custom-test";
    custom.baseCompletionPoints = 50;
    custom.correctAccusationPoints = 200;
    custom.pointsPerClue = 10;
    custom.pointsPerVisitedLocation = 5;
    custom.pointsPerInterrogation = 0;
    custom.fullEvidenceBonus = 0;
    custom.fullExplorationBonus = 0;

    GameManager run1(deadair::buildSyntheticEndingTestContent());
    run1.setScoreConfig(custom);
    reachSyntheticCorrectEnding(run1);
    CHECK(ctx, run1.finalizeRun(12345).ok());

    GameManager run2(deadair::buildSyntheticEndingTestContent());
    run2.setScoreConfig(custom);
    reachSyntheticCorrectEnding(run2);
    CHECK(ctx, run2.finalizeRun(12345).ok());

    // Custom score: 2*10 (clues) + 2*5 (locs) + 50 (base) + 200 (correct) + 100 (ending bonus) =
    // 380
    CHECK_EQ(ctx, run1.getFinalResult().finalScore, 380);
    CHECK_EQ(ctx, run1.getFinalResult().scoreFormulaVersion, std::string("2.0-custom-test"));
    CHECK_EQ(ctx, run1.getRunSummary(), run2.getRunSummary());
    CHECK_EQ(ctx, run1.getView(), run2.getView());
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testCompletedCorrectRunAndDurationIndependence);
    RUN_TEST(ctx, testIncorrectRunNeverSpeedrunEligible);
    RUN_TEST(ctx, testIncompleteRunZeroAndInvalidDurations);
    RUN_TEST(ctx, testConfigurableScoreWeightsAndDeterminism);
    return ctx.exitCode();
}
