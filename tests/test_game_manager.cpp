#include "TestHelpers.h"
#include "deadair/GameManager.h"
#include "deadair/Version.h"

#include <string>

namespace {

using deadair::GameManager;
using deadair::GamePhase;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

void testInitialState(TestContext& ctx) {
    GameManager game;

    CHECK_EQ(ctx, game.phase(), GamePhase::NotStarted);
    CHECK(ctx, game.lastResult().ok());
    CHECK_EQ(ctx, game.lastResult().code, ResultCode::Ok);
    CHECK_EQ(ctx, game.getLastError(), std::string(""));
    CHECK_EQ(ctx, game.getLastErrorCode(), std::string("ok"));
    CHECK_EQ(ctx, game.getVersion(), std::string(deadair::kEngineVersion));
    CHECK(ctx, !game.content().isEmpty());

    // An explicitly constructed empty ContentLibrary stays empty.
    GameManager emptyGame{deadair::ContentLibrary{}};
    CHECK(ctx, emptyGame.content().isEmpty());
}

void testInitialViewSnapshot(TestContext& ctx) {
    GameManager game;
    const std::string view = game.getView();

    CHECK(ctx, !view.empty());
    CHECK_EQ(ctx, view.front(), '{');
    CHECK_EQ(ctx, view.back(), '}');

    CHECK_STR_CONTAINS(ctx, view, "\"apiVersion\":1");
    CHECK_STR_CONTAINS(ctx, view,
                       std::string("\"engineVersion\":\"") + deadair::kEngineVersion + "\"");
    CHECK_STR_CONTAINS(ctx, view, "\"phase\":\"not_started\"");
    CHECK_STR_CONTAINS(ctx, view, "\"scene\":null");
    CHECK_STR_CONTAINS(ctx, view, "\"line\":null");
    CHECK_STR_CONTAINS(ctx, view, "\"choices\":[]");
    CHECK_STR_CONTAINS(ctx, view, "\"canAdvance\":false");
    CHECK_STR_CONTAINS(ctx, view, "\"locations\":[]");
    CHECK_STR_CONTAINS(ctx, view, "\"evidence\":[]");
    CHECK_STR_CONTAINS(ctx, view, "\"accusationAvailable\":false");
    CHECK_STR_CONTAINS(ctx, view, "\"ending\":null");
    CHECK_STR_CONTAINS(ctx, view, "\"error\":null");
}

void testInvalidCommandHandling(TestContext& ctx) {
    GameManager game;

    // Empty and badly formatted IDs are rejected with InvalidArgument.
    Result badChoice = game.choose("");
    CHECK(ctx, !badChoice.ok());
    CHECK_EQ(ctx, badChoice.code, ResultCode::InvalidArgument);
    CHECK(ctx, !badChoice.message.empty());
    CHECK_EQ(ctx, game.lastResult().code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.getLastError(), badChoice.message);
    CHECK_EQ(ctx, game.phase(), GamePhase::NotStarted);

    const std::string errorView = game.getView();
    CHECK_STR_CONTAINS(ctx, errorView, "\"error\":{\"code\":\"invalid_argument\"");

    // Quotes inside an invalid ID must still produce properly escaped JSON.
    Result quoteChoice = game.choose("bad\"quote");
    CHECK_EQ(ctx, quoteChoice.code, ResultCode::InvalidArgument);
    CHECK_STR_CONTAINS(ctx, game.getView(), "bad\\\"quote");

    CHECK_EQ(ctx, game.travelTo("UpperCase").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.travelTo("").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.interrogate("Bad Name").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.inspectEvidence("").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.accuse("has spaces").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, game.accuse("9starts_with_digit").code, ResultCode::InvalidArgument);

    // Failed commands must never change the game phase.
    CHECK_EQ(ctx, game.phase(), GamePhase::NotStarted);
}

void testUnstartedAndEmptyContentValidation(TestContext& ctx) {
    GameManager emptyGame{deadair::ContentLibrary{}};

    // An empty ContentLibrary fails StoryValidator before starting a game.
    Result start = emptyGame.newGame();
    CHECK(ctx, !start.ok());
    CHECK_EQ(ctx, start.code, ResultCode::InvalidState);
    CHECK(ctx, !start.message.empty());
    CHECK_EQ(ctx, emptyGame.phase(), GamePhase::NotStarted);
    CHECK_STR_CONTAINS(ctx, emptyGame.getView(), "\"code\":\"invalid_state\"");

    // Gameplay commands on any unstarted session require newGame() first.
    GameManager game;
    CHECK_EQ(ctx, game.advance().code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.choose("valid_choice_id").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.travelTo("valid_location_id").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.interrogate("valid_character_id").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.inspectEvidence("valid_evidence_id").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.openAccusation().code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.accuse("valid_suspect_id").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.finalizeRun(1000).code, ResultCode::InvalidState);
    CHECK_EQ(ctx, game.phase(), GamePhase::NotStarted);

    // Default production content validates and starts cleanly.
    CHECK(ctx, game.newGame().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Scene);
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testInitialState);
    RUN_TEST(ctx, testInitialViewSnapshot);
    RUN_TEST(ctx, testInvalidCommandHandling);
    RUN_TEST(ctx, testUnstartedAndEmptyContentValidation);
    return ctx.exitCode();
}
