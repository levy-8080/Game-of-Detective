// DEAD AIR — Pure DOM presentation renderer (Milestone M5).
//
// Translates the authoritative C++ getView() JSON snapshot into DOM updates.
// Contains ZERO story logic, condition checks, or hardcoded dialogue/choices.

import {
    FALLBACK_BACKGROUND,
    FALLBACK_PORTRAIT,
    resolveBackgroundUrl,
    resolvePortraitUrl,
    withRetryParam,
} from "./assets.js";
import { getViewBackgroundId } from "./transitions.js";

function formatExpressionLabel(expression) {
    if (!expression) {
        return "";
    }
    return expression.charAt(0).toUpperCase() + expression.slice(1);
}

function formatDurationMs(ms) {
    const safeMs = Math.max(0, Number(ms) || 0);
    const totalTenths = Math.floor(safeMs / 100);
    const tenths = totalTenths % 10;
    const totalSec = Math.floor(totalTenths / 10);
    const sec = totalSec % 60;
    const min = Math.floor(totalSec / 60);
    return `${String(min).padStart(2, "0")}:${String(sec).padStart(2, "0")}.${tenths}`;
}

export class GameRenderer {
    constructor(elements, handlers) {
        this.el = elements;
        this.handlers = handlers;
        this.currentBgSrc = "";
        this.currentPortraitSrc = "";
        this.noticeTimer = null;
        this.selectedSuspectId = "";

        this.setupImageFallbacks();
    }

    setupImageFallbacks() {
        this.attachResilientImage(this.el.sceneBgImg, FALLBACK_BACKGROUND, () => {
            this.currentBgSrc = "";
        });
        this.attachResilientImage(this.el.menuBgImg, FALLBACK_BACKGROUND);
        this.attachResilientImage(this.el.portraitImg, FALLBACK_PORTRAIT, () => {
            this.currentPortraitSrc = "";
        });
    }

    // Retries transient GitHub Pages / mobile image load errors twice before
    // falling back to local SVG, and resets cached src on fallback so revisiting
    // the scene retries loading the real artwork.
    attachResilientImage(imgEl, fallbackUrl, onPermanentFallback = null) {
        if (!imgEl) {
            return;
        }
        const handleError = () => {
            const currentSrc = imgEl.getAttribute("src") || "";
            if (!currentSrc || currentSrc === fallbackUrl) {
                return;
            }
            const originalUrl = imgEl.dataset.targetSrc || currentSrc.split("?")[0];
            const attempt = Number(imgEl.dataset.retryCount || "0") + 1;
            if (attempt <= 2) {
                imgEl.dataset.retryCount = String(attempt);
                const delayMs = attempt === 1 ? 500 : 1400;
                setTimeout(() => {
                    // Only apply retry if the image wasn't swapped to a newer asset meanwhile.
                    if ((imgEl.dataset.targetSrc || originalUrl) === originalUrl) {
                        imgEl.setAttribute("src", withRetryParam(originalUrl, attempt));
                    }
                }, delayMs);
                return;
            }
            imgEl.dataset.retryCount = "0";
            imgEl.setAttribute("src", fallbackUrl);
            if (typeof onPermanentFallback === "function") {
                onPermanentFallback();
            }
        };

        imgEl.addEventListener("error", handleError);

        // Catch images that already failed before the ES module finished loading
        // (e.g., an early CDN hiccup on main_menu.jpg before DOMContentLoaded).
        if (imgEl.complete && imgEl.naturalWidth === 0 && imgEl.getAttribute("src")) {
            handleError();
        }
    }

    assignImageSrc(imgEl, url) {
        if (!imgEl || !url) {
            return;
        }
        imgEl.dataset.targetSrc = url;
        imgEl.dataset.retryCount = "0";
        imgEl.setAttribute("src", url);
    }

    showScreen(screenName) {
        const isMenu = screenName === "menu";
        this.el.menuScreen.hidden = !isMenu;
        this.el.gameScreen.hidden = isMenu;
    }

    setMenuStatus(message, isError = false) {
        if (!this.el.menuStatus) {
            return;
        }
        this.el.menuStatus.textContent = message || "";
        this.el.menuStatus.classList.toggle("is-error", Boolean(isError));
    }

    setMenuLoading(loading) {
        this.el.btnNewGame.disabled = Boolean(loading);
        this.el.btnNewGame.textContent = loading ? "Initializing Engine..." : "New Investigation";
        if (this.el.btnContinue && loading) {
            this.el.btnContinue.disabled = true;
        }
    }

    setContinueAvailable(autosaveRecord) {
        if (!this.el.btnContinue) {
            return;
        }
        const hasSave = Boolean(autosaveRecord && autosaveRecord.payload);
        this.el.btnContinue.disabled = !hasSave;
        this.el.btnContinue.classList.toggle("menu-btn-disabled", !hasSave);
        this.el.btnContinue.setAttribute("aria-disabled", hasSave ? "false" : "true");
        if (this.el.btnContinueNote) {
            this.el.btnContinueNote.textContent = hasSave
                ? `${autosaveRecord.locationName || "Saved"} · ${autosaveRecord.cluesCount ?? 0} Clues`
                : "No Save";
        }
    }

    setDialogueText(text) {
        this.el.dialogueText.textContent = text;
    }

    setDialogueCompleteState(isComplete, view) {
        const hasChoices = Boolean(view && Array.isArray(view.choices) && view.choices.length > 0);
        const canAdv = Boolean(view && view.canAdvance);

        if (this.el.advanceHint) {
            if (!isComplete) {
                this.el.advanceHint.textContent = "Enter / Space or click to reveal";
                this.el.advanceHint.hidden = false;
            } else if (canAdv && !hasChoices) {
                this.el.advanceHint.textContent = "Continue ▸  (Enter / Space / Click)";
                this.el.advanceHint.hidden = false;
            } else if (hasChoices) {
                this.el.advanceHint.textContent = "Use ↑ / ↓ and Enter, or click an option";
                this.el.advanceHint.hidden = false;
            } else {
                this.el.advanceHint.hidden = true;
            }
        }
    }

    showNotice(message, isError = false) {
        if (!this.el.noticeBanner) {
            return;
        }
        if (this.noticeTimer !== null) {
            clearTimeout(this.noticeTimer);
            this.noticeTimer = null;
        }
        if (!message) {
            this.el.noticeBanner.hidden = true;
            return;
        }
        this.el.noticeBanner.textContent = message;
        this.el.noticeBanner.classList.toggle("is-error", Boolean(isError));
        this.el.noticeBanner.hidden = false;
        this.noticeTimer = setTimeout(() => {
            this.el.noticeBanner.hidden = true;
            this.noticeTimer = null;
        }, 4200);
    }

    updateAudioButtons(settings) {
        const master = settings.masterVolume !== undefined ? settings.masterVolume : 1;
        const muted = !settings.soundEnabled || master <= 0;
        const label = muted ? "Sound: Off" : "Sound: On";
        for (const btn of [this.el.btnHudMute, this.el.btnDialogueMute]) {
            if (!btn) {
                continue;
            }
            btn.textContent = label;
            btn.setAttribute("aria-pressed", muted ? "true" : "false");
            btn.classList.toggle("is-muted", muted);
        }
    }

    syncSettingsModal(settings) {
        this.el.settingSoundEnabled.checked = settings.soundEnabled;
        if (this.el.settingMasterVolume && this.el.settingMasterValue) {
            const masterPct = Math.round((settings.masterVolume ?? 0.75) * 100);
            this.el.settingMasterVolume.value = String(masterPct);
            this.el.settingMasterValue.textContent = `${masterPct}%`;
        }
        const dialoguePct = Math.round((settings.dialogueVolume ?? settings.volume ?? 0.65) * 100);
        this.el.settingVolume.value = String(dialoguePct);
        this.el.settingVolumeValue.textContent = `${dialoguePct}%`;
        if (this.el.settingAmbientVolume && this.el.settingAmbientValue) {
            const ambPct = Math.round((settings.ambientVolume ?? 0.4) * 100);
            this.el.settingAmbientVolume.value = String(ambPct);
            this.el.settingAmbientValue.textContent = `${ambPct}%`;
        }
        this.el.settingSpeed.value = String(settings.revealIntervalMs);
        this.el.settingSpeedValue.textContent = `${settings.revealIntervalMs} ms`;
        this.el.settingReducedMotion.checked = settings.reducedMotion;
    }

    renderView(view, selectedChoiceIndex = 0) {
        if (!view) {
            return;
        }

        // 1. Top HUD bar.
        const locName = view.currentLocation ? view.currentLocation.name : "Unknown Location";
        this.el.hudLocation.textContent = locName;

        const clueCount = Array.isArray(view.evidence) ? view.evidence.length : 0;
        this.el.hudEvidenceCount.textContent = String(clueCount);
        if (this.el.hudGearBadge) {
            this.el.hudGearBadge.textContent = String(clueCount);
            this.el.hudGearBadge.hidden = clueCount <= 0;
        }
        const phaseLabels = {
            scene: "ON AIR — DIALOGUE",
            investigation: "INVESTIGATION",
            accusation: "FINAL ACCUSATION",
            ending: "CASE CLOSED",
        };
        this.el.hudPhaseTag.textContent =
            phaseLabels[view.phase] || String(view.phase || "").toUpperCase();

        // 2. Stage background (swapped only when URL changes).
        const bgUrl = resolveBackgroundUrl(getViewBackgroundId(view));
        if (bgUrl !== this.currentBgSrc) {
            this.currentBgSrc = bgUrl;
            this.assignImageSrc(this.el.sceneBgImg, bgUrl);
            this.el.sceneBgImg.setAttribute("alt", locName);
        }

        // 3. Character portrait (static image — shown when a character speaks
        //    or is actively being interrogated; hidden on accusation/ending screens).
        if (view.phase === "accusation" || view.phase === "ending") {
            this.el.portraitWrap.hidden = true;
            this.currentPortraitSrc = "";
        } else {
            this.renderPortrait(view);
        }

        // 4. Phase panels: Dialogue, Investigation, Accusation, or Ending.
        const inScene = view.phase === "scene" && view.line !== null;
        const inInvestigation = view.phase === "investigation";
        const inAccusation = view.phase === "accusation";
        const inEnding = view.phase === "ending";

        this.el.dialoguePanel.hidden = !inScene;
        this.el.investigationPanel.hidden = !inInvestigation;
        if (this.el.accusationPanel) {
            this.el.accusationPanel.hidden = !inAccusation;
        }
        if (this.el.endingPanel) {
            this.el.endingPanel.hidden = !inEnding;
        }

        if (inScene) {
            this.renderDialoguePanel(view, selectedChoiceIndex);
        } else if (inInvestigation) {
            this.selectedSuspectId = "";
            this.renderInvestigationPanel(view);
        } else if (inAccusation) {
            this.renderAccusationPanel(view);
        } else if (inEnding) {
            this.selectedSuspectId = "";
            this.renderEndingPanel(view);
        }

        // 5. Evidence inventory drawer contents (always kept in sync with C++).
        this.renderEvidenceDrawer(view);
    }

    renderPortrait(view) {
        let characterId = "";
        let characterName = "";
        let expression = "";

        if (view.phase === "scene" && view.line && view.line.speakerId) {
            characterId = view.line.speakerId;
            characterName = view.line.speakerName || characterId;
            expression = view.line.expression || "";
        } else if (view.currentCharacter && view.currentCharacter.id) {
            characterId = view.currentCharacter.id;
            characterName = view.currentCharacter.name || characterId;
        }

        const portraitUrl = resolvePortraitUrl(characterId, expression);
        if (!portraitUrl) {
            this.el.portraitWrap.hidden = true;
            this.currentPortraitSrc = "";
            return;
        }

        this.el.portraitWrap.hidden = false;
        if (portraitUrl !== this.currentPortraitSrc) {
            this.currentPortraitSrc = portraitUrl;
            this.assignImageSrc(this.el.portraitImg, portraitUrl);
        }
        this.el.portraitImg.setAttribute("alt", characterName);
        this.el.portraitName.textContent = characterName;
        const exprText = formatExpressionLabel(expression);
        this.el.portraitExpression.textContent = exprText;
        this.el.portraitExpression.hidden = !exprText;
    }

    renderDialoguePanel(view, selectedChoiceIndex) {
        const line = view.line;
        const isNarrator = !line.speakerId;
        this.el.speakerName.textContent = isNarrator
            ? "Narrator"
            : line.speakerName || line.speakerId;
        this.el.speakerName.classList.toggle("is-narrator", isNarrator);

        const exprLabel = formatExpressionLabel(line.expression);
        this.el.speakerMood.textContent = exprLabel;
        this.el.speakerMood.hidden = !exprLabel;

        // Render choices supplied strictly by C++.
        const choices = Array.isArray(view.choices) ? view.choices : [];
        this.el.choicesList.innerHTML = "";
        this.el.choicesList.hidden = choices.length === 0;

        choices.forEach((choice, index) => {
            const btn = document.createElement("button");
            btn.type = "button";
            btn.className = "choice-btn";
            btn.dataset.choiceId = choice.id;
            btn.dataset.choiceIndex = String(index);
            if (index === selectedChoiceIndex) {
                btn.classList.add("is-selected");
                btn.setAttribute("aria-current", "true");
            }

            const marker = document.createElement("span");
            marker.className = "choice-marker";
            marker.textContent = index === selectedChoiceIndex ? "▸" : "·";
            btn.appendChild(marker);

            const textSpan = document.createElement("span");
            textSpan.className = "choice-text";
            textSpan.textContent = choice.text;
            btn.appendChild(textSpan);

            if (choice.unlockedByClue) {
                const badge = document.createElement("span");
                badge.className = "choice-badge";
                badge.textContent = "Evidence";
                btn.appendChild(badge);
            }

            btn.addEventListener("mouseenter", () => {
                if (this.handlers.onChoiceHover) {
                    this.handlers.onChoiceHover(index);
                }
            });
            btn.addEventListener("click", (ev) => {
                ev.stopPropagation();
                this.handlers.onChoose(choice.id);
            });

            this.el.choicesList.appendChild(btn);
        });
    }

    updateChoiceHighlight(selectedIndex, shouldFocus = false) {
        const buttons = this.el.choicesList.querySelectorAll(".choice-btn");
        buttons.forEach((btn, idx) => {
            const active = idx === selectedIndex;
            btn.classList.toggle("is-selected", active);
            if (active) {
                btn.setAttribute("aria-current", "true");
            } else {
                btn.removeAttribute("aria-current");
            }
            const marker = btn.querySelector(".choice-marker");
            if (marker) {
                marker.textContent = active ? "▸" : "·";
            }
            if (active && shouldFocus) {
                btn.focus({ preventScroll: true });
            }
        });
    }

    renderInvestigationPanel(view) {
        const loc = view.currentLocation;
        this.el.roomTitle.textContent = loc ? loc.name : "Investigation";
        this.el.roomDescription.textContent = loc && loc.description ? loc.description : "";

        // C++ strictly determines whether the player may enter Final Accusation.
        if (this.el.btnOpenAccusation) {
            this.el.btnOpenAccusation.hidden = !Boolean(view.accusationAvailable);
        }

        // 1. Characters present at current location.
        const people = Array.isArray(view.charactersPresent) ? view.charactersPresent : [];
        this.el.peopleList.innerHTML = "";
        if (people.length === 0) {
            this.el.peopleList.appendChild(this.makeEmptyItem("No one is here."));
        } else {
            for (const person of people) {
                const btn = document.createElement("button");
                btn.type = "button";
                btn.className = "action-card";
                btn.innerHTML = "";

                const title = document.createElement("span");
                title.className = "action-card-title";
                title.textContent = `Interrogate ${person.name}`;

                const meta = document.createElement("span");
                meta.className = "action-card-meta";
                meta.textContent = person.interrogated
                    ? `${person.role} · Spoken with`
                    : person.role;

                btn.appendChild(title);
                btn.appendChild(meta);
                btn.addEventListener("click", () => this.handlers.onInterrogate(person.id));
                this.el.peopleList.appendChild(btn);
            }
        }

        // 2. Evidence hotspots at current location.
        const hotspots = Array.isArray(view.hotspots) ? view.hotspots : [];
        this.el.hotspotsList.innerHTML = "";
        if (hotspots.length === 0) {
            this.el.hotspotsList.appendChild(this.makeEmptyItem("No inspectable items here."));
        } else {
            for (const spot of hotspots) {
                const btn = document.createElement("button");
                btn.type = "button";
                btn.className = "action-card";
                btn.disabled = Boolean(spot.discovered);
                btn.classList.toggle("is-collected", Boolean(spot.discovered));

                const title = document.createElement("span");
                title.className = "action-card-title";
                title.textContent = spot.discovered ? spot.name : `Inspect: ${spot.name}`;

                const meta = document.createElement("span");
                meta.className = "action-card-meta";
                meta.textContent = spot.discovered ? "Logged in Evidence" : "Unexamined";

                btn.appendChild(title);
                btn.appendChild(meta);
                if (!spot.discovered) {
                    btn.addEventListener("click", () => this.handlers.onInspectEvidence(spot.id));
                }
                this.el.hotspotsList.appendChild(btn);
            }
        }

        // 3. Station locations (locked locations are never clickable destinations).
        const locations = Array.isArray(view.locations) ? view.locations : [];
        this.el.locationsList.innerHTML = "";
        if (locations.length === 0) {
            this.el.locationsList.appendChild(this.makeEmptyItem("No locations available."));
        } else {
            for (const dest of locations) {
                const btn = document.createElement("button");
                btn.type = "button";
                btn.className = "action-card";
                const canTravel = Boolean(dest.unlocked) && !dest.current;
                btn.disabled = !canTravel;
                btn.classList.toggle("is-current", Boolean(dest.current));
                btn.classList.toggle("is-locked", !dest.unlocked);

                const title = document.createElement("span");
                title.className = "action-card-title";
                title.textContent = dest.name;

                const meta = document.createElement("span");
                meta.className = "action-card-meta";
                if (dest.current) {
                    meta.textContent = "Current Location";
                } else if (!dest.unlocked) {
                    meta.textContent = "Locked";
                } else if (dest.visited) {
                    meta.textContent = "Return · Visited";
                } else {
                    meta.textContent = "Travel";
                }

                btn.appendChild(title);
                btn.appendChild(meta);
                if (canTravel) {
                    btn.addEventListener("click", () => this.handlers.onTravel(dest.id));
                }
                this.el.locationsList.appendChild(btn);
            }
        }
    }

    renderEvidenceDrawer(view) {
        const items = Array.isArray(view.evidence) ? view.evidence : [];
        const locationsById = new Map();
        if (Array.isArray(view.locations)) {
            for (const loc of view.locations) {
                locationsById.set(loc.id, loc.name);
            }
        }

        this.el.evidenceList.innerHTML = "";
        if (items.length === 0) {
            const empty = document.createElement("p");
            empty.className = "drawer-empty";
            empty.textContent =
                "No evidence collected yet. Explore the station and inspect leads.";
            this.el.evidenceList.appendChild(empty);
            return;
        }

        for (const clue of items) {
            const card = document.createElement("article");
            card.className = "evidence-item";

            const heading = document.createElement("h3");
            heading.className = "evidence-item-title";
            heading.textContent = clue.name;

            const origin = document.createElement("div");
            origin.className = "evidence-item-origin";
            const originName = locationsById.get(clue.locationId) || clue.locationId || "Field Note";
            origin.textContent = `Source: ${originName}`;

            const desc = document.createElement("p");
            desc.className = "evidence-item-desc";
            desc.textContent = clue.description;

            card.appendChild(heading);
            card.appendChild(origin);
            card.appendChild(desc);
            this.el.evidenceList.appendChild(card);
        }
    }

    renderAccusationPanel(view) {
        if (!this.el.accusationSuspectsList) {
            return;
        }
        const suspects = Array.isArray(view.availableSuspects) ? view.availableSuspects : [];
        if (!suspects.some((s) => s.id === this.selectedSuspectId)) {
            this.selectedSuspectId = "";
        }

        this.el.accusationSuspectsList.innerHTML = "";
        for (const suspect of suspects) {
            const btn = document.createElement("button");
            btn.type = "button";
            btn.className = "suspect-card";
            btn.setAttribute("role", "radio");
            const isSelected = suspect.id === this.selectedSuspectId;
            btn.classList.toggle("is-selected", isSelected);
            btn.setAttribute("aria-checked", isSelected ? "true" : "false");

            const thumb = document.createElement("img");
            thumb.className = "suspect-thumb";
            thumb.decoding = "async";
            thumb.loading = "lazy";
            const thumbUrl = resolvePortraitUrl(suspect.id, "normal") || FALLBACK_PORTRAIT;
            this.attachResilientImage(thumb, FALLBACK_PORTRAIT);
            this.assignImageSrc(thumb, thumbUrl);
            thumb.alt = suspect.name;

            const info = document.createElement("div");
            info.className = "suspect-card-info";

            const nameEl = document.createElement("span");
            nameEl.className = "suspect-card-name";
            nameEl.textContent = suspect.name;

            const roleEl = document.createElement("span");
            roleEl.className = "suspect-card-role";
            roleEl.textContent = suspect.role || "Suspect";

            info.appendChild(nameEl);
            info.appendChild(roleEl);
            btn.appendChild(thumb);
            btn.appendChild(info);

            btn.addEventListener("click", () => {
                this.selectedSuspectId = suspect.id;
                this.renderAccusationPanel(view);
            });

            this.el.accusationSuspectsList.appendChild(btn);
        }

        const chosen = suspects.find((s) => s.id === this.selectedSuspectId) || null;
        if (this.el.accusationSelectionHint) {
            this.el.accusationSelectionHint.textContent = chosen
                ? `Selected suspect: ${chosen.name} (${chosen.role})`
                : "Select a suspect to accuse.";
        }
        if (this.el.btnConfirmAccusation) {
            this.el.btnConfirmAccusation.disabled = !chosen;
            this.el.btnConfirmAccusation.textContent = chosen
                ? `Accuse ${chosen.name}`
                : "Confirm Accusation";
        }
    }

    getSelectedSuspectId() {
        return this.selectedSuspectId;
    }

    renderEndingPanel(view) {
        const ending = view.ending || { id: "", title: "Case Closed", description: "" };
        const accusation = view.accusation || null;
        const result = view.finalResult || null;
        const suspects = Array.isArray(view.availableSuspects) ? view.availableSuspects : [];

        if (this.el.endingEyebrow) {
            this.el.endingEyebrow.textContent = `CASE CLOSED · ${String(ending.id || "").replace(/_/g, " ").toUpperCase()}`;
        }
        if (this.el.endingTitle) {
            this.el.endingTitle.textContent = ending.title || "Case Closed";
        }
        if (this.el.endingDescription) {
            this.el.endingDescription.textContent = ending.description || "";
        }

        const accusedId = accusation ? accusation.accusedSuspectId : "";
        const accusedObj = suspects.find((s) => s.id === accusedId);
        if (this.el.endingAccused) {
            this.el.endingAccused.textContent = accusedObj ? accusedObj.name : accusedId || "—";
        }
        if (this.el.endingVerdict) {
            const correct = Boolean(accusation && accusation.correct);
            const eligible = Boolean(result ? result.speedrunEligible : view.speedrunEligible);
            const hasPositiveTime = Number(result ? result.completionDurationMs : view.completionDurationMs) > 0;
            if (correct && result && !eligible && hasPositiveTime) {
                this.el.endingVerdict.textContent = "Right Suspect · Insufficient Proof";
                this.el.endingVerdict.classList.remove("is-positive");
                this.el.endingVerdict.classList.add("is-negative");
            } else {
                this.el.endingVerdict.textContent = correct
                    ? "Correct Accusation"
                    : "Incorrect Accusation";
                this.el.endingVerdict.classList.toggle("is-positive", correct);
                this.el.endingVerdict.classList.toggle("is-negative", !correct);
            }
        }

        if (this.el.endingScore) {
            const score = result ? result.finalScore : view.finalScore;
            this.el.endingScore.textContent = score !== null && score !== undefined ? String(score) : "—";
        }
        if (this.el.endingFormulaVersion) {
            this.el.endingFormulaVersion.textContent = result
                ? `Score Formula v${result.scoreFormulaVersion}`
                : "Calculating...";
        }

        const durationMs = result ? result.completionDurationMs : view.completionDurationMs;
        if (this.el.endingDuration) {
            this.el.endingDuration.textContent =
                durationMs !== null && durationMs !== undefined
                    ? formatDurationMs(durationMs)
                    : "—";
        }
        if (this.el.endingSpeedrun) {
            const eligible = Boolean(result ? result.speedrunEligible : view.speedrunEligible);
            this.el.endingSpeedrun.textContent = eligible
                ? "Speedrun: Eligible"
                : "Speedrun: Not Eligible";
            this.el.endingSpeedrun.classList.toggle("is-positive", eligible);
            this.el.endingSpeedrun.classList.toggle("is-negative", !eligible);
        }

        const cluesCount = result
            ? result.discoveredCluesCount
            : Array.isArray(view.evidence)
                ? view.evidence.length
                : 0;
        const locationsCount = result
            ? result.visitedLocationsCount
            : Array.isArray(view.visitedLocations)
                ? view.visitedLocations.length
                : 0;
        if (this.el.endingEvidenceCount) {
            this.el.endingEvidenceCount.textContent = `${cluesCount} Clue${cluesCount === 1 ? "" : "s"}`;
        }
        if (this.el.endingLocationsCount) {
            this.el.endingLocationsCount.textContent = `${locationsCount} Location${locationsCount === 1 ? "" : "s"} Visited`;
        }

        // Populate cinematic scrolling ending crawl content (shown only on correct culprit).
        const culpritCorrect = Boolean(accusation && accusation.correct);
        if (this.el.btnEndingCredits) {
            this.el.btnEndingCredits.hidden = !culpritCorrect;
        }
        if (this.el.endingCrawlEyebrow) {
            this.el.endingCrawlEyebrow.textContent = `CASE CLOSED · ${String(ending.id || "").replace(/_/g, " ").toUpperCase()}`;
        }
        if (this.el.endingCrawlTitle) {
            this.el.endingCrawlTitle.textContent = ending.title || "Case Closed";
        }
        if (this.el.endingCrawlStory) {
            this.el.endingCrawlStory.innerHTML = "";
            const rawText = String(ending.description || "").trim();
            // Split long ending prose into readable cinematic paragraphs (2 sentences each).
            const sentences = rawText.match(/[^.!?]+[.!?]+(?:\s|$)|[^.!?]+$/g) || [rawText];
            for (let i = 0; i < sentences.length; i += 2) {
                const chunk = sentences
                    .slice(i, i + 2)
                    .map((s) => s.trim())
                    .filter(Boolean)
                    .join(" ");
                if (!chunk) {
                    continue;
                }
                const p = document.createElement("p");
                p.textContent = chunk;
                this.el.endingCrawlStory.appendChild(p);
            }
        }
    }

    showEndingCrawl(durationSec = 28) {
        if (this.el.endingCard) {
            this.el.endingCard.hidden = true;
            this.el.endingCard.classList.remove("is-revealed");
        }
        if (this.el.endingCrawlStage) {
            this.el.endingCrawlStage.hidden = false;
        }
        if (this.el.endingCrawlTrack) {
            const track = this.el.endingCrawlTrack;
            track.classList.remove("is-rolling");
            track.style.setProperty("--credits-duration", `${durationSec}s`);
            // Force reflow so CSS keyframe restarts cleanly on replay.
            void track.offsetWidth;
            track.classList.add("is-rolling");
        }
    }

    showEndingDetailsCard(animateReveal = false) {
        if (this.el.endingCrawlTrack) {
            this.el.endingCrawlTrack.classList.remove("is-rolling");
        }
        if (this.el.endingCrawlStage) {
            this.el.endingCrawlStage.hidden = true;
        }
        if (this.el.endingCard) {
            this.el.endingCard.hidden = false;
            this.el.endingCard.classList.toggle("is-revealed", Boolean(animateReveal));
        }
        if (this.el.endingPanel) {
            this.el.endingPanel.scrollTop = 0;
        }
    }

    makeEmptyItem(text) {
        const p = document.createElement("p");
        p.className = "action-empty";
        p.textContent = text;
        return p;
    }
}
