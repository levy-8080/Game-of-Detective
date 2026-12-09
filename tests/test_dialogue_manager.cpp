#include "TestHelpers.h"
#include "deadair/DialogueManager.h"

#include <string>

namespace {

using deadair::CharacterDef;
using deadair::ChoiceDef;
using deadair::ClueDef;
using deadair::Condition;
using deadair::ConditionType;
using deadair::ContentLibrary;
using deadair::DialogueManager;
using deadair::DialogueNodeDef;
using deadair::Effect;
using deadair::EffectType;
using deadair::GamePhase;
using deadair::GameState;
using deadair::LocationDef;
using deadair::Result;
using deadair::ResultCode;
using deadair::SceneDef;
using deadair::test::TestContext;

ContentLibrary makeDialogueFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg_studio", "", "", true});
    lib.addCharacter(
        CharacterDef{"felix_marr", "Felix Marr", "Engineer", true, 1.0, "studio", "talk_scene"});
    lib.addClue(ClueDef{"tape_gap", "Tape Gap", "17-second gap.", "studio"});

    SceneDef scene;
    scene.id = "talk_scene";
    scene.locationId = "studio";
    scene.startNodeId = "intro";

    DialogueNodeDef intro;
    intro.id = "intro";
    intro.speakerId = "felix_marr";
    intro.text = "One two three four five six.";
    intro.onEnter.push_back(Effect{EffectType::SetFlag, "entered_intro", 0});
    intro.nextNodeId = "hub";

    DialogueNodeDef hub;
    hub.id = "hub";
    hub.speakerId = "felix_marr";
    hub.text = "Choose a question.";

    ChoiceDef openChoice;
    openChoice.id = "general_question";
    openChoice.text = "General question";
    openChoice.effects.push_back(Effect{EffectType::SetFlag, "asked_general", 0});
    openChoice.nextNodeId = "";
    hub.choices.push_back(openChoice);

    ChoiceDef lockedChoice;
    lockedChoice.id = "secret_question";
    lockedChoice.text = "Confront about the tape gap";
    lockedChoice.conditions.push_back(Condition{ConditionType::HasClue, "tape_gap", 0});
    lockedChoice.effects.push_back(Effect{EffectType::SetFlag, "confronted", 0});
    lockedChoice.nextNodeId = "confront_reply";
    hub.choices.push_back(lockedChoice);

    DialogueNodeDef reply;
    reply.id = "confront_reply";
    reply.speakerId = "felix_marr";
    reply.text = "You found the gap.";
    reply.nextNodeId = "";

    scene.nodes.push_back(intro);
    scene.nodes.push_back(hub);
    scene.nodes.push_back(reply);
    lib.addScene(scene);
    return lib;
}

void testLinearAdvanceChunksAndLockedChoice(TestContext& ctx) {
    ContentLibrary content = makeDialogueFixture();
    DialogueManager mgr;
    GameState state;

    CHECK(ctx, mgr.startDialogue(content, state, "talk_scene").ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Scene);
    CHECK_EQ(ctx, state.currentDialogueNodeId, std::string("intro"));
    CHECK(ctx, state.flags["entered_intro"]);
    CHECK(ctx, mgr.canAdvance(content, state));

    // Chunks come from TextChunker (~4 words per chunk).
    CHECK_VEC_EQ(ctx, mgr.getCurrentChunks(content, state),
                 (std::vector<std::string>{"One two three four", "five six."}));

    // Advance from linear node to choice hub.
    CHECK(ctx, mgr.advance(content, state).ok());
    CHECK_EQ(ctx, state.currentDialogueNodeId, std::string("hub"));
    CHECK(ctx, !mgr.canAdvance(content, state));

    // Cannot advance when choices are available.
    CHECK_EQ(ctx, mgr.advance(content, state).code, ResultCode::InvalidState);

    // Without clue, only the general question is available; locked choice is rejected.
    auto available = mgr.getAvailableChoices(content, state);
    CHECK_EQ(ctx, available.size(), std::size_t{1});
    CHECK_EQ(ctx, available[0]->id, std::string("general_question"));

    Result locked = mgr.choose(content, state, "secret_question");
    CHECK(ctx, !locked.ok());
    CHECK_EQ(ctx, locked.code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, state.currentDialogueNodeId, std::string("hub"));

    // Unknown and malformed choice IDs are rejected.
    CHECK_EQ(ctx, mgr.choose(content, state, "nonexistent").code, ResultCode::UnknownId);
    CHECK_EQ(ctx, mgr.choose(content, state, "BAD CHOICE").code, ResultCode::InvalidArgument);
}

void testConditionalChoiceUnlocksAndAppliesEffects(TestContext& ctx) {
    ContentLibrary content = makeDialogueFixture();
    DialogueManager mgr;
    GameState state;
    state.discoveredEvidence.push_back("tape_gap");

    CHECK(ctx, mgr.startDialogue(content, state, "talk_scene").ok());
    CHECK(ctx, mgr.advance(content, state).ok());

    auto available = mgr.getAvailableChoices(content, state);
    CHECK_EQ(ctx, available.size(), std::size_t{2});
    CHECK_EQ(ctx, available[1]->id, std::string("secret_question"));

    CHECK(ctx, mgr.choose(content, state, "secret_question").ok());
    CHECK(ctx, state.flags["confronted"]);
    CHECK_EQ(ctx, state.decisionLog.size(), std::size_t{1});
    CHECK_EQ(ctx, state.currentDialogueNodeId, std::string("confront_reply"));

    // Final advance ends the scene and returns to Investigation.
    CHECK(ctx, mgr.advance(content, state).ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Investigation);
    CHECK(ctx, state.currentSceneId.empty());
    CHECK(ctx, state.currentDialogueNodeId.empty());
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testLinearAdvanceChunksAndLockedChoice);
    RUN_TEST(ctx, testConditionalChoiceUnlocksAndAppliesEffects);
    return ctx.exitCode();
}
