#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/EndingManager.h"

#include <string>

namespace {

using deadair::AccusationMatch;
using deadair::CharacterDef;
using deadair::ClueDef;
using deadair::Condition;
using deadair::ConditionType;
using deadair::ContentLibrary;
using deadair::EndingDef;
using deadair::EndingManager;
using deadair::EndingRule;
using deadair::GameState;
using deadair::LocationDef;
using deadair::Result;
using deadair::ResultCode;
using deadair::test::TestContext;

ContentLibrary makeEndingFixture() {
    ContentLibrary lib;
    lib.addLocation(LocationDef{"room_a", "Room A", "bg_a", "", "", true});
    lib.addCharacter(CharacterDef{"suspect_a", "Suspect A", "Role", true, 1.0, "room_a", ""});
    lib.addCharacter(CharacterDef{"suspect_b", "Suspect B", "Role", true, 1.0, "room_a", ""});
    lib.addClue(ClueDef{"clue_1", "Clue 1", "Desc 1", "room_a"});
    lib.addClue(ClueDef{"clue_2", "Clue 2", "Desc 2", "room_a"});

    lib.addEnding(EndingDef{"the_last_broadcast", "The Last Broadcast", "True slot", 100});
    lib.addEnding(EndingDef{"the_wrong_accusation", "The Wrong Accusation", "Wrong slot", 0});
    lib.addEnding(EndingDef{"dead_air", "Dead Air", "Bad slot", 0});
    lib.addEnding(EndingDef{"the_sixth_voice", "The Sixth Voice", "Secret slot", 150});
    return lib;
}

void testPriorityAndConditionSelection(TestContext& ctx) {
    ContentLibrary lib = makeEndingFixture();

    // Add lower-priority rule BEFORE higher-priority rule to prove priority
    // controls selection rather than insertion order.
    EndingRule lowRule;
    lowRule.endingId = "the_last_broadcast";
    lowRule.accusedId = "*";
    lowRule.accusationMatch = AccusationMatch::Correct;
    lowRule.minCluesFound = 1;
    lowRule.priority = 10;
    CHECK(ctx, lib.addEndingRule(lowRule).ok());

    EndingRule highRule;
    highRule.endingId = "the_sixth_voice";
    highRule.accusedId = "*";
    highRule.accusationMatch = AccusationMatch::Correct;
    highRule.minCluesFound = 2;
    highRule.conditions.push_back(Condition{ConditionType::FlagSet, "secret_found", 0});
    highRule.priority = 50;
    CHECK(ctx, lib.addEndingRule(highRule).ok());

    EndingManager mgr;
    GameState state;
    state.discoveredEvidence = {"clue_1", "clue_2"};
    state.flags["secret_found"] = true;

    std::string endingId;
    Result res = mgr.evaluate(lib, state, "suspect_a", true, endingId);
    CHECK(ctx, res.ok());
    CHECK_EQ(ctx, endingId, std::string("the_sixth_voice"));

    // Without secret_found, only the lower-priority rule matches.
    state.flags["secret_found"] = false;
    res = mgr.evaluate(lib, state, "suspect_a", true, endingId);
    CHECK(ctx, res.ok());
    CHECK_EQ(ctx, endingId, std::string("the_last_broadcast"));

    // Deterministic repeated evaluation returns identical output.
    std::string secondEndingId;
    CHECK(ctx, mgr.evaluate(lib, state, "suspect_a", true, secondEndingId).ok());
    CHECK_EQ(ctx, secondEndingId, endingId);
}

void testNoEligibleEnding(TestContext& ctx) {
    ContentLibrary lib = makeEndingFixture();

    EndingRule strictRule;
    strictRule.endingId = "the_last_broadcast";
    strictRule.accusedId = "suspect_a";
    strictRule.accusationMatch = AccusationMatch::Correct;
    strictRule.minCluesFound = 2;
    strictRule.priority = 10;
    CHECK(ctx, lib.addEndingRule(strictRule).ok());

    EndingManager mgr;
    GameState state;
    state.discoveredEvidence = {"clue_1"}; // fewer than required 2 clues

    std::string endingId = "sentinel";
    Result res = mgr.evaluate(lib, state, "suspect_a", true, endingId);
    CHECK(ctx, !res.ok());
    CHECK_EQ(ctx, res.code, ResultCode::InvalidState);
    CHECK(ctx, endingId.empty());
}

void testEqualPriorityAmbiguityRejected(TestContext& ctx) {
    ContentLibrary lib = makeEndingFixture();

    EndingRule ruleA;
    ruleA.endingId = "the_last_broadcast";
    ruleA.accusedId = "*";
    ruleA.accusationMatch = AccusationMatch::Correct;
    ruleA.priority = 25;
    CHECK(ctx, lib.addEndingRule(ruleA).ok());

    EndingRule ruleB;
    ruleB.endingId = "the_sixth_voice";
    ruleB.accusedId = "*";
    ruleB.accusationMatch = AccusationMatch::Correct;
    ruleB.priority = 25; // equal highest priority -> must report Ambiguous
    CHECK(ctx, lib.addEndingRule(ruleB).ok());

    EndingManager mgr;
    GameState state;
    std::string endingId;
    Result res = mgr.evaluate(lib, state, "suspect_a", true, endingId);
    CHECK(ctx, !res.ok());
    CHECK_EQ(ctx, res.code, ResultCode::Ambiguous);
    CHECK(ctx, endingId.empty());
    CHECK_STR_CONTAINS(ctx, res.message, "the_last_broadcast");
    CHECK_STR_CONTAINS(ctx, res.message, "the_sixth_voice");
}

void testInvalidEndingConfigurationRejected(TestContext& ctx) {
    EndingManager mgr;
    GameState state;
    std::string endingId;

    // Empty content -> InvalidState.
    ContentLibrary empty;
    CHECK_EQ(ctx, mgr.evaluate(empty, state, "suspect_a", true, endingId).code,
             ResultCode::InvalidState);

    // Rule referencing missing EndingDef -> UnknownId.
    ContentLibrary broken = makeEndingFixture();
    EndingRule missingEnding;
    missingEnding.endingId = "nonexistent_ending";
    missingEnding.accusedId = "*";
    CHECK(ctx, broken.addEndingRule(missingEnding).ok());

    Result res = mgr.evaluate(broken, state, "suspect_a", true, endingId);
    CHECK(ctx, !res.ok());
    CHECK_EQ(ctx, res.code, ResultCode::UnknownId);
    CHECK_STR_CONTAINS(ctx, res.message, "nonexistent_ending");

    // Rule referencing missing character -> UnknownId.
    ContentLibrary brokenChar = makeEndingFixture();
    EndingRule missingChar;
    missingChar.endingId = "dead_air";
    missingChar.accusedId = "missing_person";
    CHECK(ctx, brokenChar.addEndingRule(missingChar).ok());

    Result resChar = mgr.evaluate(brokenChar, state, "suspect_a", true, endingId);
    CHECK(ctx, !resChar.ok());
    CHECK_EQ(ctx, resChar.code, ResultCode::UnknownId);
    CHECK_STR_CONTAINS(ctx, resChar.message, "missing_person");
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testPriorityAndConditionSelection);
    RUN_TEST(ctx, testNoEligibleEnding);
    RUN_TEST(ctx, testEqualPriorityAmbiguityRejected);
    RUN_TEST(ctx, testInvalidEndingConfigurationRejected);
    return ctx.exitCode();
}
