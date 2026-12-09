#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"

#include <string>

namespace {

using deadair::ContentLibrary;
using deadair::GameManager;
using deadair::GamePhase;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

void testAccusationBeforeRequirementsAndPhaseGuards(TestContext& ctx) {
    GameManager game(deadair::buildSyntheticEndingTestContent());

    CHECK(ctx, game.newGame().ok());
    // In Scene phase (intro), opening accusation and accusing are rejected.
    CHECK(ctx, !game.isAccusationAvailable());
    CHECK_EQ(ctx, game.openAccusation().code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.accuse("suspect_alpha").code, ResultCode::InvalidState);

    // Enter Investigation phase (0 clues found; synthetic case requires >= 1 clue).
    CHECK(ctx, game.advance().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Investigation);
    CHECK(ctx, !game.isAccusationAvailable());
    CHECK_EQ(ctx, game.openAccusation().code, ResultCode::NotAvailable);
    // Direct accuse() without openAccusation() is also rejected.
    CHECK_EQ(ctx, game.accuse("suspect_alpha").code, ResultCode::InvalidState);

    // Discover 1 clue -> accusation becomes available!
    CHECK(ctx, game.inspectEvidence("clue_ledger").ok());
    CHECK(ctx, game.isAccusationAvailable());
    CHECK_EQ(ctx, game.getAvailableSuspects().size(), std::size_t{2});

    // Open accusation succeeds and transitions phase.
    CHECK(ctx, game.openAccusation().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Accusation);
    // Re-opening accusation while already in Accusation phase is rejected.
    CHECK_EQ(ctx, game.openAccusation().code, ResultCode::InvalidState);

    // Invalid, unknown, and non-suspect accusation targets are rejected.
    CHECK_EQ(ctx, game.accuse("BAD ID").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.accuse("unknown_suspect").code, ResultCode::UnknownId);
    CHECK_EQ(ctx, game.accuse("witness_gamma").code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, game.phase(), GamePhase::Accusation);
}

void testCorrectAndRepeatedAccusation(TestContext& ctx) {
    GameManager game(deadair::buildSyntheticEndingTestContent());
    CHECK(ctx, game.newGame().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.inspectEvidence("clue_ledger").ok());
    CHECK(ctx, game.travelTo("test_vault").ok());
    CHECK(ctx, game.inspectEvidence("clue_keycard").ok());

    CHECK(ctx, game.openAccusation().ok());
    Result res = game.accuse("suspect_alpha");
    CHECK(ctx, res.ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Ending);
    CHECK(ctx, game.state().runCompleted);
    CHECK(ctx, game.state().accusationCorrect);
    CHECK_EQ(ctx, game.state().accusedSuspectId, std::string("suspect_alpha"));
    CHECK_EQ(ctx, game.state().currentEndingId, std::string("the_last_broadcast"));

    // Repeated accusations and gameplay commands after completion are rejected.
    CHECK_EQ(ctx, game.accuse("suspect_beta").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.openAccusation().code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.travelTo("test_lobby").code, ResultCode::InvalidState);
}

void testIncorrectAccusation(TestContext& ctx) {
    GameManager game(deadair::buildSyntheticEndingTestContent());
    CHECK(ctx, game.newGame().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.inspectEvidence("clue_ledger").ok());
    CHECK(ctx, game.travelTo("test_vault").ok());
    CHECK(ctx, game.inspectEvidence("clue_keycard").ok());

    CHECK(ctx, game.openAccusation().ok());
    CHECK(ctx, game.accuse("suspect_beta").ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Ending);
    CHECK(ctx, game.state().runCompleted);
    CHECK(ctx, !game.state().accusationCorrect);
    CHECK_EQ(ctx, game.state().accusedSuspectId, std::string("suspect_beta"));
    CHECK_EQ(ctx, game.state().currentEndingId, std::string("the_wrong_accusation"));
}

void testMissingConfiguredSolutionRejected(TestContext& ctx) {
    // Prototype content intentionally has NO configured canonical culprit.
    GameManager prototypeGame(deadair::buildPrototypeContent());
    CHECK(ctx, !prototypeGame.content().hasCaseSolution());
    CHECK(ctx, prototypeGame.newGame().ok());
    CHECK(ctx, prototypeGame.advance().ok());
    CHECK(ctx, !prototypeGame.isAccusationAvailable());

    Result openRes = prototypeGame.openAccusation();
    CHECK(ctx, !openRes.ok());
    CHECK_EQ(ctx, openRes.code, ResultCode::InvalidState);
    CHECK_STR_CONTAINS(ctx, openRes.message, "no case solution");
    CHECK_EQ(ctx, prototypeGame.phase(), GamePhase::Investigation);
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testAccusationBeforeRequirementsAndPhaseGuards);
    RUN_TEST(ctx, testCorrectAndRepeatedAccusation);
    RUN_TEST(ctx, testIncorrectAccusation);
    RUN_TEST(ctx, testMissingConfiguredSolutionRejected);
    return ctx.exitCode();
}
