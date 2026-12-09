#include "deadair/ContentLibrary.h"

#include <utility>

namespace deadair {

namespace {

// Finds the item with the given ID in any vector of definitions that have an
// `id` member. Returns nullptr if it is not there.
template <typename Def>
const Def* findById(const std::vector<Def>& items, const std::string& id) {
    for (const Def& item : items) {
        if (item.id == id) {
            return &item;
        }
    }
    return nullptr;
}

// Checks that a new ID is well-formed and not used yet by `existing`.
template <typename Def>
Result checkNewId(const std::vector<Def>& existing, const std::string& id, const char* kind) {
    if (!isValidId(id)) {
        return Result::failure(ResultCode::InvalidArgument, std::string("Invalid ") + kind +
                                                                " ID '" + id +
                                                                "' (expected lower_snake_case)");
    }
    if (findById(existing, id) != nullptr) {
        return Result::failure(ResultCode::DuplicateId,
                               std::string("Duplicate ") + kind + " ID '" + id + "'");
    }
    return Result::success();
}

// Dialogue nodes must have unique IDs within their scene, and choices unique
// IDs within their node.
Result checkSceneStructure(const SceneDef& scene) {
    std::vector<DialogueNodeDef> seenNodes;
    for (const DialogueNodeDef& node : scene.nodes) {
        Result nodeCheck = checkNewId(seenNodes, node.id, "dialogue node");
        if (!nodeCheck.ok()) {
            nodeCheck.message += " in scene '" + scene.id + "'";
            return nodeCheck;
        }
        seenNodes.push_back(node);

        std::vector<ChoiceDef> seenChoices;
        for (const ChoiceDef& choice : node.choices) {
            Result choiceCheck = checkNewId(seenChoices, choice.id, "choice");
            if (!choiceCheck.ok()) {
                choiceCheck.message += " in node '" + node.id + "' of scene '" + scene.id + "'";
                return choiceCheck;
            }
            seenChoices.push_back(choice);
        }
    }
    return Result::success();
}

} // namespace

Result ContentLibrary::addCharacter(const CharacterDef& character) {
    Result check = checkNewId(m_characters, character.id, "character");
    if (check.ok()) {
        m_characters.push_back(character);
    }
    return check;
}

Result ContentLibrary::addLocation(const LocationDef& location) {
    Result check = checkNewId(m_locations, location.id, "location");
    if (check.ok()) {
        m_locations.push_back(location);
    }
    return check;
}

Result ContentLibrary::addClue(const ClueDef& clue) {
    Result check = checkNewId(m_clues, clue.id, "clue");
    if (check.ok()) {
        m_clues.push_back(clue);
    }
    return check;
}

Result ContentLibrary::addScene(const SceneDef& scene) {
    Result check = checkNewId(m_scenes, scene.id, "scene");
    if (!check.ok()) {
        return check;
    }
    check = checkSceneStructure(scene);
    if (check.ok()) {
        m_scenes.push_back(scene);
    }
    return check;
}

Result ContentLibrary::addEnding(const EndingDef& ending) {
    Result check = checkNewId(m_endings, ending.id, "ending");
    if (check.ok()) {
        m_endings.push_back(ending);
    }
    return check;
}

Result ContentLibrary::addEndingRule(const EndingRule& rule) {
    if (!isValidId(rule.endingId)) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Ending rule has invalid ending ID '" + rule.endingId + "'");
    }
    if (rule.accusedId != "*" && !isValidId(rule.accusedId)) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Ending rule has invalid accused ID '" + rule.accusedId + "'");
    }
    if (rule.minCluesFound < 0) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Ending rule minCluesFound must not be negative");
    }
    if (rule.maxCluesFound >= 0 && rule.maxCluesFound < rule.minCluesFound) {
        return Result::failure(ResultCode::InvalidArgument,
                               "Ending rule maxCluesFound must not be less than minCluesFound");
    }
    m_endingRules.push_back(rule);
    return Result::success();
}

void ContentLibrary::setStartLocation(std::string locationId) {
    m_startLocationId = std::move(locationId);
}

void ContentLibrary::setStartScene(std::string sceneId) {
    m_startSceneId = std::move(sceneId);
}

void ContentLibrary::setCaseSolution(CaseSolutionDef solution) {
    m_caseSolution = std::move(solution);
}

void ContentLibrary::setContentVersion(std::string version) {
    m_contentVersion = std::move(version);
}

const CharacterDef* ContentLibrary::findCharacter(const std::string& id) const {
    return findById(m_characters, id);
}

const LocationDef* ContentLibrary::findLocation(const std::string& id) const {
    return findById(m_locations, id);
}

const ClueDef* ContentLibrary::findClue(const std::string& id) const {
    return findById(m_clues, id);
}

const SceneDef* ContentLibrary::findScene(const std::string& id) const {
    return findById(m_scenes, id);
}

const EndingDef* ContentLibrary::findEnding(const std::string& id) const {
    return findById(m_endings, id);
}

const DialogueNodeDef* ContentLibrary::findDialogueNode(const std::string& sceneId,
                                                        const std::string& nodeId) const {
    const SceneDef* scene = findScene(sceneId);
    if (scene == nullptr) {
        return nullptr;
    }
    return findById(scene->nodes, nodeId);
}

bool ContentLibrary::isEmpty() const {
    return totalCount() == 0;
}

std::size_t ContentLibrary::totalCount() const {
    return m_characters.size() + m_locations.size() + m_clues.size() + m_scenes.size() +
           m_endings.size() + m_endingRules.size();
}

} // namespace deadair
