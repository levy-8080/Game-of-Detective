#include "TestHelpers.h"
#include "deadair/ContentRegistry.h"
#include "deadair/GameManager.h"
#include "deadair/StoryValidator.h"

#include <string>
#include <vector>

namespace {

using deadair::ContentLibrary;
using deadair::FinalRunResult;
using deadair::GameManager;
using deadair::GamePhase;
using deadair::ResultCode;
using deadair::StoryValidator;
using deadair::ValidationReport;
using deadair::test::TestContext;

void skipIntro(TestContext& ctx, GameManager& game) {
    CHECK(ctx, game.newGame().ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Scene);
    CHECK_EQ(ctx, game.state().currentSceneId, std::string("intro_arrival"));
    CHECK(ctx, game.advance().ok()); // intro_quote
    CHECK(ctx, game.advance().ok()); // intro_studio
    CHECK(ctx, game.advance().ok()); // -> investigation
    CHECK_EQ(ctx, game.phase(), GamePhase::Investigation);
    CHECK_EQ(ctx, game.state().currentLocationId, std::string("broadcasting_studio"));
}

void testProductionContentStructureAndValidation(TestContext& ctx) {
    ContentLibrary content = deadair::buildDefaultContent();
    StoryValidator validator;
    ValidationReport report = validator.validate(content);
    CHECK(ctx, report.ok());
    CHECK(ctx, report.errors.empty());

    // Exact canonical structure: 4 locations, 5 suspects + 1 historical identity,
    // 14 major clues, 6 scenes (54 dialogue nodes), 4 endings, 5 disjoint rules.
    CHECK_EQ(ctx, content.locations().size(), std::size_t{4});
    CHECK_EQ(ctx, content.characters().size(), std::size_t{6});
    CHECK_EQ(ctx, content.clues().size(), std::size_t{14});
    CHECK_EQ(ctx, content.scenes().size(), std::size_t{6});
    CHECK_EQ(ctx, content.endings().size(), std::size_t{4});
    CHECK_EQ(ctx, content.endingRules().size(), std::size_t{5});
    CHECK(ctx, content.hasCaseSolution());

    std::size_t totalNodes = 0;
    for (const deadair::SceneDef& scene : content.scenes()) {
        totalNodes += scene.nodes.size();
    }
    CHECK(ctx, totalNodes >= std::size_t{45} && totalNodes <= std::size_t{70});

    // Verify all 4 locations exist and are open for non-linear exploration.
    for (const char* locId :
         {"broadcasting_studio", "audio_archive", "basement", "records_office"}) {
        const deadair::LocationDef* loc = content.findLocation(locId);
        CHECK(ctx, loc != nullptr);
        CHECK(ctx, loc->initiallyUnlocked);
        CHECK(ctx, !loc->backgroundId.empty());
    }

    // Verify all 5 suspects + historical non-suspect Evelyn Voss.
    GameManager game;
    CHECK_EQ(ctx, game.getAvailableSuspects().size(), std::size_t{5});
    CHECK(ctx, content.findCharacter("nora_vale")->isSuspect);
    CHECK(ctx, content.findCharacter("felix_marr")->isSuspect);
    CHECK(ctx, content.findCharacter("saira_rahman")->isSuspect);
    CHECK(ctx, content.findCharacter("jonah_pike")->isSuspect);
    CHECK(ctx, content.findCharacter("arthur_hale")->isSuspect);
    CHECK(ctx, !content.findCharacter("evelyn_voss")->isSuspect);
}

void testConditionalDialogueLocksAndUnlocksAcrossCast(TestContext& ctx) {
    GameManager game;
    skipIntro(ctx, game);

    // Accusation locked at 0 clues.
    CHECK(ctx, !game.isAccusationAvailable());
    CHECK_EQ(ctx, game.openAccusation().code, ResultCode::NotAvailable);

    // Before finding evidence, Nora's timer, identity, and sixth-voice choices are locked.
    CHECK(ctx, game.interrogate("nora_vale").ok());
    CHECK_EQ(ctx, game.choose("nora_press_timer").code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, game.choose("nora_reveal_evelyn").code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, game.choose("nora_confront_sixth_voice").code, ResultCode::NotAvailable);
    CHECK(ctx, game.choose("nora_leave").ok());

    // Explore in reverse order (Records Office -> Basement -> Audio Archive) to prove
    // non-linear room order produces zero softlocks.
    CHECK(ctx, game.travelTo("records_office").ok());
    CHECK(ctx, game.interrogate("saira_rahman").ok());
    CHECK_EQ(ctx, game.choose("saira_confront_report").code, ResultCode::NotAvailable);
    CHECK_EQ(ctx, game.choose("saira_confront_evelyn").code, ResultCode::NotAvailable);
    CHECK(ctx, game.choose("saira_leave").ok());

    CHECK(ctx, game.inspectEvidence("john_doe_medical_report").ok());
    CHECK(ctx, game.inspectEvidence("kestrel_expunged_record").ok());
    CHECK(ctx, game.inspectEvidence("sealed_case_file").ok());

    // Confronting Saira with report unlocks her confession, while Evelyn card still needs photo.
    CHECK(ctx, game.interrogate("saira_rahman").ok());
    CHECK_EQ(ctx, game.choose("saira_confront_evelyn").code, ResultCode::NotAvailable);
    CHECK(ctx, game.choose("saira_confront_report").ok());
    CHECK(ctx, game.hasFlag("confronted_saira_report"));
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("saira_leave").ok());

    // Basement: Jonah's CCTV branch locked until cctv_override_log is inspected.
    CHECK(ctx, game.travelTo("basement").ok());
    CHECK(ctx, game.interrogate("jonah_pike").ok());
    CHECK_EQ(ctx, game.choose("jonah_confront_cctv").code, ResultCode::NotAvailable);
    CHECK(ctx, game.choose("jonah_leave").ok());

    CHECK(ctx, game.inspectEvidence("cctv_override_log").ok());
    CHECK(ctx, game.inspectEvidence("basement_intercom_log").ok());
    CHECK(ctx, game.inspectEvidence("crawlspace_journal").ok());
    CHECK(ctx, game.interrogate("jonah_pike").ok());
    CHECK(ctx, game.choose("jonah_confront_cctv").ok());
    CHECK(ctx, game.hasFlag("jonah_confirmed_sixth_visitor"));
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("jonah_leave").ok());

    // Audio Archive: Felix's order branch grants sixth_voice_fragment only with tape + memo.
    CHECK(ctx, game.travelTo("audio_archive").ok());
    CHECK(ctx, game.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, game.interrogate("felix_marr").ok());
    CHECK_EQ(ctx, game.choose("felix_confront_order").code, ResultCode::NotAvailable);
    CHECK(ctx, game.choose("felix_leave").ok());

    CHECK(ctx, game.inspectEvidence("edit_order_slip").ok());
    CHECK(ctx, game.inspectEvidence("listener_call_ledger").ok());
    CHECK(ctx, game.interrogate("felix_marr").ok());
    CHECK(ctx, game.choose("felix_confront_order").ok());
    CHECK(ctx, game.advance().ok()); // felix_handover -> grants sixth_voice_fragment
    CHECK(ctx, game.advance().ok()); // felix_handover_note
    CHECK(ctx, game.advance().ok()); // back to felix_hub
    // Now sixth_voice_fragment is owned, so felix_confront_order cannot repeat infinitely.
    CHECK_EQ(ctx, game.choose("felix_confront_order").code, ResultCode::NotAvailable);
    CHECK(ctx, game.choose("felix_leave").ok());
}

void testTrueEndingTheLastBroadcastWithoutAllClues(TestContext& ctx) {
    GameManager game;
    skipIntro(ctx, game);

    // Gather 5 clues including the 3 core proofs (leaving 9 optional clues undiscovered).
    CHECK(ctx, game.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, game.travelTo("audio_archive").ok());
    CHECK(ctx, game.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, game.inspectEvidence("edit_order_slip").ok());
    CHECK(ctx, game.travelTo("basement").ok());
    CHECK(ctx, game.inspectEvidence("cctv_override_log").ok());
    CHECK(ctx, game.travelTo("records_office").ok());
    CHECK(ctx, game.inspectEvidence("sealed_case_file").ok());

    // Verify secret solution is NEVER leaked in getView() prior to accusation.
    const std::string preView = game.getView();
    CHECK_EQ(ctx, preView.find("correctSuspectId"), std::string::npos);

    CHECK(ctx, game.isAccusationAvailable());
    CHECK(ctx, game.openAccusation().ok());
    // Historical non-suspect Evelyn Voss cannot be accused.
    CHECK_EQ(ctx, game.accuse("evelyn_voss").code, ResultCode::NotAvailable);

    CHECK(ctx, game.accuse("arthur_hale").ok());
    CHECK_EQ(ctx, game.phase(), GamePhase::Ending);
    CHECK_EQ(ctx, game.state().currentEndingId, std::string("the_last_broadcast"));
    CHECK(ctx, game.state().accusationCorrect);

    CHECK(ctx, game.finalizeRun(92000).ok());
    FinalRunResult res = game.getFinalResult();
    CHECK(ctx, res.finalized);
    CHECK(ctx, res.completed);
    CHECK(ctx, res.accusationCorrect);
    CHECK(ctx, res.speedrunEligible);
    // 5*50 + 4*25 + 100 + 500 + 50 (all 4 locs) + 100 (ending bonus) = 1100
    CHECK_EQ(ctx, res.finalScore, 1100);
}

void testWrongAccusationAndNoSolutionLeak(TestContext& ctx) {
    GameManager game;
    skipIntro(ctx, game);

    CHECK(ctx, game.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, game.inspectEvidence("burner_call_log").ok());
    CHECK(ctx, game.inspectEvidence("throat_scar_photo").ok());
    CHECK(ctx, game.travelTo("audio_archive").ok());
    CHECK(ctx, game.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, game.inspectEvidence("edit_order_slip").ok());

    CHECK(ctx, game.openAccusation().ok());
    CHECK(ctx, game.accuse("nora_vale").ok());
    CHECK_EQ(ctx, game.state().currentEndingId, std::string("the_wrong_accusation"));
    CHECK(ctx, !game.state().accusationCorrect);
    CHECK(ctx, game.finalizeRun(40000).ok());

    FinalRunResult res = game.getFinalResult();
    CHECK(ctx, !res.speedrunEligible);
    // 5*50 + 2*25 + 100 = 400
    CHECK_EQ(ctx, res.finalScore, 400);

    // Run summary and view must never expose correctSuspectId or leak culprit ID in summary.
    const std::string summary = game.getRunSummary();
    CHECK_EQ(ctx, summary.find("correctSuspectId"), std::string::npos);
    CHECK_EQ(ctx, summary.find("arthur_hale"), std::string::npos);
    CHECK_EQ(ctx, game.getView().find("correctSuspectId"), std::string::npos);
}

void testDeadAirRushedAndUncorroboratedPaths(TestContext& ctx) {
    // Path A: Rushed accusation with 1 clue (even guessing Arthur Hale -> Dead Air, NOT speedrun).
    GameManager rushed;
    skipIntro(ctx, rushed);
    CHECK(ctx, rushed.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, rushed.openAccusation().ok());
    CHECK(ctx, rushed.accuse("arthur_hale").ok());
    CHECK_EQ(ctx, rushed.state().currentEndingId, std::string("dead_air"));
    CHECK(ctx, rushed.finalizeRun(10000).ok());
    CHECK(ctx, !rushed.getFinalResult().speedrunEligible);
    // 1*50 + 1*25 + 100 = 175 (no solved-case +500 bonus on Dead Air!)
    CHECK_EQ(ctx, rushed.getFinalResult().finalScore, 175);

    // Path B: 5 clues collected, accusing Hale, but missing sealed_case_file -> Dead Air.
    GameManager unproven;
    skipIntro(ctx, unproven);
    CHECK(ctx, unproven.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, unproven.inspectEvidence("burner_call_log").ok());
    CHECK(ctx, unproven.inspectEvidence("throat_scar_photo").ok());
    CHECK(ctx, unproven.travelTo("audio_archive").ok());
    CHECK(ctx, unproven.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, unproven.inspectEvidence("edit_order_slip").ok());
    CHECK(ctx, unproven.openAccusation().ok());
    CHECK(ctx, unproven.accuse("arthur_hale").ok());
    CHECK_EQ(ctx, unproven.state().currentEndingId, std::string("dead_air"));
    CHECK(ctx, unproven.finalizeRun(55000).ok());
    CHECK(ctx, !unproven.getFinalResult().speedrunEligible);
    CHECK_EQ(ctx, unproven.getFinalResult().finalScore, 400);
}

void testSecretEndingTheSixthVoiceFullRoute(TestContext& ctx) {
    GameManager game;
    skipIntro(ctx, game);

    // Studio (3 clues)
    CHECK(ctx, game.inspectEvidence("invitation_bundle").ok());
    CHECK(ctx, game.inspectEvidence("burner_call_log").ok());
    CHECK(ctx, game.inspectEvidence("throat_scar_photo").ok());

    // Archive (3 physical + 1 Felix interrogation clue)
    CHECK(ctx, game.travelTo("audio_archive").ok());
    CHECK(ctx, game.inspectEvidence("spliced_master_tape").ok());
    CHECK(ctx, game.inspectEvidence("edit_order_slip").ok());
    CHECK(ctx, game.inspectEvidence("listener_call_ledger").ok());
    CHECK(ctx, game.interrogate("felix_marr").ok());
    CHECK(ctx, game.choose("felix_confront_order").ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("felix_leave").ok());

    // Basement (3 clues + Jonah interrogation)
    CHECK(ctx, game.travelTo("basement").ok());
    CHECK(ctx, game.inspectEvidence("cctv_override_log").ok());
    CHECK(ctx, game.inspectEvidence("basement_intercom_log").ok());
    CHECK(ctx, game.inspectEvidence("crawlspace_journal").ok());
    CHECK(ctx, game.interrogate("jonah_pike").ok());
    CHECK(ctx, game.choose("jonah_confront_cctv").ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("jonah_leave").ok());

    // Records Office (3 physical + 1 Dr. Saira interrogation clue)
    CHECK(ctx, game.travelTo("records_office").ok());
    CHECK(ctx, game.inspectEvidence("sealed_case_file").ok());
    CHECK(ctx, game.inspectEvidence("john_doe_medical_report").ok());
    CHECK(ctx, game.inspectEvidence("kestrel_expunged_record").ok());
    CHECK(ctx, game.interrogate("saira_rahman").ok());
    CHECK(ctx, game.choose("saira_confront_evelyn").ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("saira_leave").ok());

    CHECK_EQ(ctx, game.getDiscoveredEvidence().size(), std::size_t{14});

    // Return to Studio -> unlock Nora/Evelyn reveal (showing historical Evelyn portrait!)
    // and Sixth Voice truth, then confront Arthur Hale.
    CHECK(ctx, game.travelTo("broadcasting_studio").ok());
    CHECK(ctx, game.interrogate("nora_vale").ok());
    CHECK(ctx, game.choose("nora_reveal_evelyn").ok());
    CHECK_EQ(ctx, game.getCurrentDialogueNode()->speakerId, std::string("evelyn_voss"));
    CHECK(ctx, game.hasFlag("nora_identity_revealed"));
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("nora_confront_sixth_voice").ok());
    CHECK(ctx, game.hasFlag("sixth_voice_truth_unlocked"));
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("nora_leave").ok());

    CHECK(ctx, game.interrogate("arthur_hale").ok());
    CHECK(ctx, game.choose("hale_confront_tape").ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.advance().ok());
    CHECK(ctx, game.choose("hale_leave").ok());

    CHECK(ctx, game.openAccusation().ok());
    CHECK(ctx, game.accuse("arthur_hale").ok());
    CHECK_EQ(ctx, game.state().currentEndingId, std::string("the_sixth_voice"));
    CHECK(ctx, game.finalizeRun(210000).ok());

    FinalRunResult res = game.getFinalResult();
    CHECK(ctx, res.finalized);
    CHECK(ctx, res.completed);
    CHECK(ctx, res.accusationCorrect);
    CHECK(ctx, res.speedrunEligible);
    CHECK_EQ(ctx, res.discoveredCluesCount, 14);
    CHECK_EQ(ctx, res.visitedLocationsCount, 4);
    CHECK_EQ(ctx, res.finalScore, 1850);
}

} // namespace

int main() {
    TestContext ctx;
    RUN_TEST(ctx, testProductionContentStructureAndValidation);
    RUN_TEST(ctx, testConditionalDialogueLocksAndUnlocksAcrossCast);
    RUN_TEST(ctx, testTrueEndingTheLastBroadcastWithoutAllClues);
    RUN_TEST(ctx, testWrongAccusationAndNoSolutionLeak);
    RUN_TEST(ctx, testDeadAirRushedAndUncorroboratedPaths);
    RUN_TEST(ctx, testSecretEndingTheSixthVoiceFullRoute);
    return ctx.exitCode();
}
