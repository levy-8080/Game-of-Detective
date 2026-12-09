#pragma once

// ContentLibrary stores every story DEFINITION: characters, locations, clues
// (evidence), dialogue scenes with their choices and conditions, endings and
// the rules that select an ending.
//
// It is filled once at start-up (see ContentRegistry.h) and then only read.
// The add...() functions check that each ID is well-formed and unique; checks
// that need the whole story (for example "does this choice point to a node
// that exists?") belong to the StoryValidator planned for Milestone 2.
//
// Items are kept in std::vector so they stay in the order they were added,
// which keeps JSON output and tests deterministic. Look-ups are linear, which
// is fast enough for a story with a few hundred definitions.

#include "deadair/ContentTypes.h"
#include "deadair/Types.h"
#include "deadair/Version.h"

#include <cstddef>
#include <string>
#include <vector>

namespace deadair {

class ContentLibrary {
public:
    // ----- Adding content (returns DuplicateId / InvalidArgument on error) --
    Result addCharacter(const CharacterDef& character);
    Result addLocation(const LocationDef& location);
    Result addClue(const ClueDef& clue);
    Result addScene(const SceneDef& scene);
    Result addEnding(const EndingDef& ending);
    Result addEndingRule(const EndingRule& rule);

    // ----- Starting point & case solution metadata (validated by StoryValidator)
    void setStartLocation(std::string locationId);
    void setStartScene(std::string sceneId);
    void setCaseSolution(CaseSolutionDef solution);
    void setContentVersion(std::string version);

    const std::string& startLocationId() const { return m_startLocationId; }
    const std::string& startSceneId() const { return m_startSceneId; }
    bool hasCaseSolution() const { return !m_caseSolution.correctSuspectId.empty(); }
    const CaseSolutionDef& caseSolution() const { return m_caseSolution; }
    const std::string& contentVersion() const { return m_contentVersion; }

    // ----- Look-ups (return nullptr when the ID does not exist) -------------
    const CharacterDef* findCharacter(const std::string& id) const;
    const LocationDef* findLocation(const std::string& id) const;
    const ClueDef* findClue(const std::string& id) const;
    const SceneDef* findScene(const std::string& id) const;
    const EndingDef* findEnding(const std::string& id) const;
    const DialogueNodeDef* findDialogueNode(const std::string& sceneId,
                                            const std::string& nodeId) const;

    // ----- Read-only access to everything, in insertion order --------------
    const std::vector<CharacterDef>& characters() const { return m_characters; }
    const std::vector<LocationDef>& locations() const { return m_locations; }
    const std::vector<ClueDef>& clues() const { return m_clues; }
    const std::vector<SceneDef>& scenes() const { return m_scenes; }
    const std::vector<EndingDef>& endings() const { return m_endings; }
    const std::vector<EndingRule>& endingRules() const { return m_endingRules; }

    // True when no content of any kind has been added.
    bool isEmpty() const;

    // Total number of definitions of all kinds (useful for diagnostics).
    std::size_t totalCount() const;

private:
    std::vector<CharacterDef> m_characters;
    std::vector<LocationDef> m_locations;
    std::vector<ClueDef> m_clues;
    std::vector<SceneDef> m_scenes;
    std::vector<EndingDef> m_endings;
    std::vector<EndingRule> m_endingRules;
    std::string m_startLocationId;
    std::string m_startSceneId;
    CaseSolutionDef m_caseSolution;
    std::string m_contentVersion = kDefaultContentVersion;
};

} // namespace deadair
