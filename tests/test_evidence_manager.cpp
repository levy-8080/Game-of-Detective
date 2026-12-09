#include "TestHelpers.h"
#include "deadair/EvidenceManager.h"

#include <string>

namespace {

using deadair::ClueDef;
using deadair::ContentLibrary;
using deadair::EvidenceManager;
using deadair::GameState;
using deadair::LocationDef;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

ContentLibrary makeEvidenceFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg_studio", "", "", true});
    lib.addLocation(LocationDef{"archive", "Archive", "bg_archive", "", "", true});
    lib.addClue(ClueDef{"tape_gap", "Tape Gap", "17-second gap.", "archive"});
    lib.addClue(ClueDef{"studio_note", "Studio Note", "A note on the desk.", "studio"});
    lib.addClue(ClueDef{"spoken_clue", "Spoken Clue", "Granted in dialogue.", ""});
    return lib;
}

void testDiscoverEvidenceSuccessAndDuplicate(TestContext& ctx) {
    ContentLibrary content = makeEvidenceFixture();
    GameState state;
    state.currentLocationId = "archive";
    EvidenceManager mgr;

    CHECK(ctx, !mgr.hasDiscovered(state, "tape_gap"));
    CHECK_EQ(ctx, mgr.getAvailableAtLocation(content, state, "archive").size(), std::size_t{1});

    Result first = mgr.discover(content, state, "tape_gap");
    CHECK(ctx, first.ok());
    CHECK(ctx, mgr.hasDiscovered(state, "tape_gap"));
    CHECK_EQ(ctx, state.discoveredEvidence.size(), std::size_t{1});
    CHECK_EQ(ctx, state.newEvidence.size(), std::size_t{1});
    CHECK_EQ(ctx, mgr.getDiscovered(content, state).size(), std::size_t{1});
    CHECK_EQ(ctx, mgr.getAvailableAtLocation(content, state, "archive").size(), std::size_t{0});

    // Discovering the same evidence twice must fail and must not duplicate.
    Result second = mgr.discover(content, state, "tape_gap");
    CHECK(ctx, !second.ok());
    CHECK_EQ(ctx, second.code, ResultCode::DuplicateId);
    CHECK_EQ(ctx, state.discoveredEvidence.size(), std::size_t{1});
}

void testDiscoverRejectsWrongLocationUnknownAndInvalid(TestContext& ctx) {
    ContentLibrary content = makeEvidenceFixture();
    GameState state;
    state.currentLocationId = "studio";
    EvidenceManager mgr;

    // Clue belongs to archive, not studio.
    Result wrongLoc = mgr.discover(content, state, "tape_gap");
    CHECK(ctx, !wrongLoc.ok());
    CHECK_EQ(ctx, wrongLoc.code, ResultCode::NotAvailable);
    CHECK(ctx, !mgr.hasDiscovered(state, "tape_gap"));

    // Dialogue-only clue (empty locationId) cannot be discovered by room inspect.
    Result dialogueOnly = mgr.discover(content, state, "spoken_clue");
    CHECK_EQ(ctx, dialogueOnly.code, ResultCode::NotAvailable);

    // Unknown clue and invalid ID format.
    CHECK_EQ(ctx, mgr.discover(content, state, "nonexistent_clue").code, ResultCode::UnknownId);
    CHECK_EQ(ctx, mgr.discover(content, state, "Bad ID").code, ResultCode::InvalidArgument);
    CHECK(ctx, state.discoveredEvidence.empty());
}

void testGrantEvidenceAndOrderPreservation(TestContext& ctx) {
    ContentLibrary content = makeEvidenceFixture();
    GameState state;
    state.currentLocationId = "studio";
    EvidenceManager mgr;

    CHECK(ctx, mgr.discover(content, state, "studio_note").ok());
    CHECK(ctx, mgr.grantEvidence(content, state, "spoken_clue").ok());
    // Re-granting an already discovered clue is idempotent.
    CHECK(ctx, mgr.grantEvidence(content, state, "spoken_clue").ok());
    CHECK_EQ(ctx, mgr.grantEvidence(content, state, "unknown_clue").code, ResultCode::UnknownId);

    auto discovered = mgr.getDiscovered(content, state);
    CHECK_EQ(ctx, discovered.size(), std::size_t{2});
    CHECK_EQ(ctx, discovered[0]->id, std::string("studio_note"));
    CHECK_EQ(ctx, discovered[1]->id, std::string("spoken_clue"));
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testDiscoverEvidenceSuccessAndDuplicate);
    RUN_TEST(ctx, testDiscoverRejectsWrongLocationUnknownAndInvalid);
    RUN_TEST(ctx, testGrantEvidenceAndOrderPreservation);
    return ctx.exitCode();
}
