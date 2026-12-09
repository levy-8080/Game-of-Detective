#include "TestHelpers.h"
#include "deadair/CharacterManager.h"

#include <string>

namespace {

using deadair::CharacterDef;
using deadair::CharacterManager;
using deadair::ContentLibrary;
using deadair::DialogueNodeDef;
using deadair::GameState;
using deadair::LocationDef;
using deadair::Result;
using deadair::ResultCode;
using deadair::SceneDef;
using deadair::test::TestContext;

ContentLibrary makeCharacterFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg_studio", "", "", true});
    lib.addLocation(LocationDef{"archive", "Archive", "bg_archive", "", "", true});

    SceneDef talkScene;
    talkScene.id = "felix_talk";
    talkScene.locationId = "studio";
    talkScene.startNodeId = "n1";
    talkScene.nodes.push_back(DialogueNodeDef{"n1", "felix_marr", "nervous", "Hello.", {}, {}, ""});
    lib.addScene(talkScene);

    lib.addCharacter(
        CharacterDef{"felix_marr", "Felix Marr", "Engineer", true, 1.0, "studio", "felix_talk"});
    lib.addCharacter(
        CharacterDef{"silent_npc", "Silent NPC", "Witness", false, 1.0, "archive", ""});
    return lib;
}

void testLookupAndLocationAvailability(TestContext& ctx) {
    ContentLibrary content = makeCharacterFixture();
    GameState state;
    state.currentLocationId = "studio";
    CharacterManager mgr;

    CHECK(ctx, mgr.findCharacter(content, "felix_marr") != nullptr);
    CHECK(ctx, mgr.findCharacter(content, "ghost") == nullptr);

    CHECK(ctx, mgr.isAvailableAtCurrentLocation(content, state, "felix_marr"));
    CHECK(ctx, !mgr.isAvailableAtCurrentLocation(content, state, "silent_npc"));
    CHECK(ctx, !mgr.isAvailableAtCurrentLocation(content, state, "unknown_person"));

    auto inStudio = mgr.getCharactersAtLocation(content, "studio");
    CHECK_EQ(ctx, inStudio.size(), std::size_t{1});
    CHECK_EQ(ctx, inStudio[0]->id, std::string("felix_marr"));
}

void testInterrogationTrackingAndErrors(TestContext& ctx) {
    ContentLibrary content = makeCharacterFixture();
    GameState state;
    state.currentLocationId = "studio";
    CharacterManager mgr;

    // Unknown and invalid character IDs are rejected.
    CHECK_EQ(ctx, mgr.startInterrogation(content, state, "nobody").code, ResultCode::UnknownId);
    CHECK_EQ(ctx, mgr.startInterrogation(content, state, "Bad Name").code,
             ResultCode::InvalidArgument);

    // Character in another room is not available.
    CHECK_EQ(ctx, mgr.startInterrogation(content, state, "silent_npc").code,
             ResultCode::NotAvailable);

    // Character present without a dialogue scene is not available.
    state.currentLocationId = "archive";
    CHECK_EQ(ctx, mgr.startInterrogation(content, state, "silent_npc").code,
             ResultCode::NotAvailable);

    // Valid interrogation marks character interrogated and sets currentCharacterId.
    state.currentLocationId = "studio";
    CHECK(ctx, !mgr.hasInterrogated(state, "felix_marr"));
    Result ok = mgr.startInterrogation(content, state, "felix_marr");
    CHECK(ctx, ok.ok());
    CHECK(ctx, mgr.hasInterrogated(state, "felix_marr"));
    CHECK_EQ(ctx, state.currentCharacterId, std::string("felix_marr"));
    CHECK_EQ(ctx, state.interrogatedCharacters.size(), std::size_t{1});

    // Interrogate again: succeeds without duplicating entry.
    CHECK(ctx, mgr.startInterrogation(content, state, "felix_marr").ok());
    CHECK_EQ(ctx, state.interrogatedCharacters.size(), std::size_t{1});
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testLookupAndLocationAvailability);
    RUN_TEST(ctx, testInterrogationTrackingAndErrors);
    return ctx.exitCode();
}
