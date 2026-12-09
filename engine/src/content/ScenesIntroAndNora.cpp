// DEAD AIR — Production scenes: Opening arrival & Nora Vale interrogation.

#include "ProductionContentInternal.h"

namespace deadair {
namespace content {

void registerIntroAndNoraScenes(ContentLibrary& content) {
    // ----- Scene 1: Opening Arrival (3 nodes) -------------------------------
    SceneDef intro;
    intro.id = "intro_arrival";
    intro.locationId = "broadcasting_studio";
    intro.backgroundId = "bg_station_exterior";
    intro.startNodeId = "intro_call";

    intro.nodes.push_back(
        DialogueNodeDef{"intro_call",
                        "",
                        "",
                        "October 17, 2026. At 2:17 AM, Blackwood's abandoned radio station "
                        "KBLW 91.7 FM wakes from sixteen years of silence. Seconds later, a "
                        "masked voice reaches your precinct line.",
                        {},
                        {},
                        "intro_quote"});

    intro.nodes.push_back(
        DialogueNodeDef{"intro_quote",
                        "",
                        "",
                        "\"Detective, I know what happened to Evelyn. But there's something "
                        "you need to understand. She wasn't the only one who disappeared.\"",
                        {},
                        {},
                        "intro_studio"});

    intro.nodes.push_back(
        DialogueNodeDef{"intro_studio",
                        "",
                        "",
                        "Rain hammers the studio roof as you step inside KBLW. Five people wait "
                        "across the station—all claiming they were invited here for 2:17 AM. "
                        "Explore every room, gather the physical evidence, and uncover the "
                        "truth before making your final accusation.",
                        {},
                        {},
                        ""});

    content.addScene(intro);

    // ----- Scene 2: Nora Vale Interrogation (12 nodes) ----------------------
    SceneDef nora;
    nora.id = "nora_interrogation";
    nora.locationId = "broadcasting_studio";
    nora.backgroundId = "bg_broadcasting_studio";
    nora.startNodeId = "nora_hub";

    DialogueNodeDef hub;
    hub.id = "nora_hub";
    hub.speakerId = "nora_vale";
    hub.expression = "calm";
    hub.text = "Nora Vale rests one hand near the mixing console, watching you "
               "with unsettling composure. \"You arrived right on cue, "
               "Detective. Where would you like to begin?\"";

    ChoiceDef askInvite;
    askInvite.id = "nora_ask_invitation";
    askInvite.text = "Ask why a former radio host answered an anonymous 2:17 AM invitation.";
    askInvite.effects.push_back(Effect{EffectType::SetFlag, "asked_nora_invitation", 0});
    askInvite.nextNodeId = "nora_invite_reply";
    hub.choices.push_back(askInvite);

    ChoiceDef pressTimer;
    pressTimer.id = "nora_press_timer";
    pressTimer.text = "Confront her with the 2:17 AM transmitter timer and landline call log.";
    pressTimer.conditions.push_back(Condition{ConditionType::HasClue, "burner_call_log", 0});
    pressTimer.effects.push_back(Effect{EffectType::SetFlag, "pressed_nora_timer", 0});
    pressTimer.nextNodeId = "nora_timer_reply";
    hub.choices.push_back(pressTimer);

    ChoiceDef revealIdentity;
    revealIdentity.id = "nora_reveal_evelyn";
    revealIdentity.text = "Show the 2010 publicity photo and Dr. Rahman's throat surgery card: "
                          "\"You are Evelyn Voss.\"";
    revealIdentity.conditions.push_back(Condition{ConditionType::HasClue, "throat_scar_photo", 0});
    revealIdentity.conditions.push_back(
        Condition{ConditionType::HasClue, "saira_laryngeal_note", 0});
    revealIdentity.conditions.push_back(
        Condition{ConditionType::FlagNotSet, "nora_identity_revealed", 0});
    revealIdentity.effects.push_back(Effect{EffectType::SetFlag, "nora_identity_revealed", 0});
    revealIdentity.effects.push_back(Effect{EffectType::RevealSecret, "nora_vale", 0});
    revealIdentity.nextNodeId = "nora_evelyn_flashback";
    hub.choices.push_back(revealIdentity);

    ChoiceDef confrontSixth;
    confrontSixth.id = "nora_confront_sixth_voice";
    confrontSixth.text = "Play Felix's 17-second cassette and show Daniel Kestrel's journal: "
                         "\"You unlatched the basement door for him.\"";
    confrontSixth.conditions.push_back(
        Condition{ConditionType::FlagSet, "nora_identity_revealed", 0});
    confrontSixth.conditions.push_back(
        Condition{ConditionType::HasClue, "sixth_voice_fragment", 0});
    confrontSixth.conditions.push_back(Condition{ConditionType::HasClue, "crawlspace_journal", 0});
    confrontSixth.conditions.push_back(
        Condition{ConditionType::FlagNotSet, "sixth_voice_truth_unlocked", 0});
    confrontSixth.effects.push_back(Effect{EffectType::SetFlag, "sixth_voice_truth_unlocked", 0});
    confrontSixth.nextNodeId = "nora_sixth_confession";
    hub.choices.push_back(confrontSixth);

    ChoiceDef askSuspects;
    askSuspects.id = "nora_ask_station";
    askSuspects.text = "Ask what she noticed about the others tonight.";
    askSuspects.nextNodeId = "nora_others_reply";
    hub.choices.push_back(askSuspects);

    ChoiceDef leaveNora;
    leaveNora.id = "nora_leave";
    leaveNora.text = "Step back to examine the studio.";
    leaveNora.nextNodeId = "";
    hub.choices.push_back(leaveNora);

    nora.nodes.push_back(hub);

    nora.nodes.push_back(
        DialogueNodeDef{"nora_invite_reply",
                        "nora_vale",
                        "calm",
                        "\"Every host in this state knows the name Evelyn Voss. When a card "
                        "promising answers about October 17 arrived days before demolition, "
                        "walking away was never an option.\"",
                        {},
                        {},
                        "nora_invite_followup"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_invite_followup",
                        "nora_vale",
                        "suspicious",
                        "\"Notice how quickly Arthur Hale offered to guide your investigation, "
                        "Detective. Ask yourself what a retired chief is really looking for in "
                        "an abandoned radio station.\"",
                        {},
                        {},
                        "nora_hub"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_timer_reply",
                        "nora_vale",
                        "nervous",
                        "Nora's gaze flickers to the console wiring, her voice dropping an "
                        "octave. \"Whoever wired that relay wanted you inside this building "
                        "while all five of us were under one roof.\"",
                        {},
                        {},
                        "nora_timer_followup"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_timer_followup",
                        "nora_vale",
                        "calm",
                        "\"If you think I placed that call, bring me proof of who I am and why "
                        "I had to hide for sixteen years. Until then, check the archive and "
                        "the records office.\"",
                        {},
                        {},
                        "nora_hub"});

    // Historical Evelyn Voss portrait briefly appears during the reveal!
    nora.nodes.push_back(
        DialogueNodeDef{"nora_evelyn_flashback",
                        "evelyn_voss",
                        "normal",
                        "Side by side with the 2010 studio photograph, the resemblance is "
                        "undeniable—the same sharp eyes, the same handwriting, altered only by "
                        "sixteen years and a quiet scar beneath her collar.",
                        {},
                        {},
                        "nora_evelyn_confess_1"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_evelyn_confess_1",
                        "nora_vale",
                        "shocked",
                        "Nora closes her eyes for a long breath, then meets your gaze without "
                        "pretense. \"Yes. I was Evelyn Voss. Hale crushed my windpipe on the "
                        "basement stairs when I ran down to stop him.\"",
                        {},
                        {},
                        "nora_evelyn_confess_2"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_evelyn_confess_2",
                        "nora_vale",
                        "calm",
                        "\"Saira stitched my throat at four in the morning and got me out of "
                        "Blackwood. When I heard KBLW was slated for demolition, I sent the "
                        "invitations, set the 2:17 timer, and called the police. My word alone "
                        "would never convict Arthur Hale—only hard evidence will.\"",
                        {},
                        {},
                        "nora_hub"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_sixth_confession",
                        "nora_vale",
                        "shocked",
                        "As Daniel Kestrel's voice fades from the cassette, Nora's composure "
                        "finally breaks. \"I left the basement latch open for him at 2:10 AM. "
                        "He had lived in those crawlspaces for four years with no legal name "
                        "just to expose what Hale buried in 2006.\"",
                        {},
                        {},
                        "nora_sixth_promise"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_sixth_promise",
                        "nora_vale",
                        "calm",
                        "\"He keyed the basement intercom with his last breath so Blackwood "
                        "would hear the truth. If you put Arthur Hale away tonight, Detective, "
                        "let me play those seventeen seconds over 91.7 FM. Give Daniel Kestrel "
                        "his voice back.\"",
                        {},
                        {},
                        "nora_hub"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_others_reply",
                        "nora_vale",
                        "calm",
                        "\"Felix has barely left the tape shelves since he arrived. Jonah won't "
                        "even look toward the basement breaker wall. And Saira—she only guards "
                        "secrets when she believes silence saves lives.\"",
                        {},
                        {},
                        "nora_others_followup"});

    nora.nodes.push_back(
        DialogueNodeDef{"nora_others_followup",
                        "nora_vale",
                        "suspicious",
                        "\"Every room in KBLW still holds what 2010 tried to bury. Don't make "
                        "an accusation until the documents and the audio agree.\"",
                        {},
                        {},
                        "nora_hub"});

    content.addScene(nora);
}

} // namespace content
} // namespace deadair
