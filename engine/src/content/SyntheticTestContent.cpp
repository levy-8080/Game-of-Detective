// DEAD AIR — Milestone 3 isolated synthetic ending-test fixture.
//
// IMPORTANT:
//   * SYNTHETIC TEST CONTENT ONLY — strictly separate from buildDefaultContent()
//     and buildPrototypeContent().
//   * Uses generic fictional test characters (suspect_alpha, suspect_beta,
//     witness_gamma) and generic test rooms/clues so it CANNOT be confused with
//     canonical DEAD AIR characters or unresolved story decisions.
//   * Configures the four established ending slots (the_last_broadcast,
//     the_wrong_accusation, dead_air, the_sixth_voice) with provisional test
//     rules and distinct priorities so every ending path can be verified
//     deterministically.

#include "deadair/ContentRegistry.h"

namespace deadair {

ContentLibrary buildSyntheticEndingTestContent() {
    ContentLibrary content;
    content.setContentVersion("deadair-synthetic-1.0");

    // ----- Synthetic test locations -----------------------------------------
    LocationDef lobby;
    lobby.id = "test_lobby";
    lobby.name = "Synthetic Test Lobby";
    lobby.backgroundId = "bg_test_lobby";
    lobby.description = "[Synthetic Test] Entry room for M3 ending and scoring tests.";
    lobby.initiallyUnlocked = true;
    content.addLocation(lobby);

    LocationDef vault;
    vault.id = "test_vault";
    vault.name = "Synthetic Test Vault";
    vault.backgroundId = "bg_test_vault";
    vault.description = "[Synthetic Test] Secondary room holding key and secret clues.";
    vault.initiallyUnlocked = true;
    content.addLocation(vault);

    // ----- Synthetic test characters ----------------------------------------
    CharacterDef alpha;
    alpha.id = "suspect_alpha";
    alpha.name = "Test Suspect Alpha";
    alpha.role = "Synthetic suspect A";
    alpha.isSuspect = true;
    alpha.voicePitch = 1.0;
    alpha.locationId = "test_lobby";
    alpha.dialogueSceneId = "alpha_interview";
    content.addCharacter(alpha);

    CharacterDef beta;
    beta.id = "suspect_beta";
    beta.name = "Test Suspect Beta";
    beta.role = "Synthetic suspect B";
    beta.isSuspect = true;
    beta.voicePitch = 0.95;
    beta.locationId = "test_lobby";
    beta.dialogueSceneId = "beta_interview";
    content.addCharacter(beta);

    CharacterDef gamma;
    gamma.id = "witness_gamma";
    gamma.name = "Test Witness Gamma";
    gamma.role = "Non-suspect test witness";
    gamma.isSuspect = false;
    gamma.voicePitch = 1.1;
    gamma.locationId = "test_vault";
    gamma.dialogueSceneId = "gamma_interview";
    content.addCharacter(gamma);

    // ----- Synthetic test clues ---------------------------------------------
    ClueDef ledger;
    ledger.id = "clue_ledger";
    ledger.name = "Synthetic Ledger";
    ledger.description = "[Synthetic Test] Basic lobby clue (satisfies minimum accusation clue).";
    ledger.locationId = "test_lobby";
    content.addClue(ledger);

    ClueDef keycard;
    keycard.id = "clue_keycard";
    keycard.name = "Synthetic Keycard";
    keycard.description = "[Synthetic Test] Corroborating evidence from the vault.";
    keycard.locationId = "test_vault";
    content.addClue(keycard);

    ClueDef hiddenSignal;
    hiddenSignal.id = "clue_hidden_signal";
    hiddenSignal.name = "Synthetic Hidden Signal";
    hiddenSignal.description = "[Synthetic Test] Secret-path evidence unlocking the hidden flag.";
    hiddenSignal.locationId = "test_vault";
    content.addClue(hiddenSignal);

    // ----- Synthetic intro scene --------------------------------------------
    SceneDef introScene;
    introScene.id = "synthetic_intro";
    introScene.locationId = "test_lobby";
    introScene.backgroundId = "bg_test_lobby";
    introScene.startNodeId = "intro_start";
    introScene.nodes.push_back(
        DialogueNodeDef{"intro_start",
                        "",
                        "",
                        "[Synthetic Test] Begin the isolated M3 ending and scoring test case.",
                        {},
                        {},
                        ""});
    content.addScene(introScene);

    // ----- Synthetic interview scenes ---------------------------------------
    SceneDef alphaScene;
    alphaScene.id = "alpha_interview";
    alphaScene.locationId = "test_lobby";
    alphaScene.backgroundId = "bg_test_lobby";
    alphaScene.startNodeId = "alpha_hub";

    DialogueNodeDef alphaHub;
    alphaHub.id = "alpha_hub";
    alphaHub.speakerId = "suspect_alpha";
    alphaHub.expression = "neutral";
    alphaHub.text = "[Synthetic Test] Suspect Alpha awaits your questions.";

    ChoiceDef askAlibi;
    askAlibi.id = "ask_alibi";
    askAlibi.text = "[Synthetic Test] Ask Alpha for an alibi.";
    askAlibi.effects.push_back(Effect{EffectType::SetFlag, "checked_alpha_alibi", 0});
    askAlibi.nextNodeId = "alpha_alibi_reply";
    alphaHub.choices.push_back(askAlibi);

    ChoiceDef decodeSignal;
    decodeSignal.id = "decode_signal";
    decodeSignal.text = "[Synthetic Test] Present the hidden signal clue.";
    decodeSignal.conditions.push_back(Condition{ConditionType::HasClue, "clue_hidden_signal", 0});
    decodeSignal.effects.push_back(Effect{EffectType::SetFlag, "decoded_sixth_signal", 0});
    decodeSignal.nextNodeId = "alpha_signal_reply";
    alphaHub.choices.push_back(decodeSignal);

    ChoiceDef leaveAlpha;
    leaveAlpha.id = "leave_alpha";
    leaveAlpha.text = "[Synthetic Test] End interview.";
    leaveAlpha.nextNodeId = "";
    alphaHub.choices.push_back(leaveAlpha);

    alphaScene.nodes.push_back(alphaHub);
    alphaScene.nodes.push_back(
        DialogueNodeDef{"alpha_alibi_reply",
                        "suspect_alpha",
                        "neutral",
                        "[Synthetic Test] Alpha provides a standard placeholder alibi.",
                        {},
                        {},
                        "alpha_hub"});
    alphaScene.nodes.push_back(
        DialogueNodeDef{"alpha_signal_reply",
                        "suspect_alpha",
                        "tense",
                        "[Synthetic Test] The hidden signal path flag has been activated.",
                        {},
                        {},
                        ""});
    content.addScene(alphaScene);

    SceneDef betaScene;
    betaScene.id = "beta_interview";
    betaScene.locationId = "test_lobby";
    betaScene.backgroundId = "bg_test_lobby";
    betaScene.startNodeId = "beta_hub";

    DialogueNodeDef betaHub;
    betaHub.id = "beta_hub";
    betaHub.speakerId = "suspect_beta";
    betaHub.expression = "neutral";
    betaHub.text = "[Synthetic Test] Suspect Beta answers briefly.";
    betaHub.choices.push_back(
        ChoiceDef{"leave_beta", "[Synthetic Test] End interview.", {}, {}, ""});
    betaScene.nodes.push_back(betaHub);
    content.addScene(betaScene);

    SceneDef gammaScene;
    gammaScene.id = "gamma_interview";
    gammaScene.locationId = "test_vault";
    gammaScene.backgroundId = "bg_test_vault";
    gammaScene.startNodeId = "gamma_hub";
    gammaScene.nodes.push_back(DialogueNodeDef{"gamma_hub",
                                               "witness_gamma",
                                               "calm",
                                               "[Synthetic Test] Witness Gamma is not a suspect.",
                                               {},
                                               {},
                                               ""});
    content.addScene(gammaScene);

    // ----- Four established ending slots (provisional synthetic text) -------
    content.addEnding(
        EndingDef{"the_last_broadcast", "The Last Broadcast",
                  "[Synthetic Test] Provisional true-ending slot reached with correct accusation.",
                  100, true});
    content.addEnding(EndingDef{
        "the_wrong_accusation", "The Wrong Accusation",
        "[Synthetic Test] Provisional wrong-accusation slot reached with incorrect suspect.", 0,
        false});
    content.addEnding(EndingDef{
        "dead_air", "Dead Air",
        "[Synthetic Test] Provisional bad-ending slot reached with insufficient evidence.", 0,
        false});
    content.addEnding(
        EndingDef{"the_sixth_voice", "The Sixth Voice",
                  "[Synthetic Test] Provisional secret-ending slot reached via hidden signal path.",
                  150, true});

    // ----- Provisional ending rules with distinct priorities ----------------
    // Priority 40: Secret ending (correct accusation + all 3 clues + hidden flag)
    EndingRule secretRule;
    secretRule.endingId = "the_sixth_voice";
    secretRule.accusedId = "*";
    secretRule.accusationMatch = AccusationMatch::Correct;
    secretRule.minCluesFound = 3;
    secretRule.conditions.push_back(Condition{ConditionType::FlagSet, "decoded_sixth_signal", 0});
    secretRule.priority = 40;
    content.addEndingRule(secretRule);

    // Priority 30: True ending (correct accusation + >= 2 clues)
    EndingRule trueRule;
    trueRule.endingId = "the_last_broadcast";
    trueRule.accusedId = "*";
    trueRule.accusationMatch = AccusationMatch::Correct;
    trueRule.minCluesFound = 2;
    trueRule.priority = 30;
    content.addEndingRule(trueRule);

    // Priority 20: Bad ending (accusation made with <= 1 clue)
    EndingRule badRule;
    badRule.endingId = "dead_air";
    badRule.accusedId = "*";
    badRule.accusationMatch = AccusationMatch::Any;
    badRule.minCluesFound = 0;
    badRule.maxCluesFound = 1;
    badRule.priority = 20;
    content.addEndingRule(badRule);

    // Priority 10: Wrong accusation (incorrect accusation with >= 2 clues)
    EndingRule wrongRule;
    wrongRule.endingId = "the_wrong_accusation";
    wrongRule.accusedId = "*";
    wrongRule.accusationMatch = AccusationMatch::Incorrect;
    wrongRule.minCluesFound = 2;
    wrongRule.priority = 10;
    content.addEndingRule(wrongRule);

    // ----- Synthetic solution & starting point ------------------------------
    CaseSolutionDef solution;
    solution.correctSuspectId = "suspect_alpha";
    solution.minCluesToOpenAccusation = 1;
    content.setCaseSolution(solution);

    content.setStartLocation("test_lobby");
    content.setStartScene("synthetic_intro");

    return content;
}

} // namespace deadair
