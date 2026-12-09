#include "deadair/StoryValidator.h"

#include <algorithm>

namespace deadair {

namespace {

bool containsId(const std::vector<std::string>& seen, const std::string& id) {
    return std::find(seen.begin(), seen.end(), id) != seen.end();
}

void checkUniqueValidId(std::vector<std::string>& seen, const std::string& id, const char* kind,
                        const std::string& context, ValidationReport& report) {
    if (!isValidId(id)) {
        report.errors.push_back(context + "Invalid " + kind + " ID '" + id +
                                "' (expected lower_snake_case).");
        return;
    }
    if (containsId(seen, id)) {
        report.errors.push_back(context + "Duplicate " + kind + " ID '" + id + "'.");
        return;
    }
    seen.push_back(id);
}

void validateCondition(const ContentLibrary& content, const Condition& condition,
                       const std::string& context, ValidationReport& report) {
    if (!isValidId(condition.id)) {
        report.errors.push_back(context + "Condition has invalid ID '" + condition.id + "'.");
        return;
    }

    switch (condition.type) {
    case ConditionType::HasClue:
    case ConditionType::LacksClue:
        if (content.findClue(condition.id) == nullptr) {
            report.errors.push_back(context + "Condition references missing evidence '" +
                                    condition.id + "'.");
        }
        break;
    case ConditionType::VisitedLocation:
        if (content.findLocation(condition.id) == nullptr) {
            report.errors.push_back(context + "Condition references missing location '" +
                                    condition.id + "'.");
        }
        break;
    case ConditionType::TrustAtLeast:
    case ConditionType::InterrogatedCharacter:
    case ConditionType::NotInterrogatedCharacter:
        if (content.findCharacter(condition.id) == nullptr) {
            report.errors.push_back(context + "Condition references missing character '" +
                                    condition.id + "'.");
        }
        break;
    case ConditionType::FlagSet:
    case ConditionType::FlagNotSet:
        // Flags are dynamic boolean IDs; format was already validated above.
        break;
    }
}

void validateEffect(const ContentLibrary& content, const Effect& effect, const std::string& context,
                    ValidationReport& report) {
    if (!isValidId(effect.id)) {
        report.errors.push_back(context + "Effect has invalid ID '" + effect.id + "'.");
        return;
    }

    switch (effect.type) {
    case EffectType::AddClue:
        if (content.findClue(effect.id) == nullptr) {
            report.errors.push_back(context + "Effect references missing evidence '" + effect.id +
                                    "'.");
        }
        break;
    case EffectType::UnlockLocation:
        if (content.findLocation(effect.id) == nullptr) {
            report.errors.push_back(context + "Effect references missing location '" + effect.id +
                                    "'.");
        }
        break;
    case EffectType::ChangeTrust:
    case EffectType::RevealSecret:
    case EffectType::MarkInterrogated:
        if (content.findCharacter(effect.id) == nullptr) {
            report.errors.push_back(context + "Effect references missing character '" + effect.id +
                                    "'.");
        }
        break;
    case EffectType::GoToScene:
        if (content.findScene(effect.id) == nullptr) {
            report.errors.push_back(context + "Effect references missing scene '" + effect.id +
                                    "'.");
        }
        break;
    case EffectType::SetFlag:
    case EffectType::ClearFlag:
    case EffectType::PlayCue:
        // Flags and audio cues only need a valid lower_snake_case ID.
        break;
    }
}

bool sceneContainsNode(const SceneDef& scene, const std::string& nodeId) {
    for (const DialogueNodeDef& node : scene.nodes) {
        if (node.id == nodeId) {
            return true;
        }
    }
    return false;
}

} // namespace

Result ValidationReport::toResult() const {
    if (ok()) {
        return Result::success();
    }
    std::string combined = "Content validation failed (" + std::to_string(errors.size()) +
                           " error(s)): " + errors.front();
    return Result::failure(ResultCode::InvalidState, combined);
}

ValidationReport StoryValidator::validate(const ContentLibrary& content) const {
    ValidationReport report;

    // 1. Check starting location and optional starting scene.
    if (content.startLocationId().empty()) {
        report.errors.push_back("Starting location ID is not set.");
    } else if (!isValidId(content.startLocationId())) {
        report.errors.push_back("Starting location ID '" + content.startLocationId() +
                                "' is invalid.");
    } else if (content.findLocation(content.startLocationId()) == nullptr) {
        report.errors.push_back("Starting location '" + content.startLocationId() +
                                "' does not exist.");
    }

    if (!content.startSceneId().empty()) {
        if (!isValidId(content.startSceneId())) {
            report.errors.push_back("Starting scene ID '" + content.startSceneId() +
                                    "' is invalid.");
        } else if (content.findScene(content.startSceneId()) == nullptr) {
            report.errors.push_back("Starting scene '" + content.startSceneId() +
                                    "' does not exist.");
        }
    }

    // 2. Locations.
    std::vector<std::string> seenLocations;
    for (const LocationDef& loc : content.locations()) {
        checkUniqueValidId(seenLocations, loc.id, "location", "", report);
        if (!loc.entrySceneId.empty()) {
            if (!isValidId(loc.entrySceneId) || content.findScene(loc.entrySceneId) == nullptr) {
                report.errors.push_back("Location '" + loc.id +
                                        "' references missing entry scene '" + loc.entrySceneId +
                                        "'.");
            }
        }
    }

    // 3. Characters.
    std::vector<std::string> seenCharacters;
    for (const CharacterDef& character : content.characters()) {
        checkUniqueValidId(seenCharacters, character.id, "character", "", report);
        if (!character.locationId.empty()) {
            if (!isValidId(character.locationId) ||
                content.findLocation(character.locationId) == nullptr) {
                report.errors.push_back("Character '" + character.id +
                                        "' references missing location '" + character.locationId +
                                        "'.");
            }
        }
        if (!character.dialogueSceneId.empty()) {
            if (!isValidId(character.dialogueSceneId) ||
                content.findScene(character.dialogueSceneId) == nullptr) {
                report.errors.push_back("Character '" + character.id +
                                        "' references missing dialogue scene '" +
                                        character.dialogueSceneId + "'.");
            }
        }
    }

    // 4. Evidence / clues.
    std::vector<std::string> seenClues;
    for (const ClueDef& clue : content.clues()) {
        checkUniqueValidId(seenClues, clue.id, "evidence", "", report);
        if (!clue.locationId.empty()) {
            if (!isValidId(clue.locationId) || content.findLocation(clue.locationId) == nullptr) {
                report.errors.push_back("Evidence '" + clue.id + "' references missing location '" +
                                        clue.locationId + "'.");
            }
        }
    }

    // 5. Scenes, dialogue nodes, choices, conditions, and effects.
    std::vector<std::string> seenScenes;
    for (const SceneDef& scene : content.scenes()) {
        const std::string sceneCtx = "Scene '" + scene.id + "': ";
        checkUniqueValidId(seenScenes, scene.id, "scene", "", report);

        if (!scene.locationId.empty()) {
            if (!isValidId(scene.locationId) || content.findLocation(scene.locationId) == nullptr) {
                report.errors.push_back(sceneCtx + "references missing location '" +
                                        scene.locationId + "'.");
            }
        }

        if (scene.nodes.empty()) {
            report.errors.push_back(sceneCtx + "contains no dialogue nodes.");
        }

        if (!isValidId(scene.startNodeId) || !sceneContainsNode(scene, scene.startNodeId)) {
            report.errors.push_back(sceneCtx + "start node '" + scene.startNodeId +
                                    "' does not exist in this scene.");
        }

        std::vector<std::string> seenNodes;
        for (const DialogueNodeDef& node : scene.nodes) {
            const std::string nodeCtx = "Scene '" + scene.id + "', node '" + node.id + "': ";
            checkUniqueValidId(seenNodes, node.id, "dialogue node", sceneCtx, report);

            if (!node.speakerId.empty()) {
                if (!isValidId(node.speakerId) ||
                    content.findCharacter(node.speakerId) == nullptr) {
                    report.errors.push_back(nodeCtx + "references missing speaker '" +
                                            node.speakerId + "'.");
                }
            }

            if (!node.nextNodeId.empty()) {
                if (!isValidId(node.nextNodeId) || !sceneContainsNode(scene, node.nextNodeId)) {
                    report.errors.push_back(nodeCtx + "nextNodeId '" + node.nextNodeId +
                                            "' does not exist in scene '" + scene.id + "'.");
                }
            }

            for (const Effect& effect : node.onEnter) {
                validateEffect(content, effect, nodeCtx + "onEnter: ", report);
            }

            std::vector<std::string> seenChoices;
            for (const ChoiceDef& choice : node.choices) {
                const std::string choiceCtx = nodeCtx + "choice '" + choice.id + "': ";
                checkUniqueValidId(seenChoices, choice.id, "choice", nodeCtx, report);

                if (!choice.nextNodeId.empty()) {
                    if (!isValidId(choice.nextNodeId) ||
                        !sceneContainsNode(scene, choice.nextNodeId)) {
                        report.errors.push_back(choiceCtx + "target node '" + choice.nextNodeId +
                                                "' does not exist in scene '" + scene.id + "'.");
                    }
                }

                for (const Condition& condition : choice.conditions) {
                    validateCondition(content, condition, choiceCtx, report);
                }
                for (const Effect& effect : choice.effects) {
                    validateEffect(content, effect, choiceCtx, report);
                }
            }
        }
    }

    // 6. Endings and ending rules.
    std::vector<std::string> seenEndings;
    for (const EndingDef& ending : content.endings()) {
        checkUniqueValidId(seenEndings, ending.id, "ending", "", report);
    }

    for (std::size_t i = 0; i < content.endingRules().size(); ++i) {
        const EndingRule& rule = content.endingRules()[i];
        const std::string ruleCtx = "EndingRule[" + std::to_string(i) + "]: ";

        if (!isValidId(rule.endingId) || content.findEnding(rule.endingId) == nullptr) {
            report.errors.push_back(ruleCtx + "references missing ending '" + rule.endingId + "'.");
        }
        if (rule.accusedId != "*") {
            if (!isValidId(rule.accusedId) || content.findCharacter(rule.accusedId) == nullptr) {
                report.errors.push_back(ruleCtx + "references missing accused character '" +
                                        rule.accusedId + "'.");
            }
        }
        if (rule.minCluesFound < 0) {
            report.errors.push_back(ruleCtx + "minCluesFound must not be negative.");
        }
        if (rule.maxCluesFound >= 0 && rule.maxCluesFound < rule.minCluesFound) {
            report.errors.push_back(ruleCtx + "maxCluesFound (" +
                                    std::to_string(rule.maxCluesFound) +
                                    ") must not be less than minCluesFound (" +
                                    std::to_string(rule.minCluesFound) + ").");
        }
        for (const Condition& condition : rule.conditions) {
            validateCondition(content, condition, ruleCtx, report);
        }
    }

    // 7. Optional case solution & accusation unlock criteria.
    const CaseSolutionDef& solution = content.caseSolution();
    if (!solution.correctSuspectId.empty()) {
        if (!isValidId(solution.correctSuspectId)) {
            report.errors.push_back("CaseSolution has invalid correctSuspectId '" +
                                    solution.correctSuspectId + "'.");
        } else {
            const CharacterDef* culprit = content.findCharacter(solution.correctSuspectId);
            if (culprit == nullptr) {
                report.errors.push_back("CaseSolution references missing suspect '" +
                                        solution.correctSuspectId + "'.");
            } else if (!culprit->isSuspect) {
                report.errors.push_back("CaseSolution target '" + solution.correctSuspectId +
                                        "' is not marked as a suspect.");
            }
        }
    }
    if (solution.minCluesToOpenAccusation < 0) {
        report.errors.push_back("CaseSolution minCluesToOpenAccusation must not be negative.");
    }
    for (const Condition& condition : solution.openConditions) {
        validateCondition(content, condition, "CaseSolution: ", report);
    }

    return report;
}

} // namespace deadair
