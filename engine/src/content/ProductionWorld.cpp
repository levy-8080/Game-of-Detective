// DEAD AIR — Production world definitions: locations, cast, 14 clues,
// 4 endings, disjoint priority ending rules, and configurable case solution.
//
// Authoritative narrative source: docs/STORY_CANON.md & docs/STORY_BIBLE.md.

#include "ProductionContentInternal.h"

namespace deadair {
namespace content {

void registerProductionWorld(ContentLibrary& content) {
    // ----- Four Investigation Locations (all open for free exploration) -----
    LocationDef studio;
    studio.id = "broadcasting_studio";
    studio.name = "Broadcasting Studio";
    studio.backgroundId = "bg_broadcasting_studio";
    studio.description = "The main KBLW 91.7 FM broadcast room. A warm hum vibrates from the "
                         "mixing desk as rain streaks the booth glass; the red studio tally light "
                         "has been burning since 2:17 AM.";
    studio.initiallyUnlocked = true;
    content.addLocation(studio);

    LocationDef archive;
    archive.id = "audio_archive";
    archive.name = "Audio Archive";
    archive.backgroundId = "bg_audio_archive";
    archive.description = "Floor-to-ceiling steel shelves packed with magnetic broadcast reels. "
                          "A single amber desk lamp illuminates a vintage reel-to-reel deck.";
    archive.initiallyUnlocked = true;
    content.addLocation(archive);

    LocationDef basement;
    basement.id = "basement";
    basement.name = "Basement";
    basement.backgroundId = "bg_basement";
    basement.description = "Damp concrete walls, rusted transmitter switchgear, a heavy steel "
                           "service door, and low boiler vents. An old wall intercom sits beside "
                           "the breaker panel.";
    basement.initiallyUnlocked = true;
    content.addLocation(basement);

    LocationDef records;
    records.id = "records_office";
    records.name = "Records Office";
    records.backgroundId = "bg_records_office";
    records.description = "Cramped filing room lined with dented cabinets. Station logs, old "
                          "municipal correspondence, and copied case folders lie under a low lamp.";
    records.initiallyUnlocked = true;
    content.addLocation(records);

    // ----- Cast (5 present-day suspects + historical Evelyn Voss identity) --
    CharacterDef nora;
    nora.id = "nora_vale";
    nora.name = "Nora Vale";
    nora.role = "Former radio host";
    nora.isSuspect = true;
    nora.voicePitch = 0.96;
    nora.locationId = "broadcasting_studio";
    nora.dialogueSceneId = "nora_interrogation";
    content.addCharacter(nora);

    CharacterDef felix;
    felix.id = "felix_marr";
    felix.name = "Felix Marr";
    felix.role = "Former sound engineer";
    felix.isSuspect = true;
    felix.voicePitch = 1.08;
    felix.locationId = "audio_archive";
    felix.dialogueSceneId = "felix_interrogation";
    content.addCharacter(felix);

    CharacterDef saira;
    saira.id = "saira_rahman";
    saira.name = "Dr. Saira Rahman";
    saira.role = "Physician";
    saira.isSuspect = true;
    saira.voicePitch = 0.92;
    saira.locationId = "records_office";
    saira.dialogueSceneId = "saira_interrogation";
    content.addCharacter(saira);

    CharacterDef jonah;
    jonah.id = "jonah_pike";
    jonah.name = "Jonah Pike";
    jonah.role = "Former security guard";
    jonah.isSuspect = true;
    jonah.voicePitch = 0.84;
    jonah.locationId = "basement";
    jonah.dialogueSceneId = "jonah_interrogation";
    content.addCharacter(jonah);

    CharacterDef hale;
    hale.id = "arthur_hale";
    hale.name = "Arthur Hale";
    hale.role = "Retired police chief";
    hale.isSuspect = true;
    hale.voicePitch = 0.80;
    hale.locationId = "broadcasting_studio";
    hale.dialogueSceneId = "hale_interrogation";
    content.addCharacter(hale);

    // Historical identity referenced during the 2010 flashback / identity reveal.
    CharacterDef evelyn;
    evelyn.id = "evelyn_voss";
    evelyn.name = "Evelyn Voss";
    evelyn.role = "Missing KBLW radio host (2010)";
    evelyn.isSuspect = false;
    evelyn.voicePitch = 1.02;
    evelyn.locationId = "";
    evelyn.dialogueSceneId = "";
    content.addCharacter(evelyn);

    // ----- 14 Major Clues (12 physical room clues + 2 interrogation clues) --
    // Broadcasting Studio (3 physical)
    content.addClue(
        ClueDef{"invitation_bundle", "Station Invitations",
                "Five identical cards stamped '2:17 AM — KBLW' sit near the booth door. "
                "All five were typed on the same worn ink ribbon—including the one Nora "
                "Vale claims she received.",
                "broadcasting_studio"});

    content.addClue(
        ClueDef{"burner_call_log", "2:17 AM Transmitter & Call Timer",
                "A freshly wired relay timer bridged the dormant transmitter at exactly "
                "2:17 AM. Beside it, KBLW's landline router logged one outbound masked "
                "call to Blackwood Police at 2:17:19 AM.",
                "broadcasting_studio"});

    content.addClue(ClueDef{"throat_scar_photo", "2010 Studio Publicity Photo",
                            "An archival photograph of Evelyn Voss behind the KBLW mic, wearing a "
                            "silver radio-dial pin. Her handwritten margin notes match the slanted "
                            "script on Nora Vale's notepad letter for letter.",
                            "broadcasting_studio"});

    // Audio Archive (3 physical + 1 interrogation-granted)
    content.addClue(
        ClueDef{"spliced_master_tape", "Oct 17, 2010 Master Reel (17-Second Gap)",
                "The original broadcast reel from the night Evelyn vanished. Five voices "
                "appear before 2:17:00—Evelyn, Felix, Dr. Rahman, Jonah, and Chief Hale—"
                "followed by a clean razor splice removing exactly 17 seconds of tape.",
                "audio_archive"});

    content.addClue(ClueDef{"edit_order_slip", "Precinct Audio Transfer Memo",
                            "A torn Blackwood Police evidence receipt dated October 17, 2010, "
                            "initialed 'A.H.', directing KBLW engineering to sanitize 'unverified "
                            "dead-air interference' from the October 17 master reel.",
                            "audio_archive"});

    content.addClue(ClueDef{"listener_call_ledger", "\"Night Watcher\" Call-In Ledger",
                            "Evelyn's 2010 call log records seven late-night tips from an "
                            "unidentified listener called 'The Night Watcher,' claiming Chief Hale "
                            "buried safety reports from the fatal 2006 Blackwood Quarry collapse.",
                            "audio_archive"});

    content.addClue(
        ClueDef{"sixth_voice_fragment", "Restored 17-Second Backup Cassette",
                "Felix's hidden spliced strip of the 2:17:00–2:17:17 gap. A trembling "
                "sixth voice cuts through the basement intercom: 'Hale buried the quarry "
                "reports—he's down in the basement right now—' followed by a heavy "
                "metallic strike and Evelyn crying out a name: 'Daniel!'",
                ""}); // Granted during Felix Marr's interrogation

    // Basement (3 physical)
    content.addClue(ClueDef{"cctv_override_log", "Security Console Override Log",
                            "A dot-matrix printout tucked inside the basement monitor cabinet. "
                            "Corridor camera footage between 2:10 and 2:25 AM on October 17, 2010 "
                            "was manually looped using Precinct Override Key #01—issued to Chief "
                            "Arthur Hale.",
                            "basement"});

    content.addClue(
        ClueDef{"basement_intercom_log", "Switchgear & Hot-Mic Intercom Log",
                "Chipped enamel and a dark oxidized stain mark the corner of the steel "
                "breaker panel. The relay ticker shows the basement intercom was pressed "
                "open from inside the room at 2:17:04 AM on October 17, 2010.",
                "basement"});

    content.addClue(
        ClueDef{"crawlspace_journal", "Sub-Basement Crawlspace Journal",
                "Hidden behind the boiler vents: worn notebooks signed by Daniel Kestrel, "
                "recording four years living off-grid inside KBLW after Hale erased his "
                "town records. Final entry, Oct 17, 2010: 'Evelyn left the service latch "
                "open for 2:10 AM. Tonight Blackwood hears the truth.'",
                "basement"});

    // Records Office (3 physical + 1 interrogation-granted)
    content.addClue(
        ClueDef{"sealed_case_file", "Closed Missing-Person File (#2010-1017)",
                "Chief Arthur Hale personally closed Evelyn Voss's disappearance on "
                "November 29, 2010 as a 'voluntary departure.' Jonah Pike's witness "
                "statement is marked 'unreliable—discarded' and the 2:17 tape splice is "
                "omitted entirely.",
                "records_office"});

    content.addClue(ClueDef{"john_doe_medical_report", "Unidentified Male Medical Report",
                            "Signed by Dr. Saira Rahman at 3:05 AM on October 17, 2010. Cause of "
                            "death: blunt cranial trauma logged as 'accidental stairwell fall.' "
                            "Patient identity line reads: 'Unidentified Male — No Civic Record "
                            "Found.'",
                            "records_office"});

    content.addClue(
        ClueDef{"kestrel_expunged_record", "Expunged County File: Daniel Kestrel",
                "A misfiled archival carbon copy from 2006: county clerk Daniel Kestrel "
                "filed a formal complaint alleging falsified quarry tunnel inspections. "
                "A red stamp dated two weeks later orders all civic records expunged "
                "under 'Precinct Clearance — A. Hale.'",
                "records_office"});

    content.addClue(
        ClueDef{"saira_laryngeal_note", "Off-Book Throat Surgery Card",
                "Dr. Saira Rahman's private clinic card dated October 17, 2010, 4:10 AM: "
                "acute laryngeal trauma treated off-ledger, followed by a transit pass "
                "issued to 'Nora Vale.'",
                ""}); // Granted during Dr. Saira Rahman's interrogation

    // ----- Four Endings -----------------------------------------------------
    content.addEnding(
        EndingDef{"the_last_broadcast", "The Last Broadcast",
                  "Confronted with the closed case file, his precinct CCTV override, and "
                  "the spliced October 17 master reel, Arthur Hale's composed facade "
                  "shatters. Blackwood state troopers take the retired chief into custody "
                  "before dawn. As the rain clears outside KBLW, Nora Vale steps quietly "
                  "behind the old microphone one final time—speaking without disguise as "
                  "Evelyn Voss to close the sixteen-year silence.",
                  100, true});

    content.addEnding(
        EndingDef{"the_wrong_accusation", "The Wrong Accusation",
                  "You point your accusation at the wrong person. Arthur Hale watches in "
                  "quiet relief as an innocent suspect is escorted out into the cold rain "
                  "while the real killer remains free. Before morning, the remaining reels "
                  "in the archive vanish, and by next week the demolition crew levels KBLW "
                  "—burying what happened at 2:17 AM forever.",
                  0, false});

    content.addEnding(
        EndingDef{"dead_air", "Dead Air",
                  "Your accusation lands without the hard physical chain of evidence "
                  "needed to break a retired police chief's alibi. Arthur Hale calmly "
                  "dismantles your case point by point before county supervisors arrive. "
                  "By sunrise the station doors are padlocked for demolition, the red ON "
                  "AIR bulb flickers out, and KBLW returns to dead air.",
                  0, false});

    content.addEnding(
        EndingDef{"the_sixth_voice", "The Sixth Voice",
                  "You uncover every buried layer of October 17, 2010: Arthur Hale's "
                  "murder of Daniel Kestrel, the erased 2006 county records, Evelyn Voss's "
                  "hidden life as Nora Vale, and the truth that she unlatched the basement "
                  "door for the man who lived in the walls. With Hale in handcuffs, Nora "
                  "threads Felix's restored 17-second strip onto the KBLW deck and opens "
                  "the live 91.7 FM transmitter. Across Blackwood, radios wake from static "
                  "to hear Daniel Kestrel's final words—returning a name and a voice to "
                  "the man who officially never existed.",
                  150, true});

    // ----- Disjoint Priority Ending Rules (unique priorities 40..10) --------
    // Priority 40: Secret ending — The Sixth Voice
    EndingRule secretRule;
    secretRule.endingId = "the_sixth_voice";
    secretRule.accusedId = "*";
    secretRule.accusationMatch = AccusationMatch::Correct;
    secretRule.minCluesFound = 8;
    secretRule.conditions.push_back(Condition{ConditionType::HasClue, "sixth_voice_fragment", 0});
    secretRule.conditions.push_back(Condition{ConditionType::HasClue, "crawlspace_journal", 0});
    secretRule.conditions.push_back(
        Condition{ConditionType::HasClue, "kestrel_expunged_record", 0});
    secretRule.conditions.push_back(Condition{ConditionType::FlagSet, "nora_identity_revealed", 0});
    secretRule.conditions.push_back(
        Condition{ConditionType::FlagSet, "sixth_voice_truth_unlocked", 0});
    secretRule.priority = 40;
    content.addEndingRule(secretRule);

    // Priority 30: True ending — The Last Broadcast
    EndingRule trueRule;
    trueRule.endingId = "the_last_broadcast";
    trueRule.accusedId = "*";
    trueRule.accusationMatch = AccusationMatch::Correct;
    trueRule.minCluesFound = 5;
    trueRule.conditions.push_back(Condition{ConditionType::HasClue, "sealed_case_file", 0});
    trueRule.conditions.push_back(Condition{ConditionType::HasClue, "cctv_override_log", 0});
    trueRule.conditions.push_back(Condition{ConditionType::HasClue, "spliced_master_tape", 0});
    trueRule.priority = 30;
    content.addEndingRule(trueRule);

    // Priority 20: Bad ending — Dead Air (rushed accusation with <= 4 clues)
    EndingRule rushedBadRule;
    rushedBadRule.endingId = "dead_air";
    rushedBadRule.accusedId = "*";
    rushedBadRule.accusationMatch = AccusationMatch::Any;
    rushedBadRule.minCluesFound = 0;
    rushedBadRule.maxCluesFound = 4;
    rushedBadRule.priority = 20;
    content.addEndingRule(rushedBadRule);

    // Priority 15: Bad ending — Dead Air (guessed Hale without core proofs)
    EndingRule uncorroboratedHaleRule;
    uncorroboratedHaleRule.endingId = "dead_air";
    uncorroboratedHaleRule.accusedId = "*";
    uncorroboratedHaleRule.accusationMatch = AccusationMatch::Correct;
    uncorroboratedHaleRule.minCluesFound = 5;
    uncorroboratedHaleRule.priority = 15;
    content.addEndingRule(uncorroboratedHaleRule);

    // Priority 10: Wrong accusation (accused innocent suspect with >= 5 clues)
    EndingRule wrongRule;
    wrongRule.endingId = "the_wrong_accusation";
    wrongRule.accusedId = "*";
    wrongRule.accusationMatch = AccusationMatch::Incorrect;
    wrongRule.minCluesFound = 5;
    wrongRule.priority = 10;
    content.addEndingRule(wrongRule);

    // ----- Configurable Case Solution & Start Point -------------------------
    CaseSolutionDef solution;
    solution.correctSuspectId = "arthur_hale";
    solution.minCluesToOpenAccusation = 1;
    content.setCaseSolution(solution);

    content.setStartLocation("broadcasting_studio");
    content.setStartScene("intro_arrival");
}

} // namespace content
} // namespace deadair
