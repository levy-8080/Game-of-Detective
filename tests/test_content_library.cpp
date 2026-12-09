#include "TestHelpers.h"
#include "deadair/ContentLibrary.h"
#include "deadair/ContentRegistry.h"

#include <string>

namespace {

using deadair::CharacterDef;
using deadair::ChoiceDef;
using deadair::ClueDef;
using deadair::Condition;
using deadair::ConditionType;
using deadair::ContentLibrary;
using deadair::DialogueNodeDef;
using deadair::EndingDef;
using deadair::EndingRule;
using deadair::LocationDef;
using deadair::Result;
using deadair::ResultCode;
using deadair::SceneDef;
using deadair::test::TestContext;

void testEmptyLibraryBehavior(TestContext& ctx) {
    ContentLibrary lib;
    CHECK(ctx, lib.isEmpty());
    CHECK_EQ(ctx, lib.totalCount(), std::size_t{0});
    CHECK(ctx, lib.characters().empty());
    CHECK(ctx, lib.locations().empty());
    CHECK(ctx, lib.clues().empty());
    CHECK(ctx, lib.scenes().empty());
    CHECK(ctx, lib.endings().empty());
    CHECK(ctx, lib.endingRules().empty());

    CHECK(ctx, lib.findCharacter("any_id") == nullptr);
    CHECK(ctx, lib.findLocation("any_id") == nullptr);
    CHECK(ctx, lib.findClue("any_id") == nullptr);
    CHECK(ctx, lib.findScene("any_id") == nullptr);
    CHECK(ctx, lib.findEnding("any_id") == nullptr);
    CHECK(ctx, lib.findDialogueNode("any_scene", "any_node") == nullptr);

    // Production default content is populated as of Milestone M6.
    ContentLibrary prod = deadair::buildDefaultContent();
    CHECK(ctx, !prod.isEmpty());
    CHECK_EQ(ctx, prod.locations().size(), std::size_t{4});
    CHECK_EQ(ctx, prod.endings().size(), std::size_t{4});
}

void testInsertAndLookup(TestContext& ctx) {
    ContentLibrary lib;

    CharacterDef character;
    character.id = "sample_character";
    character.name = "Sample";
    character.isSuspect = true;
    CHECK(ctx, lib.addCharacter(character).ok());

    LocationDef location;
    location.id = "sample_room";
    location.name = "Sample Room";
    CHECK(ctx, lib.addLocation(location).ok());

    ClueDef clue;
    clue.id = "sample_clue";
    clue.name = "Sample Clue";
    clue.locationId = "sample_room";
    CHECK(ctx, lib.addClue(clue).ok());

    ChoiceDef choice;
    choice.id = "sample_choice";
    choice.text = "Ask a question";
    choice.conditions.push_back(Condition{ConditionType::HasClue, "sample_clue", 0});

    DialogueNodeDef node;
    node.id = "start_node";
    node.speakerId = "sample_character";
    node.text = "Placeholder line.";
    node.choices.push_back(choice);

    SceneDef scene;
    scene.id = "sample_scene";
    scene.locationId = "sample_room";
    scene.startNodeId = "start_node";
    scene.nodes.push_back(node);
    CHECK(ctx, lib.addScene(scene).ok());

    EndingDef ending;
    ending.id = "sample_ending";
    ending.title = "Sample Ending";
    CHECK(ctx, lib.addEnding(ending).ok());

    EndingRule rule;
    rule.endingId = "sample_ending";
    rule.accusedId = "*";
    rule.minCluesFound = 1;
    CHECK(ctx, lib.addEndingRule(rule).ok());

    CHECK(ctx, !lib.isEmpty());
    CHECK_EQ(ctx, lib.totalCount(), std::size_t{6});
    CHECK(ctx, lib.findCharacter("sample_character") != nullptr);
    CHECK(ctx, lib.findLocation("sample_room") != nullptr);
    CHECK(ctx, lib.findClue("sample_clue") != nullptr);
    CHECK(ctx, lib.findScene("sample_scene") != nullptr);
    CHECK(ctx, lib.findEnding("sample_ending") != nullptr);
    CHECK(ctx, lib.findDialogueNode("sample_scene", "start_node") != nullptr);
    CHECK(ctx, lib.findDialogueNode("sample_scene", "missing_node") == nullptr);
}

void testInvalidAndDuplicateIdsRejected(TestContext& ctx) {
    ContentLibrary lib;

    // Invalid IDs: empty, uppercase, space, leading digit, too long.
    CHECK_EQ(ctx, lib.addCharacter(CharacterDef{"", "A", "", false, 1.0}).code,
             ResultCode::InvalidArgument);
    CHECK_EQ(ctx, lib.addCharacter(CharacterDef{"UpperCase", "A", "", false, 1.0}).code,
             ResultCode::InvalidArgument);
    CHECK_EQ(ctx, lib.addLocation(LocationDef{"has space", "B", ""}).code,
             ResultCode::InvalidArgument);
    CHECK_EQ(ctx, lib.addClue(ClueDef{"1_starts_digit", "C", "", ""}).code,
             ResultCode::InvalidArgument);
    CHECK_EQ(ctx, lib.addEnding(EndingDef{std::string(65, 'a'), "D", ""}).code,
             ResultCode::InvalidArgument);
    CHECK(ctx, lib.isEmpty());

    // Duplicate character ID is rejected without overwriting the first entry.
    CHECK(ctx, lib.addCharacter(CharacterDef{"dup_id", "First", "", false, 1.0}).ok());
    Result dup = lib.addCharacter(CharacterDef{"dup_id", "Second", "", false, 1.0});
    CHECK_EQ(ctx, dup.code, ResultCode::DuplicateId);
    CHECK_EQ(ctx, lib.characters().size(), std::size_t{1});
    CHECK_EQ(ctx, lib.findCharacter("dup_id")->name, std::string("First"));

    // Duplicate node ID inside a scene is rejected and the scene is not added.
    SceneDef badScene;
    badScene.id = "bad_scene";
    badScene.nodes.push_back(DialogueNodeDef{"same_node", "", "", "Line 1", {}, {}, ""});
    badScene.nodes.push_back(DialogueNodeDef{"same_node", "", "", "Line 2", {}, {}, ""});
    CHECK_EQ(ctx, lib.addScene(badScene).code, ResultCode::DuplicateId);
    CHECK(ctx, lib.findScene("bad_scene") == nullptr);

    // Duplicate choice ID inside a node is rejected.
    SceneDef badChoicesScene;
    badChoicesScene.id = "bad_choice_scene";
    DialogueNodeDef node;
    node.id = "n1";
    node.choices.push_back(ChoiceDef{"same_choice", "A", {}, {}, ""});
    node.choices.push_back(ChoiceDef{"same_choice", "B", {}, {}, ""});
    badChoicesScene.nodes.push_back(node);
    CHECK_EQ(ctx, lib.addScene(badChoicesScene).code, ResultCode::DuplicateId);
    CHECK(ctx, lib.findScene("bad_choice_scene") == nullptr);

    // Ending rule validation.
    EndingRule badRule;
    badRule.endingId = "valid_ending";
    badRule.accusedId = "INVALID";
    CHECK_EQ(ctx, lib.addEndingRule(badRule).code, ResultCode::InvalidArgument);

    EndingRule negativeClues;
    negativeClues.endingId = "valid_ending";
    negativeClues.accusedId = "*";
    negativeClues.minCluesFound = -1;
    CHECK_EQ(ctx, lib.addEndingRule(negativeClues).code, ResultCode::InvalidArgument);
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testEmptyLibraryBehavior);
    RUN_TEST(ctx, testInsertAndLookup);
    RUN_TEST(ctx, testInvalidAndDuplicateIdsRejected);
    return ctx.exitCode();
}
