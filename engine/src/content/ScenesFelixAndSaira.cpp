// DEAD AIR — Production scenes: Felix Marr & Dr. Saira Rahman interrogations.

#include "ProductionContentInternal.h"

namespace deadair {
namespace content {

void registerFelixAndSairaScenes(ContentLibrary& content) {
    // ----- Scene 3: Felix Marr Interrogation (10 nodes) ---------------------
    SceneDef felix;
    felix.id = "felix_interrogation";
    felix.locationId = "audio_archive";
    felix.backgroundId = "bg_audio_archive";
    felix.startNodeId = "felix_hub";

    DialogueNodeDef fHub;
    fHub.id = "felix_hub";
    fHub.speakerId = "felix_marr";
    fHub.expression = "nervous";
    fHub.text = "Felix Marr nervously adjusts the tension arm on an empty tape "
                "deck, eyes darting to the shelves. \"Look, I didn't touch the "
                "transmitter tonight. What do you want, Detective?\"";

    ChoiceDef fRole;
    fRole.id = "felix_ask_2010";
    fRole.text = "Ask what he remembers from the October 17, 2010 broadcast.";
    fRole.effects.push_back(Effect{EffectType::SetFlag, "asked_felix_2010", 0});
    fRole.nextNodeId = "felix_2010_reply";
    fHub.choices.push_back(fRole);

    ChoiceDef fListener;
    fListener.id = "felix_ask_watcher";
    fListener.text = "Ask about the \"Night Watcher\" calls in Evelyn's ledger.";
    fListener.conditions.push_back(Condition{ConditionType::HasClue, "listener_call_ledger", 0});
    fListener.effects.push_back(Effect{EffectType::SetFlag, "asked_felix_watcher", 0});
    fListener.nextNodeId = "felix_watcher_reply";
    fHub.choices.push_back(fListener);

    ChoiceDef fTape;
    fTape.id = "felix_confront_splice";
    fTape.text = "Confront him with the 17-second razor splice on the master reel.";
    fTape.conditions.push_back(Condition{ConditionType::HasClue, "spliced_master_tape", 0});
    fTape.effects.push_back(Effect{EffectType::SetFlag, "confronted_felix_splice", 0});
    fTape.nextNodeId = "felix_splice_reply";
    fHub.choices.push_back(fTape);

    ChoiceDef fOrder;
    fOrder.id = "felix_confront_order";
    fOrder.text = "Lay down Chief Hale's audio transfer memo beside the spliced reel: "
                  "\"Who ordered the 17-second cut?\"";
    fOrder.conditions.push_back(Condition{ConditionType::HasClue, "spliced_master_tape", 0});
    fOrder.conditions.push_back(Condition{ConditionType::HasClue, "edit_order_slip", 0});
    fOrder.conditions.push_back(Condition{ConditionType::LacksClue, "sixth_voice_fragment", 0});
    fOrder.effects.push_back(Effect{EffectType::SetFlag, "felix_admitted_hale_order", 0});
    fOrder.effects.push_back(Effect{EffectType::RevealSecret, "felix_marr", 0});
    fOrder.nextNodeId = "felix_order_break";
    fHub.choices.push_back(fOrder);

    ChoiceDef fLeave;
    fLeave.id = "felix_leave";
    fLeave.text = "Leave Felix to the archive shelves.";
    fLeave.nextNodeId = "";
    fHub.choices.push_back(fLeave);

    felix.nodes.push_back(fHub);

    felix.nodes.push_back(
        DialogueNodeDef{"felix_2010_reply",
                        "felix_marr",
                        "impatient",
                        "\"I ran the mixing board for Evelyn's late show. That night Dr. "
                        "Rahman was in the studio talking about quarry dust, Jonah was on the "
                        "doors, and Chief Hale showed up uninvited just past two.\"",
                        {},
                        {},
                        "felix_2010_followup"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_2010_followup",
                        "felix_marr",
                        "nervous",
                        "\"At 2:17 the basement intercom channel spiked hot out of nowhere. "
                        "Evelyn tore her headphones off and ran downstairs. After that... the "
                        "signal went dead.\"",
                        {},
                        {},
                        "felix_hub"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_watcher_reply",
                        "felix_marr",
                        "suspicious",
                        "\"The Night Watcher called in from a payphone every week with exact "
                        "permit numbers from the 2006 quarry collapse. Evelyn swore he was "
                        "terrified of Chief Hale. He wasn't a crank—he had receipts.\"",
                        {},
                        {},
                        "felix_watcher_followup"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_watcher_followup",
                        "felix_marr",
                        "nervous",
                        "\"Wait—that night, the voice that broke through the basement intercom "
                        "at 2:17... it sounded just like him. That was the sixth voice on the "
                        "tape.\"",
                        {},
                        {},
                        "felix_hub"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_splice_reply",
                        "felix_marr",
                        "nervous",
                        "Felix flinches as you hold up the reel. \"Fine—yes, I made that "
                        "razor cut! Seventeen seconds, 2:17:00 to 2:17:17. Someone with a "
                        "badge stood over my shoulder and ordered me to erase it.\"",
                        {},
                        {},
                        "felix_splice_followup"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_splice_followup",
                        "felix_marr",
                        "impatient",
                        "\"Don't ask me to name him without paper proof, Detective. He's in "
                        "this building tonight, and my word won't keep me breathing if you "
                        "can't back it up.\"",
                        {},
                        {},
                        "felix_hub"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_order_break",
                        "felix_marr",
                        "shocked",
                        "Felix stares at the 'A.H.' initials on the transfer memo, his hands "
                        "shaking. \"Arthur Hale made me splice it at three in the morning. He "
                        "said if I ever mentioned a sixth voice, he'd pin Evelyn's "
                        "disappearance on me.\"",
                        {},
                        {},
                        "felix_handover"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_handover",
                        "felix_marr",
                        "nervous",
                        "He reaches behind a hollow reel box and presses a worn cassette strip "
                        "into your palm. \"I couldn't burn it. I'm a sound engineer—you don't "
                        "destroy the last true recording. Listen to those seventeen seconds.\"",
                        {Effect{EffectType::AddClue, "sixth_voice_fragment", 0}},
                        {},
                        "felix_handover_note"});

    felix.nodes.push_back(
        DialogueNodeDef{"felix_handover_note",
                        "",
                        "",
                        "On the cassette, a trembling sixth voice erupts over static: 'Hale "
                        "buried the quarry reports—he's down in the basement right now—' then "
                        "a sickening metallic thud, and Evelyn's voice crying out: 'Daniel!'",
                        {},
                        {},
                        "felix_hub"});

    content.addScene(felix);

    // ----- Scene 4: Dr. Saira Rahman Interrogation (10 nodes) ---------------
    SceneDef saira;
    saira.id = "saira_interrogation";
    saira.locationId = "records_office";
    saira.backgroundId = "bg_records_office";
    saira.startNodeId = "saira_hub";

    DialogueNodeDef sHub;
    sHub.id = "saira_hub";
    sHub.speakerId = "saira_rahman";
    sHub.expression = "calm";
    sHub.text = "Dr. Saira Rahman stands beside the filing cabinets, hands "
                "folded with surgical poise. \"I received an invitation like "
                "everyone else, Detective. Please keep your questions precise.\"";

    ChoiceDef sVisit;
    sVisit.id = "saira_ask_2010";
    sVisit.text = "Ask why she was inside KBLW on the night Evelyn disappeared.";
    sVisit.effects.push_back(Effect{EffectType::SetFlag, "asked_saira_2010", 0});
    sVisit.nextNodeId = "saira_2010_reply";
    sHub.choices.push_back(sVisit);

    ChoiceDef sReport;
    sReport.id = "saira_confront_report";
    sReport.text = "Confront her with the 3:05 AM medical report for an \"Unidentified "
                   "Male — No Civic Record Found.\"";
    sReport.conditions.push_back(Condition{ConditionType::HasClue, "john_doe_medical_report", 0});
    sReport.effects.push_back(Effect{EffectType::SetFlag, "confronted_saira_report", 0});
    sReport.effects.push_back(Effect{EffectType::RevealSecret, "saira_rahman", 0});
    sReport.nextNodeId = "saira_report_reply";
    sHub.choices.push_back(sReport);

    ChoiceDef sKestrel;
    sKestrel.id = "saira_show_kestrel";
    sKestrel.text = "Show Daniel Kestrel's expunged 2006 county record.";
    sKestrel.conditions.push_back(Condition{ConditionType::HasClue, "kestrel_expunged_record", 0});
    sKestrel.effects.push_back(Effect{EffectType::SetFlag, "saira_confirmed_kestrel", 0});
    sKestrel.nextNodeId = "saira_kestrel_reply";
    sHub.choices.push_back(sKestrel);

    ChoiceDef sEvelyn;
    sEvelyn.id = "saira_confront_evelyn";
    sEvelyn.text = "Present the 2010 Evelyn Voss photo beside her medical report: "
                   "\"You helped Evelyn disappear as Nora Vale.\"";
    sEvelyn.conditions.push_back(Condition{ConditionType::HasClue, "john_doe_medical_report", 0});
    sEvelyn.conditions.push_back(Condition{ConditionType::HasClue, "throat_scar_photo", 0});
    sEvelyn.conditions.push_back(Condition{ConditionType::LacksClue, "saira_laryngeal_note", 0});
    sEvelyn.effects.push_back(Effect{EffectType::SetFlag, "saira_confirmed_evelyn_escape", 0});
    sEvelyn.nextNodeId = "saira_evelyn_reply";
    sHub.choices.push_back(sEvelyn);

    ChoiceDef sLeave;
    sLeave.id = "saira_leave";
    sLeave.text = "Return to inspecting the Records Office.";
    sLeave.nextNodeId = "";
    sHub.choices.push_back(sLeave);

    saira.nodes.push_back(sHub);

    saira.nodes.push_back(
        DialogueNodeDef{"saira_2010_reply",
                        "saira_rahman",
                        "calm",
                        "\"I was Evelyn's studio guest that night—discussing respiratory "
                        "illnesses linked to dust from the 2006 Blackwood Quarry collapse. "
                        "Arthur Hale did not appreciate the topic.\"",
                        {},
                        {},
                        "saira_2010_followup"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_2010_followup",
                        "saira_rahman",
                        "suspicious",
                        "\"When Evelyn ran toward the basement at 2:17, I followed because I "
                        "heard someone hit steel. Everything that happened afterward was "
                        "dictated by Chief Hale.\"",
                        {},
                        {},
                        "saira_hub"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_report_reply",
                        "saira_rahman",
                        "nervous",
                        "For the first time, Saira's steady posture stiffens. \"By the time I "
                        "reached the basement breaker room, the man was dead—blunt cranial "
                        "impact against the steel switchgear, not an accidental fall.\"",
                        {},
                        {},
                        "saira_report_followup"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_report_followup",
                        "saira_rahman",
                        "calm",
                        "\"Hale stood over me and said the man had no birth certificate, no "
                        "tax file, no legal existence—and that if I didn't sign the report, "
                        "my clinic would close by morning. I signed it. I have carried that "
                        "cowardice for sixteen years.\"",
                        {},
                        {},
                        "saira_hub"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_kestrel_reply",
                        "saira_rahman",
                        "shocked",
                        "She reads the expunged file silently. \"Daniel Kestrel... So he did "
                        "have a name. Hale erased him from county books four years before he "
                        "ever struck him in that basement.\"",
                        {},
                        {},
                        "saira_hub"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_evelyn_reply",
                        "saira_rahman",
                        "nervous",
                        "Saira lowers her voice to a whisper. \"If Hale realizes who Nora is "
                        "before you have him in custody, tonight will end worse than 2010.\"",
                        {},
                        {},
                        "saira_evelyn_handover"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_evelyn_handover",
                        "saira_rahman",
                        "calm",
                        "She slips an old private clinic card from her coat pocket and hands "
                        "it to you. \"Hale crushed Evelyn's larynx on the stairwell. I "
                        "repaired what I could at four in the morning—that is why her voice "
                        "dropped an octave—and drove her out of Blackwood as Nora Vale.\"",
                        {Effect{EffectType::AddClue, "saira_laryngeal_note", 0}},
                        {},
                        "saira_evelyn_closing"});

    saira.nodes.push_back(
        DialogueNodeDef{"saira_evelyn_closing",
                        "saira_rahman",
                        "suspicious",
                        "\"Show that card to Nora if you need the full truth from her. Just "
                        "make certain Arthur Hale answers for what he did.\"",
                        {},
                        {},
                        "saira_hub"});

    content.addScene(saira);
}

} // namespace content
} // namespace deadair
