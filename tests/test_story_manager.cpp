#include "TestHelpers.h"
#include "deadair/StoryManager.h"

#include <string>

namespace {

using deadair::CharacterDef;
using deadair::ChoiceDef;
using deadair::ContentLibrary;
using deadair::DialogueNodeDef;
using deadair::Effect;
using deadair::EffectType;
using deadair::GamePhase;
using deadair::GameState;
using deadair::LocationDef;
using deadair::ResultCode;
using deadair::SceneDef;
using deadair::StoryManager;
using deadair::test::TestContext;

ContentLibrary makeStoryFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg_studio", "", "", true});
    lib.addLocation(LocationDef{"archive", "Archive", "bg_archive", "", "archive_arrival", true});

    lib.addCharacter(
        CharacterDef{"felix_marr", "Felix Marr", "Engineer", true, 1.0, "studio", "felix_scene"});

    SceneDef archiveArrival;
    archiveArrival.id = "archive_arrival";
    archiveArrival.locationId = "archive";
    archiveArrival.startNodeId = "a1";
    archiveArrival.nodes.push_back(
        DialogueNodeDef{"a1", "", "", "Entered the archive.", {}, {}, ""});
    lib.addScene(archiveArrival);

    SceneDef felixScene;
    felixScene.id = "felix_scene";
    felixScene.locationId = "studio";
    felixScene.startNodeId = "f1";
    DialogueNodeDef f1;
    f1.id = "f1";
    f1.speakerId = "felix_marr";
    f1.text = "Talk to me.";
    ChoiceDef goArchive;
    goArchive.id = "jump_scene";
    goArchive.text = "Follow Felix to the archive";
    goArchive.effects.push_back(Effect{EffectType::GoToScene, "archive_arrival", 0});
    f1.choices.push_back(goArchive);
    felixScene.nodes.push_back(f1);
    lib.addScene(felixScene);

    lib.setStartLocation("studio");
    return lib;
}

void testStoryFlowAndSceneTransitions(TestContext& ctx) {
    ContentLibrary content = makeStoryFixture();
    StoryManager story;
    GameState state;

    // Commands fail cleanly before story starts.
    CHECK_EQ(ctx, story.travelToLocation(content, state, "archive").code, ResultCode::InvalidState);
    CHECK_EQ(ctx, story.startCharacterDialogue(content, state, "felix_marr").code,
             ResultCode::InvalidState);

    CHECK(ctx, story.startStory(content, state).ok());
    CHECK(ctx, state.started);
    CHECK_EQ(ctx, state.phase, GamePhase::Investigation);
    CHECK_EQ(ctx, state.currentLocationId, std::string("studio"));

    // Travelling to archive triggers its entrySceneId.
    CHECK(ctx, story.travelToLocation(content, state, "archive").ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Scene);
    CHECK_EQ(ctx, state.currentLocationId, std::string("archive"));
    CHECK_EQ(ctx, state.currentSceneId, std::string("archive_arrival"));

    // Cannot travel while inside a scene.
    CHECK_EQ(ctx, story.travelToLocation(content, state, "studio").code, ResultCode::InvalidState);

    // Advancing ends archive_arrival and returns to Investigation.
    CHECK(ctx, story.advanceDialogue(content, state).ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Investigation);

    // Travel back to studio, interrogate Felix, and trigger GoToScene choice.
    CHECK(ctx, story.travelToLocation(content, state, "studio").ok());
    CHECK(ctx, story.startCharacterDialogue(content, state, "felix_marr").ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Scene);
    CHECK_EQ(ctx, state.currentCharacterId, std::string("felix_marr"));

    CHECK(ctx, story.selectChoice(content, state, "jump_scene").ok());
    CHECK_EQ(ctx, state.currentSceneId, std::string("archive_arrival"));
    CHECK_EQ(ctx, state.currentLocationId, std::string("archive"));

    CHECK(ctx, story.advanceDialogue(content, state).ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Investigation);
    CHECK(ctx, state.currentCharacterId.empty());
    CHECK_EQ(ctx, state.interrogatedCharacters.size(), std::size_t{1});
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testStoryFlowAndSceneTransitions);
    return ctx.exitCode();
}
