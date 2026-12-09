#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/StoryValidator.h"

#include <string>

namespace {

using deadair::CharacterDef;
using deadair::ChoiceDef;
using deadair::ClueDef;
using deadair::Condition;
using deadair::ConditionType;
using deadair::ContentLibrary;
using deadair::DialogueNodeDef;
using deadair::Effect;
using deadair::EffectType;
using deadair::EndingRule;
using deadair::LocationDef;
using deadair::SceneDef;
using deadair::StoryValidator;
using deadair::ValidationReport;
using deadair::test::TestContext;

bool hasErrorMentioning(const ValidationReport& report, const std::string& token) {
    for (const std::string& err : report.errors) {
        if (err.find(token) != std::string::npos) {
            return true;
        }
    }
    return false;
}

void testPrototypeSyntheticAndProductionContentAreValid(TestContext& ctx) {
    StoryValidator validator;
    ContentLibrary prototype = deadair::buildPrototypeContent();
    ValidationReport protoReport = validator.validate(prototype);
    CHECK(ctx, protoReport.ok());
    CHECK(ctx, protoReport.toResult().ok());

    ContentLibrary synthetic = deadair::buildSyntheticEndingTestContent();
    ValidationReport synthReport = validator.validate(synthetic);
    CHECK(ctx, synthReport.ok());
    CHECK(ctx, synthReport.toResult().ok());

    ContentLibrary production = deadair::buildDefaultContent();
    ValidationReport prodReport = validator.validate(production);
    CHECK(ctx, prodReport.ok());
    CHECK(ctx, prodReport.toResult().ok());
}

void testDetectsInvalidCaseSolution(TestContext& ctx) {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg", "", "", true});
    lib.addCharacter(CharacterDef{"witness_only", "Witness", "Witness", false, 1.0, "studio", ""});
    lib.setStartLocation("studio");

    deadair::CaseSolutionDef badSolution;
    badSolution.correctSuspectId = "witness_only"; // not marked isSuspect
    badSolution.minCluesToOpenAccusation = -2;
    lib.setCaseSolution(badSolution);

    StoryValidator validator;
    ValidationReport report = validator.validate(lib);
    CHECK(ctx, !report.ok());
    CHECK(ctx, hasErrorMentioning(report, "witness_only"));
    CHECK(ctx, hasErrorMentioning(report, "minCluesToOpenAccusation"));
}

void testEmptyContentLibraryIsRejected(TestContext& ctx) {
    StoryValidator validator;
    ContentLibrary empty;
    ValidationReport report = validator.validate(empty);
    CHECK(ctx, !report.ok());
    CHECK(ctx, !report.toResult().ok());
}

void testDetectsInvalidStartingLocationAndScene(TestContext& ctx) {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg", "", "", true});
    lib.setStartLocation("missing_start");
    lib.setStartScene("missing_intro");

    StoryValidator validator;
    ValidationReport report = validator.validate(lib);
    CHECK(ctx, !report.ok());
    CHECK(ctx, hasErrorMentioning(report, "missing_start"));
    CHECK(ctx, hasErrorMentioning(report, "missing_intro"));
}

void testDetectsBrokenReferencesAcrossAllEntityTypes(TestContext& ctx) {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"studio", "Studio", "bg", "", "missing_entry_scene", true});
    lib.addCharacter(
        CharacterDef{"felix", "Felix", "Engineer", true, 1.0, "missing_loc", "missing_talk_scene"});
    lib.addClue(ClueDef{"tape", "Tape", "Desc", "missing_clue_loc"});

    SceneDef brokenScene;
    brokenScene.id = "broken_scene";
    brokenScene.locationId = "missing_scene_loc";
    brokenScene.startNodeId = "missing_start_node";

    DialogueNodeDef node;
    node.id = "node_one";
    node.speakerId = "missing_speaker";
    node.nextNodeId = "missing_next_node";
    node.onEnter.push_back(Effect{EffectType::AddClue, "missing_clue_eff", 0});
    node.onEnter.push_back(Effect{EffectType::GoToScene, "missing_goto_scene", 0});
    node.onEnter.push_back(Effect{EffectType::SetFlag, "BAD FLAG", 0});

    ChoiceDef badChoice;
    badChoice.id = "bad_choice";
    badChoice.text = "Broken choice";
    badChoice.nextNodeId = "missing_choice_target";
    badChoice.conditions.push_back(Condition{ConditionType::HasClue, "missing_cond_clue", 0});
    badChoice.conditions.push_back(
        Condition{ConditionType::VisitedLocation, "missing_cond_loc", 0});
    badChoice.conditions.push_back(
        Condition{ConditionType::InterrogatedCharacter, "missing_cond_char", 0});
    badChoice.effects.push_back(Effect{EffectType::UnlockLocation, "missing_unlock_loc", 0});
    badChoice.effects.push_back(Effect{EffectType::MarkInterrogated, "missing_mark_char", 0});
    node.choices.push_back(badChoice);

    brokenScene.nodes.push_back(node);
    lib.addScene(brokenScene);

    EndingRule badRule;
    badRule.endingId = "missing_ending";
    badRule.accusedId = "missing_accused";
    lib.addEndingRule(badRule);

    lib.setStartLocation("studio");

    StoryValidator validator;
    ValidationReport report = validator.validate(lib);
    CHECK(ctx, !report.ok());
    CHECK(ctx, hasErrorMentioning(report, "missing_entry_scene"));
    CHECK(ctx, hasErrorMentioning(report, "missing_loc"));
    CHECK(ctx, hasErrorMentioning(report, "missing_talk_scene"));
    CHECK(ctx, hasErrorMentioning(report, "missing_clue_loc"));
    CHECK(ctx, hasErrorMentioning(report, "missing_scene_loc"));
    CHECK(ctx, hasErrorMentioning(report, "missing_start_node"));
    CHECK(ctx, hasErrorMentioning(report, "missing_speaker"));
    CHECK(ctx, hasErrorMentioning(report, "missing_next_node"));
    CHECK(ctx, hasErrorMentioning(report, "missing_clue_eff"));
    CHECK(ctx, hasErrorMentioning(report, "missing_goto_scene"));
    CHECK(ctx, hasErrorMentioning(report, "BAD FLAG"));
    CHECK(ctx, hasErrorMentioning(report, "missing_choice_target"));
    CHECK(ctx, hasErrorMentioning(report, "missing_cond_clue"));
    CHECK(ctx, hasErrorMentioning(report, "missing_cond_loc"));
    CHECK(ctx, hasErrorMentioning(report, "missing_cond_char"));
    CHECK(ctx, hasErrorMentioning(report, "missing_unlock_loc"));
    CHECK(ctx, hasErrorMentioning(report, "missing_mark_char"));
    CHECK(ctx, hasErrorMentioning(report, "missing_ending"));
    CHECK(ctx, hasErrorMentioning(report, "missing_accused"));
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testPrototypeSyntheticAndProductionContentAreValid);
    RUN_TEST(ctx, testDetectsInvalidCaseSolution);
    RUN_TEST(ctx, testEmptyContentLibraryIsRejected);
    RUN_TEST(ctx, testDetectsInvalidStartingLocationAndScene);
    RUN_TEST(ctx, testDetectsBrokenReferencesAcrossAllEntityTypes);
    return ctx.exitCode();
}
