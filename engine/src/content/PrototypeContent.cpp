// DEAD AIR — Milestone 2 isolated playable prototype content.
//
// IMPORTANT:
//   * This is PROTOTYPE-ONLY gameplay data kept strictly separate from
//     buildDefaultContent().
//   * Every dialogue line below is PLACEHOLDER gameplay text, NOT final script.
//   * Uses ONLY established canon facts (abandoned radio station, Broadcasting
//     Studio, Audio Archive, Felix Marr as former sound engineer, the 17-second
//     gap in the original recording, and Felix's claim that someone ordered him
//     to erase 17 seconds of audio).
//   * Does NOT decide who gave the order, the sixth voice, the unidentified
//     listener, the correct accusation, or the four endings.

#include "deadair/ContentRegistry.h"

namespace deadair {

ContentLibrary buildPrototypeContent() {
    ContentLibrary content;
    content.setContentVersion("deadair-prototype-1.0");

    // ----- Locations --------------------------------------------------------
    LocationDef studio;
    studio.id = "broadcasting_studio";
    studio.name = "Broadcasting Studio";
    studio.backgroundId = "bg_broadcasting_studio";
    studio.description = "[Prototype] The Broadcasting Studio of the abandoned radio station. "
                         "The old mixing console sits in the dim light.";
    studio.initiallyUnlocked = true;
    content.addLocation(studio);

    LocationDef archive;
    archive.id = "audio_archive";
    archive.name = "Audio Archive";
    archive.backgroundId = "bg_audio_archive";
    archive.description = "[Prototype] The Audio Archive of the abandoned radio station. "
                          "Shelves of labeled broadcast reels line the walls.";
    archive.initiallyUnlocked = true;
    content.addLocation(archive);

    // ----- Characters -------------------------------------------------------
    CharacterDef felix;
    felix.id = "felix_marr";
    felix.name = "Felix Marr";
    felix.role = "Former sound engineer";
    felix.isSuspect = true;
    felix.voicePitch = 1.05;
    felix.locationId = "broadcasting_studio";
    felix.dialogueSceneId = "felix_interrogation";
    content.addCharacter(felix);

    // ----- Evidence ---------------------------------------------------------
    ClueDef tapeGap;
    tapeGap.id = "recording_gap_17s";
    tapeGap.name = "Original Broadcast Recording (17-Second Gap)";
    tapeGap.description = "[Prototype] An archived copy of the original broadcast recording. "
                          "Exactly 17 seconds of audio have been erased from the tape.";
    tapeGap.locationId = "audio_archive";
    content.addClue(tapeGap);

    // ----- Scene 1: Prototype intro -----------------------------------------
    SceneDef introScene;
    introScene.id = "prototype_intro";
    introScene.locationId = "broadcasting_studio";
    introScene.backgroundId = "bg_broadcasting_studio";
    introScene.startNodeId = "intro_arrival";

    DialogueNodeDef introNode;
    introNode.id = "intro_arrival";
    introNode.speakerId = "";
    introNode.expression = "";
    introNode.text = "[Prototype] You begin the investigation in the Broadcasting Studio "
                     "of the abandoned radio station. Felix Marr is standing nearby.";
    introNode.nextNodeId = ""; // advancing enters Investigation phase
    introScene.nodes.push_back(introNode);
    content.addScene(introScene);

    // ----- Scene 2: Felix Marr interrogation --------------------------------
    SceneDef felixScene;
    felixScene.id = "felix_interrogation";
    felixScene.locationId = "broadcasting_studio";
    felixScene.backgroundId = "bg_broadcasting_studio";
    felixScene.startNodeId = "felix_greeting";

    DialogueNodeDef greeting;
    greeting.id = "felix_greeting";
    greeting.speakerId = "felix_marr";
    greeting.expression = "nervous";
    greeting.text = "[Prototype] Felix Marr fidgets beside the console. "
                    "\"What do you want to ask me, Detective?\"";

    ChoiceDef askRole;
    askRole.id = "ask_role";
    askRole.text = "[Prototype] Ask about his former job at the station.";
    askRole.effects.push_back(Effect{EffectType::SetFlag, "asked_felix_role", 0});
    askRole.nextNodeId = "felix_role_reply";
    greeting.choices.push_back(askRole);

    ChoiceDef confrontGap;
    confrontGap.id = "confront_17_seconds";
    confrontGap.text = "[Prototype] Confront Felix about the 17-second gap in the recording.";
    confrontGap.conditions.push_back(Condition{ConditionType::HasClue, "recording_gap_17s", 0});
    confrontGap.effects.push_back(Effect{EffectType::SetFlag, "confronted_felix_gap", 0});
    confrontGap.nextNodeId = "felix_gap_reply";
    greeting.choices.push_back(confrontGap);

    ChoiceDef endTalk;
    endTalk.id = "end_conversation";
    endTalk.text = "[Prototype] Step back to the studio.";
    endTalk.nextNodeId = ""; // returns to Investigation phase
    greeting.choices.push_back(endTalk);

    DialogueNodeDef roleReply;
    roleReply.id = "felix_role_reply";
    roleReply.speakerId = "felix_marr";
    roleReply.expression = "impatient";
    roleReply.text = "[Prototype] \"I was the sound engineer here. "
                     "I handled the broadcasts and the old recordings.\"";
    roleReply.nextNodeId = "felix_greeting";

    DialogueNodeDef gapReply;
    gapReply.id = "felix_gap_reply";
    gapReply.speakerId = "felix_marr";
    gapReply.expression = "tense";
    gapReply.text = "[Prototype] \"You checked the archive tape... Fine. I edited the "
                    "original broadcast. Someone ordered me to erase 17 seconds of audio.\"";
    gapReply.onEnter.push_back(Effect{EffectType::SetFlag, "felix_admitted_17s_edit", 0});
    gapReply.nextNodeId = "felix_gap_followup";

    DialogueNodeDef gapFollowup;
    gapFollowup.id = "felix_gap_followup";
    gapFollowup.speakerId = "";
    gapFollowup.expression = "";
    gapFollowup.text = "[Prototype] Felix refuses to say who gave the order. "
                       "His claim about the 17 erased seconds is logged in your notes.";
    gapFollowup.onEnter.push_back(Effect{EffectType::SetFlag, "prototype_confrontation_done", 0});
    gapFollowup.nextNodeId = ""; // advancing returns to Investigation phase

    felixScene.nodes.push_back(greeting);
    felixScene.nodes.push_back(roleReply);
    felixScene.nodes.push_back(gapReply);
    felixScene.nodes.push_back(gapFollowup);
    content.addScene(felixScene);

    // ----- Starting point ---------------------------------------------------
    content.setStartLocation("broadcasting_studio");
    content.setStartScene("prototype_intro");

    return content;
}

} // namespace deadair
