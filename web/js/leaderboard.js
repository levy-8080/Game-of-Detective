// DEAD AIR — Local Leaderboard modal & Ending submission controller (Milestone M7).
//
// 100% offline/local IndexedDB leaderboard — zero network requests, zero remote
// APIs. Rankings are strictly local to this browser origin and Chrome profile.
// Supports Best Detective & Fastest Speedrun tabs, idempotent run recording,
// and validated JSON backup export/import.

import {
    LEADERBOARD_CATEGORIES,
    buildCompletedRunRecord,
    generateLocalRunId,
    validateNickname,
} from "./local-storage.js";

const NICKNAME_STORAGE_KEY = "deadair.ui.nickname.v1";

const ENDING_TITLES = Object.freeze({
    the_last_broadcast: "The Last Broadcast",
    the_wrong_accusation: "The Wrong Accusation",
    dead_air: "Dead Air",
    the_sixth_voice: "The Sixth Voice",
});

export function formatEndingTitle(endingId) {
    if (endingId && Object.prototype.hasOwnProperty.call(ENDING_TITLES, endingId)) {
        return ENDING_TITLES[endingId];
    }
    return String(endingId || "Unknown");
}

export function formatLeaderboardDuration(ms) {
    const safeMs = Math.max(0, Number(ms) || 0);
    const totalTenths = Math.floor(safeMs / 100);
    const tenths = totalTenths % 10;
    const totalSec = Math.floor(totalTenths / 10);
    const sec = totalSec % 60;
    const min = Math.floor(totalSec / 60);
    return `${String(min).padStart(2, "0")}:${String(sec).padStart(2, "0")}.${tenths}`;
}

export function formatLeaderboardDate(isoString) {
    if (!isoString) {
        return "—";
    }
    const dt = new Date(isoString);
    if (Number.isNaN(dt.getTime())) {
        return "—";
    }
    try {
        return dt.toLocaleDateString(undefined, {
            year: "numeric",
            month: "short",
            day: "numeric",
        });
    } catch {
        return dt.toISOString().slice(0, 10);
    }
}

function readSavedNickname() {
    try {
        return window.localStorage.getItem(NICKNAME_STORAGE_KEY) || "";
    } catch {
        return "";
    }
}

function saveNickname(name) {
    try {
        window.localStorage.setItem(NICKNAME_STORAGE_KEY, name);
    } catch {
        // Ignore storage restrictions gracefully.
    }
}

export class LocalLeaderboardController {
    constructor({ storage, elements }) {
        this.storage = storage;
        this.el = elements;

        this.activeCategory = LEADERBOARD_CATEGORIES.BEST_DETECTIVE;
        this.loadSeq = 0;

        // Per-run submission state prevents duplicate local submissions or
        // resubmitting a previous run after starting a new game.
        this.currentRunId = "";
        this.currentRunSaved = false;
        this.submitBusy = false;
        this.lastSavedRunId = "";
        this.lastView = null;

        this.bindEvents();
    }

    bindEvents() {
        if (this.el.tabBestDetective) {
            this.el.tabBestDetective.addEventListener("click", () => {
                this.switchCategory(LEADERBOARD_CATEGORIES.BEST_DETECTIVE);
            });
        }
        if (this.el.tabFastestSpeedrun) {
            this.el.tabFastestSpeedrun.addEventListener("click", () => {
                this.switchCategory(LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN);
            });
        }
        if (this.el.btnLeaderboardExport) {
            this.el.btnLeaderboardExport.addEventListener("click", () => {
                this.exportBackup();
            });
        }
        if (this.el.btnLeaderboardImport && this.el.inputLeaderboardImport) {
            this.el.btnLeaderboardImport.addEventListener("click", () => {
                this.el.inputLeaderboardImport.value = "";
                this.el.inputLeaderboardImport.click();
            });
            this.el.inputLeaderboardImport.addEventListener("change", (ev) => {
                const file = ev.target && ev.target.files ? ev.target.files[0] : null;
                if (file) {
                    this.importBackupFile(file);
                }
            });
        }
        if (this.el.btnCloseLeaderboard) {
            this.el.btnCloseLeaderboard.addEventListener("click", () => {
                this.close();
            });
        }
        if (this.el.endingSubmitForm) {
            this.el.endingSubmitForm.addEventListener("submit", (ev) => {
                ev.preventDefault();
                this.saveCurrentRunLocally();
            });
        }
    }

    isOpen() {
        return Boolean(this.el.leaderboardModal && !this.el.leaderboardModal.hidden);
    }

    open(category = this.activeCategory) {
        if (!this.el.leaderboardModal) {
            return;
        }
        this.activeCategory =
            category === LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN
                ? LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN
                : LEADERBOARD_CATEGORIES.BEST_DETECTIVE;
        this.el.leaderboardModal.hidden = false;
        this.setBackupStatus("", false);
        this.syncTabUI();
        this.loadCurrentCategory();
    }

    close() {
        if (this.el.leaderboardModal) {
            this.el.leaderboardModal.hidden = true;
        }
    }

    switchCategory(category) {
        if (
            category !== LEADERBOARD_CATEGORIES.BEST_DETECTIVE &&
            category !== LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN
        ) {
            return;
        }
        this.activeCategory = category;
        this.syncTabUI();
        this.loadCurrentCategory();
    }

    syncTabUI() {
        const isBest = this.activeCategory === LEADERBOARD_CATEGORIES.BEST_DETECTIVE;
        if (this.el.tabBestDetective) {
            this.el.tabBestDetective.classList.toggle("is-active", isBest);
            this.el.tabBestDetective.setAttribute("aria-selected", isBest ? "true" : "false");
        }
        if (this.el.tabFastestSpeedrun) {
            this.el.tabFastestSpeedrun.classList.toggle("is-active", !isBest);
            this.el.tabFastestSpeedrun.setAttribute("aria-selected", !isBest ? "true" : "false");
        }
        if (this.el.leaderboardSubtitle) {
            this.el.leaderboardSubtitle.textContent = isBest
                ? "Completed investigations on this browser ranked by highest score, correct accusation, and completion time."
                : "Fastest solved investigations on this browser (requires completed run, correct accusation, and positive time).";
        }
    }

    setBackupStatus(message, isError = false) {
        if (!this.el.leaderboardBackupStatus) {
            return;
        }
        this.el.leaderboardBackupStatus.textContent = message || "";
        this.el.leaderboardBackupStatus.classList.toggle("is-error", Boolean(isError));
    }

    async loadCurrentCategory() {
        const seq = ++this.loadSeq;
        const category = this.activeCategory;
        this.renderStateBox("Loading Local Archive...", "Reading records from IndexedDB.", false);

        const result = await this.storage.getLeaderboard(category);
        if (seq !== this.loadSeq) {
            return;
        }

        if (!result.ok) {
            this.renderStateBox(
                "Local Storage Unavailable",
                result.message || "Browser IndexedDB storage could not be accessed.",
                true
            );
            return;
        }

        if (result.entries.length === 0) {
            this.renderStateBox(
                "No Local Records Yet",
                category === LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN
                    ? "No speedrun-eligible runs recorded in this browser yet. Solve the case to set a local record."
                    : "No completed runs recorded in this browser yet. Finish an investigation to add your first entry.",
                false
            );
            return;
        }

        this.renderTable(category, result.entries);
    }

    renderStateBox(heading, detail, isError) {
        if (!this.el.leaderboardContent) {
            return;
        }
        this.el.leaderboardContent.innerHTML = "";
        const wrap = document.createElement("div");
        wrap.className = "leaderboard-state";
        if (isError) {
            wrap.classList.add("is-error");
        }

        const title = document.createElement("strong");
        title.textContent = heading;
        wrap.appendChild(title);

        if (detail) {
            const p = document.createElement("p");
            p.className = "leaderboard-state-detail";
            p.textContent = detail;
            wrap.appendChild(p);
        }

        this.el.leaderboardContent.appendChild(wrap);
    }

    renderTable(category, entries) {
        if (!this.el.leaderboardContent) {
            return;
        }
        const isSpeedrun = category === LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN;
        const table = document.createElement("table");
        table.className = "leaderboard-table";

        const thead = document.createElement("thead");
        const headerRow = document.createElement("tr");
        const columns = isSpeedrun
            ? [
                { label: "Rank", cls: "lb-col-rank" },
                { label: "Detective", cls: "" },
                { label: "Time", cls: "" },
                { label: "Score", cls: "" },
                { label: "Ending", cls: "lb-hide-mobile" },
                { label: "Date", cls: "lb-hide-mobile" },
            ]
            : [
                { label: "Rank", cls: "lb-col-rank" },
                { label: "Detective", cls: "" },
                { label: "Score", cls: "" },
                { label: "Ending", cls: "" },
                { label: "Clues", cls: "lb-hide-mobile" },
                { label: "Date", cls: "lb-hide-mobile" },
            ];

        for (const col of columns) {
            const th = document.createElement("th");
            th.scope = "col";
            if (col.cls) {
                th.className = col.cls;
            }
            th.textContent = col.label;
            headerRow.appendChild(th);
        }
        thead.appendChild(headerRow);
        table.appendChild(thead);

        const tbody = document.createElement("tbody");

        entries.forEach((entry, index) => {
            const tr = document.createElement("tr");
            if (this.lastSavedRunId && entry.runId === this.lastSavedRunId) {
                tr.classList.add("is-highlighted");
            }

            const rankNum = Number.isInteger(entry.rank) ? entry.rank : index + 1;
            const cells = isSpeedrun
                ? [
                    {
                        text: `#${rankNum}`,
                        cls: `lb-col-rank${rankNum <= 3 ? " lb-rank-top" : ""}`,
                    },
                    { text: String(entry.playerName || "Unknown"), cls: "lb-col-player" },
                    { text: formatLeaderboardDuration(entry.durationMs), cls: "lb-col-metric" },
                    { text: String(entry.finalScore ?? "—"), cls: "lb-col-mono" },
                    {
                        text: formatEndingTitle(entry.endingId),
                        cls: "lb-col-ending lb-hide-mobile",
                    },
                    {
                        text: formatLeaderboardDate(entry.completedAt),
                        cls: "lb-col-mono lb-hide-mobile",
                    },
                ]
                : [
                    {
                        text: `#${rankNum}`,
                        cls: `lb-col-rank${rankNum <= 3 ? " lb-rank-top" : ""}`,
                    },
                    { text: String(entry.playerName || "Unknown"), cls: "lb-col-player" },
                    { text: String(entry.finalScore ?? "—"), cls: "lb-col-metric" },
                    { text: formatEndingTitle(entry.endingId), cls: "lb-col-ending" },
                    {
                        text: `${entry.cluesFound ?? 0} / 14`,
                        cls: "lb-col-mono lb-hide-mobile",
                    },
                    {
                        text: formatLeaderboardDate(entry.completedAt),
                        cls: "lb-col-mono lb-hide-mobile",
                    },
                ];

            for (const cell of cells) {
                const td = document.createElement("td");
                if (cell.cls) {
                    td.className = cell.cls;
                }
                td.textContent = cell.text;
                tr.appendChild(td);
            }

            tbody.appendChild(tr);
        });

        table.appendChild(tbody);
        this.el.leaderboardContent.innerHTML = "";
        this.el.leaderboardContent.appendChild(table);
    }

    async exportBackup() {
        const res = await this.storage.exportBackupJson();
        if (!res.ok) {
            this.setBackupStatus(res.message || "Unable to export backup.", true);
            return;
        }
        try {
            const blob = new Blob([res.json], { type: "application/json" });
            const url = URL.createObjectURL(blob);
            const link = document.createElement("a");
            link.href = url;
            link.download = "dead-air-local-leaderboard.json";
            document.body.appendChild(link);
            link.click();
            document.body.removeChild(link);
            URL.revokeObjectURL(url);
            this.setBackupStatus(`Exported ${res.count} local run(s) to JSON.`, false);
        } catch {
            this.setBackupStatus("Browser download failed.", true);
        }
    }

    async importBackupFile(file) {
        try {
            const text = await file.text();
            const res = await this.storage.importBackupJson(text);
            if (!res.ok) {
                this.setBackupStatus(res.message || "Backup import rejected.", true);
                return;
            }
            this.setBackupStatus(res.message, false);
            await this.loadCurrentCategory();
        } catch {
            this.setBackupStatus("Failed to read selected backup file.", true);
        }
    }

    // ----- Ending Screen Local Save Lifecycle -------------------------------
    isCurrentRunSaved() {
        return Boolean(this.currentRunSaved);
    }

    resetForNewRun() {
        this.currentRunId = "";
        this.currentRunSaved = false;
        this.submitBusy = false;
        this.lastView = null;

        if (this.el.btnSubmitRun) {
            this.el.btnSubmitRun.disabled = false;
            this.el.btnSubmitRun.textContent = "Save Result Locally";
        }
        if (this.el.inputPlayerName) {
            this.el.inputPlayerName.disabled = false;
        }
        this.setSubmitStatus("", false, false);
    }

    prepareForEnding(view) {
        this.lastView = view;
        if (!view || view.phase !== "ending" || !view.runFinalized || !view.finalResult) {
            return;
        }

        // Assign exactly ONE runId per completed run; never auto-submit on rerender.
        if (!this.currentRunId) {
            this.currentRunId = generateLocalRunId();
            this.currentRunSaved = false;
            this.submitBusy = false;
        }

        if (this.el.inputPlayerName && !this.el.inputPlayerName.value) {
            const saved = readSavedNickname();
            if (saved) {
                this.el.inputPlayerName.value = saved;
            }
        }

        if (this.el.endingSubmitHint) {
            const speedEligible = Boolean(view.finalResult.speedrunEligible);
            this.el.endingSubmitHint.textContent = speedEligible
                ? "Eligible for both Best Detective and Fastest Speedrun (stored locally in this browser)."
                : "Eligible for Best Detective local ranking (speedrun requires a solved case).";
        }

        if (this.currentRunSaved) {
            if (this.el.btnSubmitRun) {
                this.el.btnSubmitRun.disabled = true;
                this.el.btnSubmitRun.textContent = "Saved Locally";
            }
            if (this.el.inputPlayerName) {
                this.el.inputPlayerName.disabled = true;
            }
            return;
        }

        if (this.el.btnSubmitRun) {
            this.el.btnSubmitRun.disabled = false;
            this.el.btnSubmitRun.textContent = "Save Result Locally";
        }
        if (this.el.inputPlayerName) {
            this.el.inputPlayerName.disabled = false;
        }
        this.setSubmitStatus("", false, false);
    }

    setSubmitStatus(message, isSuccess, isError) {
        if (!this.el.endingSubmitStatus) {
            return;
        }
        this.el.endingSubmitStatus.textContent = message || "";
        this.el.endingSubmitStatus.classList.toggle("is-success", Boolean(isSuccess));
        this.el.endingSubmitStatus.classList.toggle("is-error", Boolean(isError));
    }

    async saveCurrentRunLocally() {
        if (this.submitBusy || this.currentRunSaved) {
            return;
        }
        if (
            !this.lastView ||
            this.lastView.phase !== "ending" ||
            !this.lastView.runFinalized ||
            !this.lastView.finalResult
        ) {
            this.setSubmitStatus("Complete the investigation before saving a result.", false, true);
            return;
        }

        const rawName = this.el.inputPlayerName ? this.el.inputPlayerName.value : "";
        const nickCheck = validateNickname(rawName);
        if (!nickCheck.ok) {
            this.setSubmitStatus(nickCheck.message, false, true);
            if (this.el.inputPlayerName) {
                this.el.inputPlayerName.focus();
            }
            return;
        }

        const built = buildCompletedRunRecord({
            finalResult: this.lastView.finalResult,
            playerName: nickCheck.value,
            runId: this.currentRunId,
        });
        if (!built.ok) {
            this.setSubmitStatus(built.message, false, true);
            return;
        }

        this.submitBusy = true;
        if (this.el.btnSubmitRun) {
            this.el.btnSubmitRun.disabled = true;
            this.el.btnSubmitRun.textContent = "Saving...";
        }

        try {
            const res = await this.storage.saveCompletedRun(built.record);
            if (res.ok) {
                this.currentRunSaved = true;
                this.lastSavedRunId = built.record.runId;
                saveNickname(nickCheck.value);

                if (this.el.inputPlayerName) {
                    this.el.inputPlayerName.disabled = true;
                }
                if (this.el.btnSubmitRun) {
                    this.el.btnSubmitRun.disabled = true;
                    this.el.btnSubmitRun.textContent = "Saved Locally";
                }
                this.setSubmitStatus(res.message, true, false);

                if (this.isOpen()) {
                    await this.loadCurrentCategory();
                }
            } else {
                if (this.el.btnSubmitRun) {
                    this.el.btnSubmitRun.disabled = false;
                    this.el.btnSubmitRun.textContent = "Retry Save";
                }
                this.setSubmitStatus(res.message || "Could not save run locally.", false, true);
            }
        } finally {
            this.submitBusy = false;
        }
    }
}
