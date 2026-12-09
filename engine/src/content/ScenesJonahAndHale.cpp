// DEAD AIR — Production scenes: Jonah Pike & Arthur Hale interrogations.

#include "ProductionContentInternal.h"

namespace deadair {
namespace content {

void registerJonahAndHaleScenes(ContentLibrary& content) {
    // ----- Scene 5: Jonah Pike Interrogation (9 nodes) ----------------------
    SceneDef jonah;
    jonah.id = "jonah_interrogation";
    jonah.locationId = "basement";
    jonah.backgroundId = "bg_basement";
    jonah.startNodeId = "jonah_hub";

    DialogueNodeDef jHub;
    jHub.id = "jonah_hub";
    jHub.speakerId = "jonah_pike";
    jHub.expression = "nervous";
    jHub.text = "Jonah Pike keeps his back to the heavy steel switchgear, "
                "eyes fixed on the stairwell exit. \"Never liked this room, "
                "Detective. Even sixteen years later, the air down here feels "
                "wrong.\"";

    ChoiceDef jAsk;
    jAsk.id = "jonah_ask_basement";
    jAsk.text = "Ask why the basement still makes him uneasy.";
    jAsk.effects.push_back(Effect{EffectType::SetFlag, "asked_jonah_basement", 0});
    jAsk.nextNodeId = "jonah_basement_reply";
    jHub.choices.push_back(jAsk);

    ChoiceDef jCctv;
    jCctv.id = "jonah_confront_cctv";
    jCctv.text = "Show the CCTV override log proving Precinct Key #01 looped 2:10–2:25 AM.";
    jCctv.conditions.push_back(Condition{ConditionType::HasClue, "cctv_override_log", 0});
    jCctv.effects.push_back(Effect{EffectType::SetFlag, "jonah_confirmed_sixth_visitor", 0});
    jCctv.effects.push_back(Effect{EffectType::RevealSecret, "jonah_pike", 0});
    jCctv.nextNodeId = "jonah_cctv_reply";
    jHub.choices.push_back(jCctv);

    ChoiceDef jIntercom;
    jIntercom.id = "jonah_ask_intercom";
    jIntercom.text = "Point out the chipped switchgear paint and 2:17:04 AM intercom log.";
    jIntercom.conditions.push_back(Condition{ConditionType::HasClue, "basement_intercom_log", 0});
    jIntercom.effects.push_back(Effect{EffectType::SetFlag, "asked_jonah_intercom", 0});
    jIntercom.nextNodeId = "jonah_intercom_reply";
    jHub.choices.push_back(jIntercom);

    ChoiceDef jJournal;
    jJournal.id = "jonah_show_journal";
    jJournal.text = "Ask about Daniel Kestrel's notebooks hidden behind the boiler vents.";
    jJournal.conditions.push_back(Condition{ConditionType::HasClue, "crawlspace_journal", 0});
    jJournal.effects.push_back(Effect{EffectType::SetFlag, "asked_jonah_journal", 0});
    jJournal.nextNodeId = "jonah_journal_reply";
    jHub.choices.push_back(jJournal);

    ChoiceDef jLeave;
    jLeave.id = "jonah_leave";
    jLeave.text = "Step back and inspect the basement.";
    jLeave.nextNodeId = "";
    jHub.choices.push_back(jLeave);

    jonah.nodes.push_back(jHub);

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_basement_reply",
                        "jonah_pike",
                        "nervous",
                        "\"I walked night security at KBLW for six years. On October 17, 2010, "
                        "Chief Hale told me to clear the basement corridor at 2:15 while he "
                        "'checked a trespass complaint.' When I came back, nobody was here—and "
                        "Evelyn was gone.\"",
                        {},
                        {},
                        "jonah_basement_followup"});

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_basement_followup",
                        "jonah_pike",
                        "suspicious",
                        "\"I gave Hale a written statement about what I saw by the service "
                        "door. Funny how it never made it into his final report.\"",
                        {},
                        {},
                        "jonah_hub"});

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_cctv_reply",
                        "jonah_pike",
                        "shocked",
                        "Jonah exhales slowly as he reads the dot-matrix printout. \"I knew I "
                        "wasn't losing my mind. At 2:10 AM I saw a thin man carrying a metal "
                        "folder slip straight through that service door.\"",
                        {},
                        {},
                        "jonah_cctv_followup"});

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_cctv_followup",
                        "jonah_pike",
                        "nervous",
                        "\"When I pulled the tape an hour later, the corridor looked empty—no "
                        "visitor, no Hale walking downstairs. Key #01 belonged to Chief Hale "
                        "alone. He wiped fifteen minutes of security video to erase a man.\"",
                        {},
                        {},
                        "jonah_hub"});

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_intercom_reply",
                        "jonah_pike",
                        "suspicious",
                        "\"That intercom button doesn't latch by accident—you have to hold it "
                        "down with your thumb to feed into the upstairs board. Whoever was "
                        "down here at 2:17:04 AM wanted the whole town to hear what was "
                        "happening.\"",
                        {},
                        {},
                        "jonah_hub"});

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_journal_reply",
                        "jonah_pike",
                        "shocked",
                        "Jonah looks toward the rusted boiler grille, guilt tightening his "
                        "jaw. \"Someone was living behind those vents for years... and Evelyn "
                        "unlatched the door for him that night. If I hadn't stepped away when "
                        "Hale ordered me out, that man might still be alive.\"",
                        {},
                        {},
                        "jonah_journal_followup"});

    jonah.nodes.push_back(
        DialogueNodeDef{"jonah_journal_followup",
                        "jonah_pike",
                        "calm",
                        "\"Don't let Hale walk out of KBLW twice, Detective. Put the tape, the "
                        "CCTV log, and his own closed file together.\"",
                        {},
                        {},
                        "jonah_hub"});

    content.addScene(jonah);

    // ----- Scene 6: Arthur Hale Interrogation (10 nodes) --------------------
    SceneDef hale;
    hale.id = "hale_interrogation";
    hale.locationId = "broadcasting_studio";
    hale.backgroundId = "bg_broadcasting_studio";
    hale.startNodeId = "hale_hub";

    DialogueNodeDef hHub;
    hHub.id = "hale_hub";
    hHub.speakerId = "arthur_hale";
    hHub.expression = "calm";
    hHub.text = "Retired Chief Arthur Hale folds his coat neatly over a "
                "studio chair, offering an experienced nod. \"Strange night, "
                "Detective. If you want an old cop's perspective on the 2010 "
                "case, just ask.\"";

    ChoiceDef hAssist;
    hAssist.id = "hale_ask_2010";
    hAssist.text = "Ask why he closed Evelyn Voss's investigation in 2010.";
    hAssist.effects.push_back(Effect{EffectType::SetFlag, "asked_hale_2010", 0});
    hAssist.nextNodeId = "hale_2010_reply";
    hHub.choices.push_back(hAssist);

    ChoiceDef hFile;
    hFile.id = "hale_confront_file";
    hFile.text = "Confront him with Closed Case File #2010-1017 and Jonah's discarded "
                 "statement.";
    hFile.conditions.push_back(Condition{ConditionType::HasClue, "sealed_case_file", 0});
    hFile.effects.push_back(Effect{EffectType::SetFlag, "confronted_hale_file", 0});
    hFile.nextNodeId = "hale_file_reply";
    hHub.choices.push_back(hFile);

    ChoiceDef hCoverup;
    hCoverup.id = "hale_confront_coverup";
    hCoverup.text = "Place the CCTV override log and 'A.H.' audio edit memo in front of "
                    "him.";
    hCoverup.conditions.push_back(Condition{ConditionType::HasClue, "cctv_override_log", 0});
    hCoverup.conditions.push_back(Condition{ConditionType::HasClue, "edit_order_slip", 0});
    hCoverup.effects.push_back(Effect{EffectType::SetFlag, "hale_confronted_coverup", 0});
    hCoverup.effects.push_back(Effect{EffectType::RevealSecret, "arthur_hale", 0});
    hCoverup.nextNodeId = "hale_coverup_reply";
    hHub.choices.push_back(hCoverup);

    ChoiceDef hSixth;
    hSixth.id = "hale_confront_tape";
    hSixth.text = "Play Felix's restored 17-second Sixth Voice cassette.";
    hSixth.conditions.push_back(Condition{ConditionType::HasClue, "sixth_voice_fragment", 0});
    hSixth.effects.push_back(Effect{EffectType::SetFlag, "hale_confronted_sixth_voice", 0});
    hSixth.nextNodeId = "hale_sixth_reply";
    hHub.choices.push_back(hSixth);

    ChoiceDef hLeave;
    hLeave.id = "hale_leave";
    hLeave.text = "Step away from Arthur Hale.";
    hLeave.nextNodeId = "";
    hHub.choices.push_back(hLeave);

    hale.nodes.push_back(hHub);

    hale.nodes.push_back(
        DialogueNodeDef{"hale_2010_reply",
                        "arthur_hale",
                        "calm",
                        "\"Six weeks of searches turned up no body, no forced entry, and a "
                        "host who had been spiraling under anonymous phone calls. I closed the "
                        "file to spare Blackwood another circus.\"",
                        {},
                        {},
                        "hale_2010_deflect"});

    hale.nodes.push_back(
        DialogueNodeDef{"hale_2010_deflect",
                        "arthur_hale",
                        "suspicious",
                        "\"If you're looking for nerves, talk to Felix Marr down in the "
                        "archive—or ask why Jonah Pike still can't hold eye contact.\"",
                        {},
                        {},
                        "hale_hub"});

    hale.nodes.push_back(
        DialogueNodeDef{"hale_file_reply",
                        "arthur_hale",
                        "suspicious",
                        "Hale's warm tone cools by a fraction. \"A security guard claiming he "
                        "saw a ghost who never showed up on camera isn't evidence, Detective. "
                        "I used executive discretion—nothing more.\"",
                        {},
                        {},
                        "hale_hub"});

    hale.nodes.push_back(
        DialogueNodeDef{"hale_coverup_reply",
                        "arthur_hale",
                        "angry",
                        "The collegial smile disappears entirely. \"Careful, Detective. You're "
                        "waving sixteen-year-old paper scraps at a man who served this town "
                        "for thirty years. Precinct keys get borrowed; memos get forged.\"",
                        {},
                        {},
                        "hale_coverup_warning"});

    hale.nodes.push_back(
        DialogueNodeDef{"hale_coverup_warning",
                        "arthur_hale",
                        "suspicious",
                        "\"If you come at me without an airtight chain of evidence—the file, "
                        "the camera log, the tape—you'll be the one explaining why you "
                        "wasted Blackwood's time.\"",
                        {},
                        {},
                        "hale_hub"});

    hale.nodes.push_back(
        DialogueNodeDef{"hale_sixth_reply",
                        "arthur_hale",
                        "shocked",
                        "As the restored voice shouts his name over the static, Hale's jaw "
                        "locks tight. \"That little engineer swore he burned the strip...\"",
                        {},
                        {},
                        "hale_sixth_cold"});

    hale.nodes.push_back(
        DialogueNodeDef{"hale_sixth_cold",
                        "arthur_hale",
                        "angry",
                        "\"Daniel Kestrel was a nobody—a clerk who didn't know when to leave "
                        "the quarry buried. Make your accusation whenever you think you're "
                        "ready, Detective.\"",
                        {},
                        {},
                        "hale_hub"});

    content.addScene(hale);
}

} // namespace content
} // namespace deadair
