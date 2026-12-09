#include "TestHelpers.h"
#include "deadair/DecisionManager.h"

#include <string>
#include <vector>

namespace {

using deadair::CharacterDef;
using deadair::ClueDef;
using deadair::Condition;
using deadair::ConditionType;
using deadair::ContentLibrary;
using deadair::DecisionManager;
using deadair::DialogueNodeDef;
using deadair::Effect;
using deadair::EffectType;
using deadair::GamePhase;
using deadair::GameState;
using deadair::LocationDef;
using deadair::ResultCode;
using deadair::SceneDef;
using deadair::test::TestContext;

ContentLibrary makeDecisionFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg_studio", "", "", true});
    lib.addLocation(LocationDef{"basement", "Basement", "bg_basement", "", "", false});
    lib.addCharacter(CharacterDef{"felix_marr", "Felix Marr", "Engineer", true, 1.0, "studio", ""});
    lib.addClue(ClueDef{"tape_gap", "Tape Gap", "17-second gap.", "studio"});

    SceneDef nextScene;
    nextScene.id = "followup_scene";
    nextScene.locationId = "studio";
    nextScene.startNodeId = "n1";
    nextScene.nodes.push_back(DialogueNodeDef{"n1", "", "", "Next.", {}, {}, ""});
    lib.addScene(nextScene);
    return lib;
}

void testConditionEvaluation(TestContext& ctx) {
    DecisionManager mgr;
    GameState state;

    // Empty condition list is always true.
    CHECK(ctx, mgr.evaluateConditions(state, {}));

    // Initial negative/positive checks.
    CHECK(ctx, !mgr.evaluateCondition(state, Condition{ConditionType::HasClue, "tape_gap", 0}));
    CHECK(ctx, mgr.evaluateCondition(state, Condition{ConditionType::LacksClue, "tape_gap", 0}));
    CHECK(ctx, !mgr.evaluateCondition(state, Condition{ConditionType::FlagSet, "flag_a", 0}));
    CHECK(ctx, mgr.evaluateCondition(state, Condition{ConditionType::FlagNotSet, "flag_a", 0}));
    CHECK(ctx,
          !mgr.evaluateCondition(state, Condition{ConditionType::VisitedLocation, "studio", 0}));
    CHECK(ctx, !mgr.evaluateCondition(
                   state, Condition{ConditionType::InterrogatedCharacter, "felix_marr", 0}));
    CHECK(ctx, mgr.evaluateCondition(
                   state, Condition{ConditionType::NotInterrogatedCharacter, "felix_marr", 0}));
    CHECK(ctx,
          !mgr.evaluateCondition(state, Condition{ConditionType::TrustAtLeast, "felix_marr", 1}));
    CHECK(ctx,
          mgr.evaluateCondition(state, Condition{ConditionType::TrustAtLeast, "felix_marr", 0}));

    // Update state and verify conditions flip accordingly.
    state.discoveredEvidence.push_back("tape_gap");
    state.visitedLocations.push_back("studio");
    state.interrogatedCharacters.push_back("felix_marr");
    state.flags["flag_a"] = true;
    state.characterTrust["felix_marr"] = 2;

    std::vector<Condition> allMustPass = {
        Condition{ConditionType::HasClue, "tape_gap", 0},
        Condition{ConditionType::VisitedLocation, "studio", 0},
        Condition{ConditionType::InterrogatedCharacter, "felix_marr", 0},
        Condition{ConditionType::FlagSet, "flag_a", 0},
        Condition{ConditionType::TrustAtLeast, "felix_marr", 2},
    };
    CHECK(ctx, mgr.evaluateConditions(state, allMustPass));

    // One failing condition makes the whole list fail.
    allMustPass.push_back(Condition{ConditionType::FlagSet, "missing_flag", 0});
    CHECK(ctx, !mgr.evaluateConditions(state, allMustPass));
}

void testEffectApplication(TestContext& ctx) {
    ContentLibrary content = makeDecisionFixture();
    DecisionManager mgr;
    GameState state;

    std::string requestedScene;
    std::vector<Effect> effects = {
        Effect{EffectType::AddClue, "tape_gap", 0},
        Effect{EffectType::SetFlag, "saw_gap", 0},
        Effect{EffectType::ChangeTrust, "felix_marr", -2},
        Effect{EffectType::UnlockLocation, "basement", 0},
        Effect{EffectType::RevealSecret, "felix_marr", 0},
        Effect{EffectType::MarkInterrogated, "felix_marr", 0},
        Effect{EffectType::PlayCue, "static_burst", 0},
        Effect{EffectType::GoToScene, "followup_scene", 0},
    };

    CHECK(ctx, mgr.applyEffects(content, state, effects, &requestedScene).ok());
    CHECK_EQ(ctx, state.discoveredEvidence.size(), std::size_t{1});
    CHECK(ctx, mgr.hasFlag(state, "saw_gap"));
    CHECK_EQ(ctx, state.characterTrust["felix_marr"], -2);
    CHECK_EQ(ctx, state.unlockedLocations.size(), std::size_t{1});
    CHECK_EQ(ctx, state.revealedSecrets.size(), std::size_t{1});
    CHECK_EQ(ctx, state.interrogatedCharacters.size(), std::size_t{1});
    CHECK_EQ(ctx, state.audioCues.size(), std::size_t{1});
    CHECK_EQ(ctx, requestedScene, std::string("followup_scene"));

    // ClearFlag flips an existing flag to false.
    CHECK(ctx, mgr.applyEffect(content, state, Effect{EffectType::ClearFlag, "saw_gap", 0}).ok());
    CHECK(ctx, !mgr.hasFlag(state, "saw_gap"));

    // GoToScene without out-param updates state directly.
    CHECK(ctx,
          mgr.applyEffect(content, state, Effect{EffectType::GoToScene, "followup_scene", 0}).ok());
    CHECK_EQ(ctx, state.phase, GamePhase::Scene);
    CHECK_EQ(ctx, state.currentSceneId, std::string("followup_scene"));

    // Unknown references and invalid IDs fail cleanly.
    CHECK_EQ(ctx, mgr.applyEffect(content, state, Effect{EffectType::AddClue, "no_clue", 0}).code,
             ResultCode::UnknownId);
    CHECK_EQ(ctx, mgr.applyEffect(content, state, Effect{EffectType::SetFlag, "BAD FLAG", 0}).code,
             ResultCode::InvalidArgument);
    CHECK_EQ(ctx,
             mgr.applyEffect(content, state, Effect{EffectType::GoToScene, "no_scene", 0}).code,
             ResultCode::UnknownId);
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testConditionEvaluation);
    RUN_TEST(ctx, testEffectApplication);
    return ctx.exitCode();
}
