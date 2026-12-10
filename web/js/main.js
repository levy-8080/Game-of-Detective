// DEAD AIR — Browser application coordinator (Milestone M7 — 100% Local).
//
// Wires together the Embind C++17 engine adapter, pure DOM renderer, ~4-word
// dialogue revealer, Web Audio synthesizer, 2-second scene transitions,
// keyboard/mouse controls, IndexedDB autosave + 3 manual save slots, Continue,
// local leaderboard, and persisted UI settings. Zero remote network requests.

import { prefetchGameAssets } from "./assets.js";
import { AudioController } from "./audio.js";
import { InputController } from "./controls.js";
import { DialogueController } from "./dialogue.js";
import { DeadAirEngineAdapter } from "./engine.js";
import { LocalLeaderboardController } from "./leaderboard.js";
import {
    AUTOSAVE_SLOT_ID,
    LocalStorageManager,
    buildSaveRecord,
    manualSlotId,
} from "./local-storage.js";
import { GameRenderer } from "./renderer.js";
import { SavesUIController } from "./saves-ui.js";
import { SettingsManager } from "./settings.js";
import {
    TransitionController,
    getViewBackgroundId,
    shouldTriggerSceneTransition,
} from "./transitions.js";

function collectElements() {
    return {
        menuScreen: document.getElementById("screen-menu"),
        gameScreen: document.getElementById("screen-game"),
        menuBgImg: document.getElementById("menu-bg-img"),
        menuStatus: document.getElementById("menu-status"),
        btnNewGame: document.getElementById("btn-new-game"),
        btnContinue: document.getElementById("btn-continue"),
        btnContinueNote: document.getElementById("btn-continue-note"),
        btnMenuLoad: document.getElementById("btn-menu-load"),
        btnMenuLeaderboard: document.getElementById("btn-menu-leaderboard"),
        btnMenuSettings: document.getElementById("btn-menu-settings"),
        btnMenuAbout: document.getElementById("btn-menu-about"),

        hudLocation: document.getElementById("hud-location"),
        hudPhaseTag: document.getElementById("hud-phase-tag"),
        hudEvidenceCount: document.getElementById("hud-evidence-count"),
        hudGearWrap: document.getElementById("hud-gear-wrap"),
        btnHudMenuToggle: document.getElementById("btn-hud-menu-toggle"),
        hudGearBadge: document.getElementById("hud-gear-badge"),
        hudMenuDropdown: document.getElementById("hud-menu-dropdown"),
        btnHudEvidence: document.getElementById("btn-hud-evidence"),
        btnHudSaves: document.getElementById("btn-hud-saves"),
        btnHudMute: document.getElementById("btn-hud-mute"),
        btnHudSettings: document.getElementById("btn-hud-settings"),
        btnHudMenu: document.getElementById("btn-hud-menu"),

        sceneBgImg: document.getElementById("scene-bg-img"),
        portraitWrap: document.getElementById("portrait-wrap"),
        portraitImg: document.getElementById("portrait-img"),
        portraitName: document.getElementById("portrait-name"),
        portraitExpression: document.getElementById("portrait-expression"),
        noticeBanner: document.getElementById("notice-banner"),

        dialoguePanel: document.getElementById("dialogue-panel"),
        dialogueBody: document.getElementById("dialogue-body"),
        speakerName: document.getElementById("speaker-name"),
        speakerMood: document.getElementById("speaker-mood"),
        dialogueText: document.getElementById("dialogue-text"),
        choicesList: document.getElementById("choices-list"),
        advanceHint: document.getElementById("advance-hint"),
        btnDialogueMute: document.getElementById("btn-dialogue-mute"),

        investigationPanel: document.getElementById("investigation-panel"),
        roomTitle: document.getElementById("room-title"),
        roomDescription: document.getElementById("room-description"),
        btnOpenAccusation: document.getElementById("btn-open-accusation"),
        peopleList: document.getElementById("people-list"),
        hotspotsList: document.getElementById("hotspots-list"),
        locationsList: document.getElementById("locations-list"),

        accusationPanel: document.getElementById("accusation-panel"),
        accusationSuspectsList: document.getElementById("accusation-suspects-list"),
        accusationSelectionHint: document.getElementById("accusation-selection-hint"),
        btnAccusationEvidence: document.getElementById("btn-accusation-evidence"),
        btnConfirmAccusation: document.getElementById("btn-confirm-accusation"),

        endingPanel: document.getElementById("ending-panel"),
        endingCrawlStage: document.getElementById("ending-crawl-stage"),
        endingCrawlTrack: document.getElementById("ending-crawl-track"),
        endingCrawlEyebrow: document.getElementById("ending-crawl-eyebrow"),
        endingCrawlTitle: document.getElementById("ending-crawl-title"),
        endingCrawlStory: document.getElementById("ending-crawl-story"),
        btnSkipCredits: document.getElementById("btn-skip-credits"),
        endingCard: document.getElementById("ending-card"),
        endingEyebrow: document.getElementById("ending-eyebrow"),
        endingTitle: document.getElementById("ending-title"),
        endingDescription: document.getElementById("ending-description"),
        endingAccused: document.getElementById("ending-accused"),
        endingVerdict: document.getElementById("ending-verdict"),
        endingScore: document.getElementById("ending-score"),
        endingFormulaVersion: document.getElementById("ending-formula-version"),
        endingDuration: document.getElementById("ending-duration"),
        endingSpeedrun: document.getElementById("ending-speedrun"),
        endingEvidenceCount: document.getElementById("ending-evidence-count"),
        endingLocationsCount: document.getElementById("ending-locations-count"),
        endingSubmitSection: document.getElementById("ending-submit-section"),
        endingSubmitForm: document.getElementById("ending-submit-form"),
        endingSubmitHint: document.getElementById("ending-submit-hint"),
        inputPlayerName: document.getElementById("input-player-name"),
        btnSubmitRun: document.getElementById("btn-submit-run"),
        endingSubmitStatus: document.getElementById("ending-submit-status"),
        btnEndingReplay: document.getElementById("btn-ending-replay"),
        btnEndingCredits: document.getElementById("btn-ending-credits"),
        btnEndingLeaderboard: document.getElementById("btn-ending-leaderboard"),
        btnEndingEvidence: document.getElementById("btn-ending-evidence"),
        btnEndingMenu: document.getElementById("btn-ending-menu"),

        savesModal: document.getElementById("saves-modal"),
        savesModalTitle: document.getElementById("saves-modal-title"),
        savesStatus: document.getElementById("saves-status"),
        autosaveSummary: document.getElementById("autosave-summary"),
        manualSlotsList: document.getElementById("manual-slots-list"),
        btnCloseSaves: document.getElementById("btn-close-saves"),

        leaderboardModal: document.getElementById("leaderboard-modal"),
        tabBestDetective: document.getElementById("tab-best-detective"),
        tabFastestSpeedrun: document.getElementById("tab-fastest-speedrun"),
        leaderboardSubtitle: document.getElementById("leaderboard-subtitle"),
        leaderboardContent: document.getElementById("leaderboard-content"),
        btnLeaderboardExport: document.getElementById("btn-leaderboard-export"),
        btnLeaderboardImport: document.getElementById("btn-leaderboard-import"),
        inputLeaderboardImport: document.getElementById("input-leaderboard-import"),
        leaderboardBackupStatus: document.getElementById("leaderboard-backup-status"),
        btnCloseLeaderboard: document.getElementById("btn-close-leaderboard"),

        evidenceDrawer: document.getElementById("evidence-drawer"),
        evidenceList: document.getElementById("evidence-list"),
        btnCloseEvidence: document.getElementById("btn-close-evidence"),

        settingsModal: document.getElementById("settings-modal"),
        settingSoundEnabled: document.getElementById("setting-sound-enabled"),
        settingMasterVolume: document.getElementById("setting-master-volume"),
        settingMasterValue: document.getElementById("setting-master-value"),
        settingVolume: document.getElementById("setting-volume"),
        settingVolumeValue: document.getElementById("setting-volume-value"),
        settingAmbientVolume: document.getElementById("setting-ambient-volume"),
        settingAmbientValue: document.getElementById("setting-ambient-value"),
        settingSpeed: document.getElementById("setting-speed"),
        settingSpeedValue: document.getElementById("setting-speed-value"),
        settingReducedMotion: document.getElementById("setting-reduced-motion"),
        btnCloseSettings: document.getElementById("btn-close-settings"),

        aboutModal: document.getElementById("about-modal"),
        btnCloseAbout: document.getElementById("btn-close-about"),

        transitionCurtain: document.getElementById("transition-curtain"),
    };
}

class DeadAirApp {
    constructor() {
        this.el = collectElements();
        this.storage = new LocalStorageManager();
        this.settings = new SettingsManager();
        this.settings.applyDocumentPreferences();

        this.audio = new AudioController(this.settings);
        this.engine = new DeadAirEngineAdapter({ wasmBaseDir: "./engine/" });
        this.leaderboard = new LocalLeaderboardController({
            storage: this.storage,
            elements: this.el,
        });
        this.savesUI = new SavesUIController({
            storage: this.storage,
            elements: this.el,
            handlers: {
                canSaveCurrentGame: () =>
                    this.currentScreen === "game" &&
                    Boolean(this.currentView && this.currentView.started && this.engine.isReady()),
                onSaveManualSlot: (slotNum) => this.handleSaveManualSlot(slotNum),
                onLoadManualSlot: (slotNum) => this.handleLoadManualSlot(slotNum),
                onLoadAutosave: () => this.handleContinueFromAutosave(),
            },
        });
        this.transitions = new TransitionController({
            curtainEl: this.el.transitionCurtain,
            settings: this.settings,
            onTransitionStart: () => {
                this.audio.playTransitionCue();
            },
        });

        this.currentScreen = "menu";
        this.currentView = null;
        this.commandBusy = false;
        this.accumulatedRunMs = 0;
        this.segmentStartPerfMs = 0;
        this.playedEndingCue = false;
        this.endingCrawlActive = false;
        this.endingCrawlShownForRun = false;
        this.endingCrawlTimer = null;
        this.pendingUnsavedLeaveAction = "";

        this.renderer = new GameRenderer(this.el, {
            onChoose: (choiceId) => this.handleChoose(choiceId),
            onChoiceHover: (idx) => {
                if (this.currentView && Array.isArray(this.currentView.choices)) {
                    this.controls.setChoiceIndex(idx, this.currentView.choices.length, false);
                }
            },
            onInterrogate: (characterId) => this.handleInterrogate(characterId),
            onInspectEvidence: (evidenceId) => this.handleInspectEvidence(evidenceId),
            onTravel: (locationId) => this.handleTravel(locationId),
        });

        this.dialogue = new DialogueController({
            settings: this.settings,
            audio: this.audio,
            onTextUpdate: (text) => {
                this.renderer.setDialogueText(text);
                this.renderer.setDialogueCompleteState(false, this.currentView);
            },
            onComplete: () => {
                this.renderer.setDialogueCompleteState(true, this.currentView);
            },
        });

        this.controls = new InputController({
            getState: () => ({
                screen: this.currentScreen,
                view: this.currentView,
                modalOpen: this.isAnyOverlayOpen(),
                locked: this.isInputLocked(),
                isRevealing: this.dialogue.isRevealing(),
            }),
            onChoiceIndexChange: (index, shouldFocus) => {
                this.renderer.updateChoiceHighlight(index, shouldFocus);
            },
            onSkipReveal: () => {
                this.dialogue.skipToEnd();
            },
            onChoose: (choiceId) => this.handleChoose(choiceId),
            onAdvance: () => this.handleAdvance(),
            onEscape: () => this.closeTopOverlay(),
            onUserGesture: () => {
                this.audio.unlock();
            },
        });

        this.bindUIEvents();
        this.controls.attach();
        this.settings.subscribe((prefs) => {
            this.renderer.updateAudioButtons(prefs);
            this.renderer.syncSettingsModal(prefs);
            this.audio.syncVolume();
        });

        const initialPrefs = this.settings.getAll();
        this.renderer.updateAudioButtons(initialPrefs);
        this.renderer.syncSettingsModal(initialPrefs);
        this.renderer.showScreen("menu");
        this.audio.setAmbience("menu");

        this.initWasmEngine();
        this.initLocalStorage();

        window.addEventListener("beforeunload", () => {
            this.clearEndingCreditsTimer();
            this.dialogue.reset();
            this.audio.dispose();
            this.engine.dispose();
            this.storage.close();
        });
    }

    async initWasmEngine() {
        this.renderer.setMenuStatus("Initializing C++17 WebAssembly engine...", false);
        try {
            const mod = await this.engine.loadModule();
            if (typeof mod.createProductionEngine !== "function") {
                throw new Error("Compiled WASM module does not export createProductionEngine().");
            }
            if (this.currentScreen === "menu" && !this.commandBusy) {
                this.renderer.setMenuStatus("Engine ready · C++17 / WebAssembly", false);
            }
            // Quietly warm scene & portrait images in the background once menu + WASM are ready.
            prefetchGameAssets();
        } catch (err) {
            console.error("[DEAD AIR] WebAssembly initialization failed:", err);
            if (this.currentScreen === "menu") {
                this.renderer.setMenuStatus(
                    `WebAssembly engine failed to load: ${err && err.message ? err.message : err}`,
                    true
                );
            }
        }
    }

    async initLocalStorage() {
        await this.storage.open();
        await this.settings.attachIndexedDb(this.storage);
        await this.refreshContinueButton();
    }

    async refreshContinueButton() {
        const res = await this.storage.getAutosave();
        if (!res.ok) {
            this.renderer.setContinueAvailable(null);
            if (!this.storage.isAvailable()) {
                this.renderer.setMenuStatus(
                    this.storage.getUnavailableReason() ||
                    "Local browser storage is unavailable; saves will not persist.",
                    true
                );
            }
            return;
        }
        this.renderer.setContinueAvailable(res.record);
    }

    getCurrentElapsedMs() {
        const segment =
            this.segmentStartPerfMs > 0
                ? Math.max(0, Math.round(performance.now() - this.segmentStartPerfMs))
                : 0;
        return this.accumulatedRunMs + segment;
    }

    isInputLocked() {
        return this.commandBusy || this.transitions.isTransitioning();
    }

    isHudMenuOpen() {
        return Boolean(this.el.hudMenuDropdown && !this.el.hudMenuDropdown.hidden);
    }

    openHudMenu() {
        if (!this.el.hudMenuDropdown || !this.el.btnHudMenuToggle) {
            return;
        }
        this.el.hudMenuDropdown.hidden = false;
        this.el.btnHudMenuToggle.setAttribute("aria-expanded", "true");
    }

    closeHudMenu() {
        if (!this.el.hudMenuDropdown || !this.el.btnHudMenuToggle) {
            return;
        }
        this.el.hudMenuDropdown.hidden = true;
        this.el.btnHudMenuToggle.setAttribute("aria-expanded", "false");
    }

    toggleHudMenu() {
        if (this.isHudMenuOpen()) {
            this.closeHudMenu();
        } else {
            this.openHudMenu();
        }
    }

    isAnyOverlayOpen() {
        return (
            this.isHudMenuOpen() ||
            !this.el.settingsModal.hidden ||
            !this.el.evidenceDrawer.hidden ||
            !this.el.aboutModal.hidden ||
            (this.el.savesModal && !this.el.savesModal.hidden) ||
            (this.el.leaderboardModal && !this.el.leaderboardModal.hidden)
        );
    }

    closeTopOverlay() {
        if (this.isHudMenuOpen()) {
            this.closeHudMenu();
            return true;
        }
        if (this.el.savesModal && !this.el.savesModal.hidden) {
            this.savesUI.close();
            return true;
        }
        if (this.el.leaderboardModal && !this.el.leaderboardModal.hidden) {
            this.leaderboard.close();
            return true;
        }
        if (!this.el.settingsModal.hidden) {
            this.el.settingsModal.hidden = true;
            return true;
        }
        if (!this.el.aboutModal.hidden) {
            this.el.aboutModal.hidden = true;
            return true;
        }
        if (!this.el.evidenceDrawer.hidden) {
            this.el.evidenceDrawer.hidden = true;
            return true;
        }
        if (this.endingCrawlActive) {
            this.finishEndingCreditsSequence();
            return true;
        }
        return false;
    }

    bindUIEvents() {
        this.el.btnNewGame.addEventListener("click", () => this.startNewInvestigation());
        if (this.el.btnContinue) {
            this.el.btnContinue.addEventListener("click", () => this.handleContinueFromAutosave());
        }
        if (this.el.btnMenuLoad) {
            this.el.btnMenuLoad.addEventListener("click", () => {
                this.audio.unlock();
                this.savesUI.open("load");
            });
        }
        if (this.el.btnMenuLeaderboard) {
            this.el.btnMenuLeaderboard.addEventListener("click", () => {
                this.audio.unlock();
                this.leaderboard.open();
            });
        }
        this.el.btnMenuSettings.addEventListener("click", () => {
            this.audio.unlock();
            this.el.settingsModal.hidden = false;
        });
        this.el.btnMenuAbout.addEventListener("click", () => {
            this.audio.unlock();
            this.el.aboutModal.hidden = false;
        });

        if (this.el.btnHudMenuToggle) {
            this.el.btnHudMenuToggle.addEventListener("click", (ev) => {
                ev.stopPropagation();
                this.audio.unlock();
                this.toggleHudMenu();
            });
        }
        document.addEventListener("click", (ev) => {
            if (!this.isHudMenuOpen()) {
                return;
            }
            if (this.el.hudGearWrap && this.el.hudGearWrap.contains(ev.target)) {
                return;
            }
            this.closeHudMenu();
        });

        this.el.btnHudEvidence.addEventListener("click", () => {
            this.audio.unlock();
            this.closeHudMenu();
            this.el.evidenceDrawer.hidden = !this.el.evidenceDrawer.hidden;
        });
        this.el.btnCloseEvidence.addEventListener("click", () => {
            this.el.evidenceDrawer.hidden = true;
        });
        if (this.el.btnHudSaves) {
            this.el.btnHudSaves.addEventListener("click", () => {
                this.audio.unlock();
                this.closeHudMenu();
                this.savesUI.open("manage");
            });
        }

        const toggleMute = () => {
            this.audio.unlock();
            const current = this.settings.getAll();
            this.settings.update({ soundEnabled: !current.soundEnabled });
        };
        this.el.btnHudMute.addEventListener("click", toggleMute);
        this.el.btnDialogueMute.addEventListener("click", (ev) => {
            ev.stopPropagation();
            toggleMute();
        });

        this.el.btnHudSettings.addEventListener("click", () => {
            this.audio.unlock();
            this.closeHudMenu();
            this.el.settingsModal.hidden = false;
        });
        this.el.btnCloseSettings.addEventListener("click", () => {
            this.el.settingsModal.hidden = true;
        });

        this.el.btnCloseAbout.addEventListener("click", () => {
            this.el.aboutModal.hidden = true;
        });

        this.el.btnHudMenu.addEventListener("click", () => {
            this.closeHudMenu();
            this.confirmOrReturnToMenu();
        });

        if (this.el.btnSkipCredits) {
            this.el.btnSkipCredits.addEventListener("click", () => {
                this.finishEndingCreditsSequence();
            });
        }
        if (this.el.endingCrawlTrack) {
            this.el.endingCrawlTrack.addEventListener("animationend", () => {
                if (this.endingCrawlActive) {
                    this.finishEndingCreditsSequence();
                }
            });
        }
        if (this.el.btnEndingCredits) {
            this.el.btnEndingCredits.addEventListener("click", () => {
                this.audio.unlock();
                this.startEndingCreditsSequence();
            });
        }
        window.addEventListener("keydown", (ev) => {
            if (!this.endingCrawlActive || this.isAnyOverlayOpen()) {
                return;
            }
            if (ev.key === "Enter" || ev.key === " " || ev.code === "Space") {
                ev.preventDefault();
                this.finishEndingCreditsSequence();
            }
        });

        if (this.el.btnOpenAccusation) {
            this.el.btnOpenAccusation.addEventListener("click", () => this.handleOpenAccusation());
        }
        if (this.el.btnAccusationEvidence) {
            this.el.btnAccusationEvidence.addEventListener("click", () => {
                this.audio.unlock();
                this.el.evidenceDrawer.hidden = false;
            });
        }
        if (this.el.btnConfirmAccusation) {
            this.el.btnConfirmAccusation.addEventListener("click", () => {
                const suspectId = this.renderer.getSelectedSuspectId();
                if (suspectId) {
                    this.handleAccuse(suspectId);
                }
            });
        }
        if (this.el.btnEndingReplay) {
            this.el.btnEndingReplay.addEventListener("click", () =>
                this.confirmOrStartNewInvestigation()
            );
        }
        if (this.el.btnEndingLeaderboard) {
            this.el.btnEndingLeaderboard.addEventListener("click", () => {
                this.audio.unlock();
                this.leaderboard.open();
            });
        }
        if (this.el.btnEndingEvidence) {
            this.el.btnEndingEvidence.addEventListener("click", () => {
                this.audio.unlock();
                this.el.evidenceDrawer.hidden = false;
            });
        }
        if (this.el.btnEndingMenu) {
            this.el.btnEndingMenu.addEventListener("click", () => this.confirmOrReturnToMenu());
        }

        this.el.dialogueBody.addEventListener("click", () => {
            this.audio.unlock();
            if (this.isInputLocked() || this.isAnyOverlayOpen()) {
                return;
            }
            if (!this.currentView || this.currentView.phase !== "scene") {
                return;
            }
            if (this.dialogue.isRevealing()) {
                this.dialogue.skipToEnd();
                return;
            }
            if (this.currentView.canAdvance && this.currentView.choices.length === 0) {
                this.handleAdvance();
            }
        });

        this.el.settingSoundEnabled.addEventListener("change", (ev) => {
            this.audio.unlock();
            this.settings.update({ soundEnabled: Boolean(ev.target.checked) });
        });
        if (this.el.settingMasterVolume) {
            this.el.settingMasterVolume.addEventListener("input", (ev) => {
                this.audio.unlock();
                this.settings.update({ masterVolume: Number(ev.target.value) / 100 });
            });
        }
        this.el.settingVolume.addEventListener("input", (ev) => {
            this.audio.unlock();
            const pct = Number(ev.target.value);
            this.settings.update({ dialogueVolume: pct / 100 });
        });
        if (this.el.settingAmbientVolume) {
            this.el.settingAmbientVolume.addEventListener("input", (ev) => {
                this.audio.unlock();
                this.settings.update({ ambientVolume: Number(ev.target.value) / 100 });
            });
        }
        this.el.settingSpeed.addEventListener("input", (ev) => {
            this.settings.update({ revealIntervalMs: Number(ev.target.value) });
        });
        this.el.settingReducedMotion.addEventListener("change", (ev) => {
            this.settings.update({ reducedMotion: Boolean(ev.target.checked) });
        });

        for (const overlay of [
            this.el.settingsModal,
            this.el.aboutModal,
            this.el.evidenceDrawer,
            this.el.savesModal,
            this.el.leaderboardModal,
        ]) {
            if (!overlay) {
                continue;
            }
            overlay.addEventListener("click", (ev) => {
                if (ev.target !== overlay) {
                    return;
                }
                if (overlay === this.el.savesModal) {
                    this.savesUI.close();
                } else if (overlay === this.el.leaderboardModal) {
                    this.leaderboard.close();
                } else {
                    overlay.hidden = true;
                }
            });
        }
    }

    // Exports opaque C++ save state and queues a sequential IndexedDB autosave.
    // Never runs during dialogue chunk reveal timers — only after state-changing commands.
    triggerAutosave(view) {
        if (!view || !view.started || !this.engine.isReady()) {
            return;
        }
        const exported = this.engine.exportSave();
        if (!exported.ok || !exported.payload) {
            this.renderer.showNotice(
                `Autosave warning: ${exported.message || "C++ exportSave failed."}`,
                true
            );
            return;
        }
        const built = buildSaveRecord({
            slotId: AUTOSAVE_SLOT_ID,
            view,
            payload: exported.payload,
            elapsedMs: this.getCurrentElapsedMs(),
        });
        if (!built.ok || !built.record) {
            return;
        }

        this.storage.enqueueAutosave(built.record).then((saveRes) => {
            if (!saveRes.ok) {
                this.renderer.showNotice(
                    `Autosave failed: ${saveRes.message || "Local storage error."}`,
                    true
                );
            } else {
                this.renderer.setContinueAvailable(built.record);
            }
        });
    }

    async handleSaveManualSlot(slotNumber) {
        if (!this.currentView || !this.currentView.started || !this.engine.isReady()) {
            return { ok: false, message: "No active investigation to save." };
        }
        const exported = this.engine.exportSave();
        if (!exported.ok || !exported.payload) {
            return { ok: false, message: exported.message || "C++ save export failed." };
        }
        const slotId = manualSlotId(slotNumber);
        const built = buildSaveRecord({
            slotId,
            view: this.currentView,
            payload: exported.payload,
            elapsedMs: this.getCurrentElapsedMs(),
        });
        if (!built.ok || !built.record) {
            return { ok: false, message: built.message };
        }
        return this.storage.saveManualSlot(slotNumber, built.record);
    }

    shouldWarnUnsavedEnding() {
        return Boolean(
            this.currentScreen === "game" &&
            this.currentView &&
            this.currentView.phase === "ending" &&
            this.currentView.runFinalized &&
            !this.leaderboard.isCurrentRunSaved()
        );
    }

    confirmOrStartNewInvestigation() {
        if (this.shouldWarnUnsavedEnding() && this.pendingUnsavedLeaveAction !== "replay") {
            this.pendingUnsavedLeaveAction = "replay";
            this.renderer.showNotice(
                "Result not saved locally yet — save a nickname above, or click Play Again once more to start a new game.",
                false
            );
            return;
        }
        this.pendingUnsavedLeaveAction = "";
        this.startNewInvestigation();
    }

    confirmOrReturnToMenu() {
        if (this.shouldWarnUnsavedEnding() && this.pendingUnsavedLeaveAction !== "menu") {
            this.pendingUnsavedLeaveAction = "menu";
            this.renderer.showNotice(
                "Result not saved locally yet — save a nickname above, or click Main Menu once more to leave.",
                false
            );
            return;
        }
        this.pendingUnsavedLeaveAction = "";
        this.returnToMenu();
    }

    clearEndingCreditsTimer() {
        if (this.endingCrawlTimer !== null) {
            clearTimeout(this.endingCrawlTimer);
            this.endingCrawlTimer = null;
        }
    }

    startEndingCreditsSequence() {
        this.clearEndingCreditsTimer();
        this.endingCrawlActive = true;
        const reduced = Boolean(this.settings.getAll().reducedMotion);
        const durationSec = reduced ? 2.4 : 28;
        this.renderer.showEndingCrawl(durationSec);
        // Safety timer ensures details card always appears even if CSS animationend is skipped.
        this.endingCrawlTimer = setTimeout(() => {
            this.endingCrawlTimer = null;
            if (this.endingCrawlActive) {
                this.finishEndingCreditsSequence();
            }
        }, Math.round((durationSec + 0.4) * 1000));
    }

    finishEndingCreditsSequence() {
        this.clearEndingCreditsTimer();
        this.endingCrawlActive = false;
        this.renderer.showEndingDetailsCard(true);
    }

    updateAmbienceForView(view) {
        if (!view || !view.started) {
            this.audio.stopSadEndingMusic();
            this.audio.setAmbience("menu");
            return;
        }
        if (view.phase === "accusation") {
            this.audio.stopSadEndingMusic();
            this.audio.setAmbience("accusation");
            return;
        }
        if (view.phase === "ending") {
            const culpritCorrect = Boolean(view.accusation && view.accusation.correct);
            const solved = Boolean(view.finalResult && view.finalResult.speedrunEligible);
            if (culpritCorrect) {
                this.audio.setAmbience("ending_solved");
                this.audio.startSadEndingMusic();
                this.playedEndingCue = true;
            } else {
                this.audio.stopSadEndingMusic();
                this.audio.setAmbience("ending_failed");
                if (!this.playedEndingCue) {
                    this.playedEndingCue = true;
                    this.audio.playEndingCue(solved);
                }
            }
            return;
        }
        this.audio.stopSadEndingMusic();
        const bgId = getViewBackgroundId(view);
        this.audio.setAmbience(bgId || "bg_broadcasting_studio");
    }

    async restoreFromSaveRecord(record, sourceLabel) {
        if (!record || typeof record.payload !== "string" || !record.payload) {
            return {
                ok: false,
                message: `${sourceLabel} is missing or unreadable. You can start a New Investigation.`,
            };
        }

        if (this.commandBusy || this.transitions.isTransitioning()) {
            return { ok: false, message: "Please wait for the current action to finish." };
        }

        this.commandBusy = true;
        if (this.currentScreen === "menu") {
            this.renderer.setMenuLoading(true);
            this.renderer.setMenuStatus(`Restoring ${sourceLabel}...`, false);
        }

        const createdFreshEngine = !this.engine.isReady();
        try {
            await this.audio.unlock();
            if (createdFreshEngine) {
                await this.engine.initProductionEngine();
            }

            const imported = this.engine.importSave(record.payload);
            if (!imported.ok || !imported.view) {
                // Only dispose if we created a brand-new engine for menu Continue/Load;
                // if already in-game, C++ importSave kept the live GameState untouched!
                if (createdFreshEngine) {
                    this.engine.dispose();
                }
                const errMsg =
                    `Could not load ${sourceLabel}: ${imported.message || imported.code}. ` +
                    "You may start a New Investigation without losing access to the game.";
                if (this.currentScreen === "menu") {
                    this.renderer.setMenuStatus(errMsg, true);
                } else {
                    this.renderer.showNotice(errMsg, true);
                }
                return { ok: false, message: errMsg };
            }

            this.accumulatedRunMs = Math.max(0, Number(record.elapsedMs) || 0);
            this.segmentStartPerfMs = performance.now();
            this.playedEndingCue = Boolean(imported.view.phase === "ending");
            this.clearEndingCreditsTimer();
            this.endingCrawlActive = false;
            this.endingCrawlShownForRun = Boolean(imported.view.phase === "ending");
            this.pendingUnsavedLeaveAction = "";
            this.closeHudMenu();
            this.audio.stopSadEndingMusic();
            this.leaderboard.resetForNewRun();
            this.dialogue.reset();
            this.controls.resetChoiceIndex();
            this.renderer.setMenuStatus("", false);

            const restoredView = imported.view;
            if (this.currentScreen === "menu") {
                await this.transitions.enterFromMenu(restoredView, (nextView) => {
                    this.currentScreen = "game";
                    this.renderer.showScreen("game");
                    this.applyViewSnapshot(nextView);
                });
            } else {
                await this.transitions.runSceneTransition(restoredView, (nextView) => {
                    this.applyViewSnapshot(nextView);
                });
            }

            return { ok: true, message: "" };
        } catch (err) {
            console.error("[DEAD AIR] Failed to restore saved investigation:", err);
            if (createdFreshEngine) {
                this.engine.dispose();
            }
            const errMsg = `Unable to load ${sourceLabel}: ${err && err.message ? err.message : err}`;
            if (this.currentScreen === "menu") {
                this.renderer.setMenuStatus(errMsg, true);
            } else {
                this.renderer.showNotice(errMsg, true);
            }
            return { ok: false, message: errMsg };
        } finally {
            this.renderer.setMenuLoading(false);
            this.commandBusy = false;
            await this.refreshContinueButton();
        }
    }

    async handleContinueFromAutosave() {
        const res = await this.storage.getAutosave();
        if (!res.ok || !res.record) {
            const msg = res.ok
                ? "No local autosave exists yet."
                : res.message || "Unable to read local autosave.";
            this.renderer.setMenuStatus(msg, true);
            return { ok: false, message: msg };
        }
        return this.restoreFromSaveRecord(res.record, "Autosave");
    }

    async handleLoadManualSlot(slotNumber) {
        const res = await this.storage.getManualSlot(slotNumber);
        if (!res.ok || !res.record) {
            return {
                ok: false,
                message: res.ok
                    ? `Slot ${slotNumber} is empty.`
                    : res.message || `Unable to read Slot ${slotNumber}.`,
            };
        }
        return this.restoreFromSaveRecord(res.record, `Save Slot ${slotNumber}`);
    }

    async startNewInvestigation() {
        if (this.commandBusy || this.transitions.isTransitioning()) {
            return;
        }
        this.commandBusy = true;
        this.renderer.setMenuLoading(true);
        this.renderer.setMenuStatus("Loading WebAssembly engine...", false);

        try {
            await this.audio.unlock();
            await this.engine.initProductionEngine();

            const res = this.engine.newGame();
            if (!res.ok || !res.view) {
                throw new Error(res.message || `newGame() failed (${res.code}).`);
            }

            this.accumulatedRunMs = 0;
            this.segmentStartPerfMs = performance.now();
            this.playedEndingCue = false;
            this.clearEndingCreditsTimer();
            this.endingCrawlActive = false;
            this.endingCrawlShownForRun = false;
            this.pendingUnsavedLeaveAction = "";
            this.closeHudMenu();
            this.audio.stopSadEndingMusic();
            this.leaderboard.resetForNewRun();
            this.dialogue.reset();
            this.controls.resetChoiceIndex();
            this.renderer.setMenuStatus("", false);

            this.triggerAutosave(res.view);

            // Begin opening exterior rain ambience immediately as the game fades in.
            const openingBg = getViewBackgroundId(res.view);
            if (openingBg) {
                this.audio.setAmbience(openingBg);
            }

            await this.transitions.enterFromMenu(res.view, (nextView) => {
                this.currentScreen = "game";
                this.renderer.showScreen("game");
                this.applyViewSnapshot(nextView);
            });
        } catch (err) {
            console.error("[DEAD AIR] Failed to start new investigation:", err);
            this.renderer.setMenuStatus(
                `Unable to start investigation: ${err && err.message ? err.message : err}`,
                true
            );
        } finally {
            this.renderer.setMenuLoading(false);
            this.commandBusy = false;
            await this.refreshContinueButton();
        }
    }

    async returnToMenu() {
        if (this.transitions.isTransitioning()) {
            return;
        }
        this.closeHudMenu();
        this.closeTopOverlay();
        this.clearEndingCreditsTimer();
        this.endingCrawlActive = false;
        this.endingCrawlShownForRun = false;
        this.leaderboard.resetForNewRun();
        this.dialogue.reset();
        this.engine.dispose();
        this.currentView = null;
        this.currentScreen = "menu";
        this.playedEndingCue = false;
        this.pendingUnsavedLeaveAction = "";
        this.audio.stopSadEndingMusic();
        this.audio.setAmbience("menu");
        this.renderer.showNotice("");
        this.renderer.showScreen("menu");
        await this.refreshContinueButton();
    }

    applyViewSnapshot(view) {
        this.currentView = view;
        this.pendingUnsavedLeaveAction = "";
        this.closeHudMenu();
        this.controls.resetChoiceIndex();
        this.renderer.renderView(view, 0);
        this.updateAmbienceForView(view);

        if (view.phase === "scene" && view.line) {
            const startedReveal = this.dialogue.presentLine(
                view.scene ? view.scene.id : "",
                view.line
            );
            if (!startedReveal) {
                this.renderer.setDialogueCompleteState(!this.dialogue.isRevealing(), view);
            }
        } else {
            this.dialogue.reset();
        }

        if (view.phase === "ending") {
            const culpritCorrect = Boolean(view.accusation && view.accusation.correct);
            if (culpritCorrect && !this.endingCrawlShownForRun) {
                this.endingCrawlShownForRun = true;
                this.startEndingCreditsSequence();
            } else if (!this.endingCrawlActive) {
                this.renderer.showEndingDetailsCard(false);
            }
            if (view.runFinalized && view.finalResult) {
                this.leaderboard.prepareForEnding(view);
            }
        } else {
            this.clearEndingCreditsTimer();
            this.endingCrawlActive = false;
        }

        if (Array.isArray(view.newEvidence) && view.newEvidence.length > 0) {
            const newlyFound = view.evidence.find((e) => e.id === view.newEvidence[0]);
            const label = newlyFound ? newlyFound.name : view.newEvidence[0];
            this.audio.playEvidenceCue();
            this.renderer.showNotice(`Evidence logged: ${label}`, false);
        }
    }

    async runEngineAction(commandFn) {
        if (this.isInputLocked()) {
            return;
        }
        this.commandBusy = true;
        try {
            await this.audio.unlock();
            const prevView = this.currentView;
            const res = commandFn();

            if (!res.ok) {
                this.renderer.showNotice(res.message || `Command rejected (${res.code}).`, true);
                if (res.view) {
                    this.currentView = res.view;
                }
                return;
            }

            const nextView = res.view;
            // Autosave immediately after every successful state-changing C++ command.
            this.triggerAutosave(nextView);

            if (shouldTriggerSceneTransition(prevView, nextView)) {
                this.dialogue.reset();
                await this.transitions.runSceneTransition(nextView, (snapshot) => {
                    this.applyViewSnapshot(snapshot);
                });
            } else {
                this.applyViewSnapshot(nextView);
            }
        } catch (err) {
            console.error("[DEAD AIR] Engine action failed:", err);
            this.renderer.showNotice(
                `Engine error: ${err && err.message ? err.message : err}`,
                true
            );
        } finally {
            this.commandBusy = false;
        }
    }

    handleAdvance() {
        return this.runEngineAction(() => this.engine.advance());
    }

    handleChoose(choiceId) {
        return this.runEngineAction(() => this.engine.choose(choiceId));
    }

    handleTravel(locationId) {
        return this.runEngineAction(() => this.engine.travelTo(locationId));
    }

    handleInterrogate(characterId) {
        return this.runEngineAction(() => this.engine.interrogate(characterId));
    }

    handleInspectEvidence(evidenceId) {
        return this.runEngineAction(() => this.engine.inspectEvidence(evidenceId));
    }

    handleOpenAccusation() {
        return this.runEngineAction(() => this.engine.openAccusation());
    }

    handleAccuse(suspectId) {
        return this.runEngineAction(() => {
            const accuseRes = this.engine.accuse(suspectId);
            if (!accuseRes.ok || !accuseRes.view) {
                return accuseRes;
            }
            // Supply host-measured elapsed duration to C++ immediately upon reaching an ending.
            if (accuseRes.view.phase === "ending" && !accuseRes.view.runFinalized) {
                const elapsedMs = Math.max(1, this.getCurrentElapsedMs());
                const finalizeRes = this.engine.finalizeRun(elapsedMs);
                if (finalizeRes.ok && finalizeRes.view) {
                    return finalizeRes;
                }
            }
            return accuseRes;
        });
    }
}

function bootDeadAir() {
    try {
        window.__deadAirApp = new DeadAirApp();
        window.__deadAirAppMounted = true;
    } catch (err) {
        console.error("[DEAD AIR] Fatal UI startup error:", err);
        const statusEl = document.getElementById("menu-status");
        if (statusEl) {
            statusEl.textContent = `UI startup error: ${err && err.message ? err.message : err}`;
            statusEl.classList.add("is-error");
        }
    }
}

if (document.readyState === "loading") {
    window.addEventListener("DOMContentLoaded", bootDeadAir);
} else {
    bootDeadAir();
}
