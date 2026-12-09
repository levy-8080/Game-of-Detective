#include "TestHelpers.h"
#include "deadair/LocationManager.h"

#include <string>

namespace {

using deadair::ContentLibrary;
using deadair::GameState;
using deadair::LocationDef;
using deadair::LocationManager;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

ContentLibrary makeLocationFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Broadcasting Studio", "bg_studio", "", "", true});
    lib.addLocation(LocationDef{"archive", "Audio Archive", "bg_archive", "", "", true});
    lib.addLocation(LocationDef{"basement", "Basement", "bg_basement", "", "", false});
    return lib;
}

void testTravelAndVisitedTracking(TestContext& ctx) {
    ContentLibrary content = makeLocationFixture();
    GameState state;
    LocationManager mgr;

    mgr.initializeUnlockedLocations(content, state);
    state.currentLocationId = "studio";
    mgr.markVisited(state, "studio");

    CHECK(ctx, mgr.isUnlocked(state, "studio"));
    CHECK(ctx, mgr.isUnlocked(state, "archive"));
    CHECK(ctx, !mgr.isUnlocked(state, "basement"));
    CHECK(ctx, mgr.hasVisited(state, "studio"));
    CHECK(ctx, !mgr.hasVisited(state, "archive"));

    // Travelling to an unlocked location updates current location and visited list.
    Result toArchive = mgr.travelTo(content, state, "archive");
    CHECK(ctx, toArchive.ok());
    CHECK_EQ(ctx, state.currentLocationId, std::string("archive"));
    CHECK(ctx, mgr.hasVisited(state, "archive"));
    CHECK_EQ(ctx, state.visitedLocations.size(), std::size_t{2});

    // Returning to a previously visited location does not duplicate visitedLocations.
    CHECK(ctx, mgr.travelTo(content, state, "studio").ok());
    CHECK_EQ(ctx, state.currentLocationId, std::string("studio"));
    CHECK_EQ(ctx, state.visitedLocations.size(), std::size_t{2});
    CHECK_EQ(ctx, state.visitedLocations[0], std::string("studio"));
    CHECK_EQ(ctx, state.visitedLocations[1], std::string("archive"));
}

void testInvalidAndLockedLocationTravel(TestContext& ctx) {
    ContentLibrary content = makeLocationFixture();
    GameState state;
    LocationManager mgr;

    mgr.initializeUnlockedLocations(content, state);
    state.currentLocationId = "studio";
    mgr.markVisited(state, "studio");

    // Nonexistent, invalid, locked, and same-location travel are rejected.
    CHECK_EQ(ctx, mgr.travelTo(content, state, "missing_room").code, ResultCode::UnknownId);
    CHECK_EQ(ctx, mgr.travelTo(content, state, "Bad Room").code, ResultCode::InvalidArgument);
    CHECK_EQ(ctx, mgr.travelTo(content, state, "basement").code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, mgr.travelTo(content, state, "studio").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, state.currentLocationId, std::string("studio"));

    // Unlocking the locked location allows travelling there.
    CHECK(ctx, mgr.unlockLocation(content, state, "basement").ok());
    CHECK(ctx, mgr.isUnlocked(state, "basement"));
    CHECK(ctx, mgr.travelTo(content, state, "basement").ok());
    CHECK_EQ(ctx, state.currentLocationId, std::string("basement"));
    CHECK(ctx, mgr.hasVisited(state, "basement"));
    CHECK_EQ(ctx, state.visitedLocations.size(), std::size_t{2});
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testTravelAndVisitedTracking);
    RUN_TEST(ctx, testInvalidAndLockedLocationTravel);
    return ctx.exitCode();
}
