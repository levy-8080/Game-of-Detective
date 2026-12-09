#pragma once

// Plain data structures describing story CONTENT (immutable definitions).
//
// Content is separate from STATE: these structs say what exists in the story
// (characters, locations, clues, dialogue...). The player's progress will be
// stored by managers in later milestones. Every definition is identified by a
// lower_snake_case string ID (see isValidId in Types.h).

#include <string>
#include <vector>

namespace deadair {

// ----- Story conditions and effects ----------------------------------------

// A requirement that must be true, e.g. "the player has clue X".
enum class ConditionType {
    HasClue,
    LacksClue,
    FlagSet,
    FlagNotSet,
    TrustAtLeast,            // id = character ID, value = minimum trust
    VisitedLocation,         // id = location ID
    InterrogatedCharacter,   // id = character ID
    NotInterrogatedCharacter // id = character ID
};

struct Condition {
    ConditionType type = ConditionType::HasClue;
    std::string id;
    int value = 0;
};

// A change to the game state, e.g. "add clue X" or "set flag Y".
enum class EffectType {
    AddClue,
    SetFlag,
    ClearFlag,
    ChangeTrust, // id = character ID, value = amount (+/-)
    UnlockLocation,
    RevealSecret,     // id = character ID
    MarkInterrogated, // id = character ID
    PlayCue,          // id = audio cue name for the frontend
    GoToScene         // id = scene ID
};

struct Effect {
    EffectType type = EffectType::SetFlag;
    std::string id;
    int value = 0;
};

// ----- Cast, places and evidence -------------------------------------------

struct CharacterDef {
    std::string id;                   // e.g. "felix_marr"
    std::string name;                 // display name
    std::string role;                 // short public description
    bool isSuspect = false;           // can be named in the final accusation
    double voicePitch = 1.0;          // multiplier for the dialogue blip pitch
    std::string locationId = "";      // where this character is present ("" = none)
    std::string dialogueSceneId = ""; // scene started on interrogation ("" = none)
};

struct LocationDef {
    std::string id;
    std::string name;
    std::string backgroundId;      // image key used by the frontend
    std::string description = "";  // short atmospheric room summary
    std::string entrySceneId = ""; // optional scene on arrival ("" = none)
    bool initiallyUnlocked = true; // available to travel to from game start
};

// A piece of evidence the player can discover.
struct ClueDef {
    std::string id;
    std::string name;
    std::string description;
    std::string locationId; // where it is normally found ("" = interrogation)
};

// ----- Dialogue -------------------------------------------------------------

struct ChoiceDef {
    std::string id; // unique within its dialogue node
    std::string text;
    std::vector<Condition> conditions; // ALL must pass for the choice to be shown
    std::vector<Effect> effects;
    std::string nextNodeId; // "" = the scene ends
};

struct DialogueNodeDef {
    std::string id;         // unique within its scene
    std::string speakerId;  // character ID, "" = narrator
    std::string expression; // portrait expression key, e.g. "calm"
    std::string text;
    std::vector<Effect> onEnter;
    std::vector<ChoiceDef> choices; // empty = linear line that uses nextNodeId
    std::string nextNodeId;
};

struct SceneDef {
    std::string id;
    std::string locationId;
    std::string backgroundId;
    std::string startNodeId;
    std::vector<DialogueNodeDef> nodes;
};

// ----- Endings & configurable case solution ---------------------------------

struct EndingDef {
    std::string id;
    std::string title;
    std::string description;
    int scoreBonus = 0;         // optional bonus points awarded when this ending is reached
    bool countsAsSolved = true; // false for failed-case endings (e.g., Dead Air / Wrong Accusation)
};

// Whether an EndingRule requires the final accusation to be correct,
// incorrect, or accepts either.
enum class AccusationMatch { Any, Correct, Incorrect };

// One rule for choosing an ending after the accusation.
// Rules are evaluated by descending priority; the unique highest-priority
// matching rule wins. Equal-priority ties produce ResultCode::Ambiguous.
struct EndingRule {
    std::string endingId;
    std::string accusedId;             // character ID, or "*" for any suspect
    std::vector<Condition> conditions; // ALL must pass
    int minCluesFound = 0;
    int maxCluesFound = -1; // -1 = no upper limit
    AccusationMatch accusationMatch = AccusationMatch::Any;
    int priority = 0; // higher value has higher priority
};

// Configurable solution and accusation unlock criteria for a case.
// Left unconfigured (empty correctSuspectId) when canonical story decisions
// have not yet been finalized. Never exposed in player-facing snapshots.
struct CaseSolutionDef {
    std::string correctSuspectId = ""; // empty = no solution configured
    int minCluesToOpenAccusation = 0;
    std::vector<Condition> openConditions; // ALL must pass to open accusation
};

} // namespace deadair
