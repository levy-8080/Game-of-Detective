// DEAD AIR — 100% Local IndexedDB Persistence & Local Leaderboard (Milestone M7).
//
// Zero network requests, zero online services, zero external dependencies.
// Stores:
//   1. `saves`          — "autosave" + manual slots "slot_1", "slot_2", "slot_3"
//                         holding opaque C++-generated save payloads + metadata.
//   2. `completed_runs` — completed local runs mapped from C++ FinalRunResult.
//   3. `settings`       — persistent UI preferences mirrored from SettingsManager.
//
// Architectural rules:
//   * C++ owns all game state and scoring. JavaScript NEVER reconstructs
//     GameState or recalculates detective scores.
//   * Autosaves run through a sequential latest-wins coalescing queue so
//     overlapping async transactions never let an older snapshot overwrite a
//     newer state.
//   * Rankings are strictly local to this browser origin & profile.

export const DB_NAME = "dead_air_local_db";
export const DB_VERSION = 1;
export const STORE_SAVES = "saves";
export const STORE_RUNS = "completed_runs";
export const STORE_SETTINGS = "settings";

export const AUTOSAVE_SLOT_ID = "autosave";
export const MANUAL_SLOT_NUMBERS = Object.freeze([1, 2, 3]);
export const BACKUP_FORMAT_VERSION = "deadair_local_runs_v1";

export const LEADERBOARD_CATEGORIES = Object.freeze({
    BEST_DETECTIVE: "best_detective",
    FASTEST_SPEEDRUN: "fastest_speedrun",
});

const VALID_ENDINGS = new Set([
    "the_last_broadcast",
    "the_wrong_accusation",
    "dead_air",
    "the_sixth_voice",
]);

const SOLVED_ENDINGS = new Set(["the_last_broadcast", "the_sixth_voice"]);

const VALID_SUSPECTS = new Set([
    "nora_vale",
    "felix_marr",
    "saira_rahman",
    "jonah_pike",
    "arthur_hale",
]);

const VALID_FORMULA_VERSIONS = new Set(["1.0-provisional", "1.0"]);
const NICKNAME_PATTERN = /^[A-Za-z0-9][A-Za-z0-9 _-]{1,18}[A-Za-z0-9]$/;
const UUID_PATTERN = /^[0-9a-f]{8}-[0-9a-f]{4}-[1-5][0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/i;
const MAX_BACKUP_RUNS = 500;

export function manualSlotId(slotNumber) {
    const n = Number(slotNumber);
    if (!Number.isInteger(n) || n < 1 || n > 3) {
        return "";
    }
    return `slot_${n}`;
}

export function validateNickname(rawName) {
    const trimmed = typeof rawName === "string" ? rawName.trim() : "";
    if (trimmed.length < 3 || trimmed.length > 20) {
        return {
            ok: false,
            value: trimmed,
            message: "Nickname must be between 3 and 20 characters.",
        };
    }
    if (!NICKNAME_PATTERN.test(trimmed) || /\s{2,}/.test(trimmed)) {
        return {
            ok: false,
            value: trimmed,
            message:
                "Use letters, digits, single spaces, hyphens, or underscores (must start and end with a letter or digit).",
        };
    }
    return { ok: true, value: trimmed, message: "" };
}

export function generateLocalRunId() {
    if (typeof globalThis.crypto !== "undefined" && typeof globalThis.crypto.randomUUID === "function") {
        return globalThis.crypto.randomUUID();
    }
    const bytes = new Uint8Array(16);
    if (typeof globalThis.crypto !== "undefined" && typeof globalThis.crypto.getRandomValues === "function") {
        globalThis.crypto.getRandomValues(bytes);
    } else {
        for (let i = 0; i < 16; i += 1) {
            bytes[i] = Math.floor(Math.random() * 256);
        }
    }
    bytes[6] = (bytes[6] & 0x0f) | 0x40;
    bytes[8] = (bytes[8] & 0x3f) | 0x80;
    const hex = Array.from(bytes, (b) => b.toString(16).padStart(2, "0")).join("");
    return `${hex.slice(0, 8)}-${hex.slice(8, 12)}-${hex.slice(12, 16)}-${hex.slice(16, 20)}-${hex.slice(20)}`;
}

// Builds a save slot record using display metadata strictly from C++ getView()
// plus the opaque C++ save payload from engine.exportSave().
export function buildSaveRecord({ slotId, view, payload, elapsedMs = 0, savedAt = null }) {
    if (!view || typeof view !== "object" || !view.started) {
        return { ok: false, message: "Cannot save: no active investigation is running.", record: null };
    }
    if (typeof payload !== "string" || payload.length === 0) {
        return { ok: false, message: "Cannot save: empty C++ save payload.", record: null };
    }

    const isAutosave = slotId === AUTOSAVE_SLOT_ID;
    const slotMatch = /^slot_([1-3])$/.exec(String(slotId || ""));
    if (!isAutosave && !slotMatch) {
        return { ok: false, message: `Invalid save slot identifier '${slotId}'.`, record: null };
    }

    const locationId = view.currentLocation ? String(view.currentLocation.id || "") : "";
    const locationName = view.currentLocation ? String(view.currentLocation.name || "") : "Unknown";
    const sceneId = view.scene ? String(view.scene.id || "") : "";
    const nodeId = view.line ? String(view.line.nodeId || "") : "";
    const speakerName = view.line ? String(view.line.speakerName || "") : "";
    const characterName = view.currentCharacter ? String(view.currentCharacter.name || "") : "";
    const endingTitle = view.ending ? String(view.ending.title || "") : "";
    const cluesCount = Array.isArray(view.evidence) ? view.evidence.length : 0;
    const visitedCount = Array.isArray(view.visitedLocations) ? view.visitedLocations.length : 0;
    const interrogatedCount = Array.isArray(view.interrogatedCharacters)
        ? view.interrogatedCharacters.length
        : 0;

    let phaseDetail = "Investigating";
    if (view.phase === "scene") {
        phaseDetail = characterName
            ? `Interrogating ${characterName}`
            : speakerName
              ? `Dialogue: ${speakerName}`
              : "Opening Sequence";
    } else if (view.phase === "accusation") {
        phaseDetail = "Final Accusation";
    } else if (view.phase === "ending") {
        phaseDetail = endingTitle ? `Ending: ${endingTitle}` : "Case Closed";
    }

    const record = {
        slotId: isAutosave ? AUTOSAVE_SLOT_ID : slotMatch[0],
        kind: isAutosave ? "autosave" : "manual",
        slotNumber: isAutosave ? null : Number(slotMatch[1]),
        savedAt: savedAt || new Date().toISOString(),
        gameVersion: String(view.engineVersion || ""),
        contentVersion: String(view.contentVersion || ""),
        saveSchemaVersion: Number(view.saveFormatVersion || 1),
        phase: String(view.phase || ""),
        locationId,
        locationName,
        sceneId,
        nodeId,
        characterName,
        endingTitle,
        cluesCount,
        visitedLocationsCount: visitedCount,
        interrogatedCount,
        elapsedMs: Math.max(0, Math.round(Number(elapsedMs) || 0)),
        progressSummary: `${phaseDetail} · ${cluesCount} Clue${cluesCount === 1 ? "" : "s"}`,
        payload,
    };

    return { ok: true, message: "", record };
}

// Validates and maps a completed run strictly from the authoritative C++
// FinalRunResult JSON (NEVER recalculates detective score or speedrun status).
export function buildCompletedRunRecord({
    finalResult,
    playerName,
    runId,
    completedAt = null,
}) {
    const nick = validateNickname(playerName);
    if (!nick.ok) {
        return { ok: false, code: "invalid_nickname", message: nick.message, record: null };
    }

    const safeRunId = typeof runId === "string" ? runId.trim() : "";
    if (!UUID_PATTERN.test(safeRunId)) {
        return { ok: false, code: "invalid_run_id", message: "Invalid local run ID.", record: null };
    }

    if (!finalResult || typeof finalResult !== "object") {
        return {
            ok: false,
            code: "missing_result",
            message: "No completed C++ run result is available.",
            record: null,
        };
    }

    if (finalResult.completed !== true || finalResult.finalized !== true) {
        return {
            ok: false,
            code: "incomplete_run",
            message: "Only completed, finalized investigations can be saved to the leaderboard.",
            record: null,
        };
    }

    const record = {
        runId: safeRunId,
        playerName: nick.value,
        finalScore: finalResult.finalScore,
        scoreFormulaVersion: String(finalResult.scoreFormulaVersion || "1.0-provisional"),
        durationMs: finalResult.completionDurationMs,
        endingId: String(finalResult.endingId || ""),
        accusedSuspectId: String(finalResult.accusedSuspectId || ""),
        accusationCorrect: Boolean(finalResult.accusationCorrect),
        cluesFound: Number(finalResult.discoveredCluesCount),
        locationsVisited: Number(finalResult.visitedLocationsCount),
        completed: Boolean(finalResult.completed),
        speedrunEligible: Boolean(finalResult.speedrunEligible),
        completedAt: completedAt || new Date().toISOString(),
    };

    const check = validateRunRecord(record);
    if (!check.ok) {
        return { ok: false, code: "invalid_result", message: check.message, record: null };
    }
    return { ok: true, code: "ok", message: "", record: check.record };
}

export function validateRunRecord(raw) {
    if (!raw || typeof raw !== "object") {
        return { ok: false, message: "Run record must be an object.", record: null };
    }
    const runId = typeof raw.runId === "string" ? raw.runId.trim() : "";
    if (!UUID_PATTERN.test(runId)) {
        return { ok: false, message: "Run record has an invalid runId UUID.", record: null };
    }

    const nick = validateNickname(raw.playerName);
    if (!nick.ok) {
        return { ok: false, message: `Invalid playerName: ${nick.message}`, record: null };
    }

    if (!Number.isInteger(raw.finalScore) || raw.finalScore < 0 || raw.finalScore > 5000) {
        return { ok: false, message: "Run record finalScore is out of range (0..5000).", record: null };
    }

    const formula = String(raw.scoreFormulaVersion || "");
    if (!VALID_FORMULA_VERSIONS.has(formula)) {
        return { ok: false, message: `Unsupported scoreFormulaVersion '${formula}'.`, record: null };
    }

    if (!Number.isInteger(raw.durationMs) || raw.durationMs < 0 || raw.durationMs > 86400000) {
        return { ok: false, message: "Run record durationMs is out of range.", record: null };
    }

    if (!VALID_ENDINGS.has(raw.endingId)) {
        return { ok: false, message: `Unknown endingId '${raw.endingId}'.`, record: null };
    }

    if (!VALID_SUSPECTS.has(raw.accusedSuspectId)) {
        return { ok: false, message: `Unknown accusedSuspectId '${raw.accusedSuspectId}'.`, record: null };
    }

    if (typeof raw.accusationCorrect !== "boolean") {
        return { ok: false, message: "Run record accusationCorrect must be boolean.", record: null };
    }

    if (!Number.isInteger(raw.cluesFound) || raw.cluesFound < 0 || raw.cluesFound > 14) {
        return { ok: false, message: "Run record cluesFound must be 0..14.", record: null };
    }

    if (
        !Number.isInteger(raw.locationsVisited) ||
        raw.locationsVisited < 1 ||
        raw.locationsVisited > 4
    ) {
        return { ok: false, message: "Run record locationsVisited must be 1..4.", record: null };
    }

    if (raw.completed !== true) {
        return { ok: false, message: "Incomplete runs cannot be stored in leaderboard.", record: null };
    }

    if (typeof raw.speedrunEligible !== "boolean") {
        return { ok: false, message: "Run record speedrunEligible must be boolean.", record: null };
    }

    // Cross-field consistency checks matching C++ EndingManager & ScoreManager.
    if (raw.endingId === "the_wrong_accusation" && raw.accusationCorrect) {
        return {
            ok: false,
            message: "the_wrong_accusation cannot have accusationCorrect=true.",
            record: null,
        };
    }
    if (SOLVED_ENDINGS.has(raw.endingId) && !raw.accusationCorrect) {
        return { ok: false, message: "Solved endings require accusationCorrect=true.", record: null };
    }
    if (
        raw.speedrunEligible &&
        (!raw.accusationCorrect || raw.durationMs <= 0 || !SOLVED_ENDINGS.has(raw.endingId))
    ) {
        return {
            ok: false,
            message: "speedrunEligible requires a solved ending, correct accusation, and durationMs > 0.",
            record: null,
        };
    }

    const completedAtDate = new Date(raw.completedAt);
    if (typeof raw.completedAt !== "string" || Number.isNaN(completedAtDate.getTime())) {
        return { ok: false, message: "Run record completedAt must be a valid ISO timestamp.", record: null };
    }

    return {
        ok: true,
        message: "",
        record: {
            runId,
            playerName: nick.value,
            finalScore: raw.finalScore,
            scoreFormulaVersion: formula,
            durationMs: raw.durationMs,
            endingId: raw.endingId,
            accusedSuspectId: raw.accusedSuspectId,
            accusationCorrect: raw.accusationCorrect,
            cluesFound: raw.cluesFound,
            locationsVisited: raw.locationsVisited,
            completed: true,
            speedrunEligible: raw.speedrunEligible,
            completedAt: completedAtDate.toISOString(),
        },
    };
}

function compareIsoTimestamps(a, b) {
    const ta = Date.parse(a || "") || 0;
    const tb = Date.parse(b || "") || 0;
    return ta - tb;
}

// A. Best Detective ranking:
//    1. Highest score DESC
//    2. Correct accusation DESC
//    3. Completion time ASC
//    4. Completion date ASC
//    5. runId ASC (deterministic tie-breaker)
export function rankBestDetective(runs) {
    const eligible = (Array.isArray(runs) ? runs : []).filter((r) => r && r.completed === true);
    const sorted = [...eligible].sort((a, b) => {
        if (b.finalScore !== a.finalScore) {
            return b.finalScore - a.finalScore;
        }
        if (Boolean(b.accusationCorrect) !== Boolean(a.accusationCorrect)) {
            return b.accusationCorrect ? 1 : -1;
        }
        if (a.durationMs !== b.durationMs) {
            return a.durationMs - b.durationMs;
        }
        const dt = compareIsoTimestamps(a.completedAt, b.completedAt);
        if (dt !== 0) {
            return dt;
        }
        return String(a.runId).localeCompare(String(b.runId));
    });
    return sorted.map((run, idx) => ({ ...run, rank: idx + 1 }));
}

// B. Fastest Speedrun ranking:
//    Only completed, correct-accusation, solved-ending, speedrun-eligible runs
//    with strictly positive durationMs. Ordered by shortest duration first.
export function rankFastestSpeedrun(runs) {
    const eligible = (Array.isArray(runs) ? runs : []).filter(
        (r) =>
            r &&
            r.completed === true &&
            r.accusationCorrect === true &&
            SOLVED_ENDINGS.has(r.endingId) &&
            r.speedrunEligible === true &&
            Number(r.durationMs) > 0
    );
    const sorted = [...eligible].sort((a, b) => {
        if (a.durationMs !== b.durationMs) {
            return a.durationMs - b.durationMs;
        }
        if (b.finalScore !== a.finalScore) {
            return b.finalScore - a.finalScore;
        }
        const dt = compareIsoTimestamps(a.completedAt, b.completedAt);
        if (dt !== 0) {
            return dt;
        }
        return String(a.runId).localeCompare(String(b.runId));
    });
    return sorted.map((run, idx) => ({ ...run, rank: idx + 1 }));
}

export function exportRunsBackupJson(runs) {
    const cleanRuns = (Array.isArray(runs) ? runs : [])
        .map((r) => validateRunRecord(r))
        .filter((res) => res.ok)
        .map((res) => res.record);

    return JSON.stringify(
        {
            format: BACKUP_FORMAT_VERSION,
            exportedAt: new Date().toISOString(),
            runs: cleanRuns,
        },
        null,
        2
    );
}

export function parseAndValidateRunsBackup(jsonText) {
    if (typeof jsonText !== "string" || jsonText.trim().length === 0) {
        return { ok: false, message: "Backup file is empty.", runs: [] };
    }
    if (jsonText.length > 512 * 1024) {
        return { ok: false, message: "Backup file exceeds the 512 KB safety limit.", runs: [] };
    }

    let parsed;
    try {
        parsed = JSON.parse(jsonText);
    } catch {
        return { ok: false, message: "Backup file is not valid JSON.", runs: [] };
    }

    if (!parsed || typeof parsed !== "object" || parsed.format !== BACKUP_FORMAT_VERSION) {
        return {
            ok: false,
            message: `Unsupported backup format (expected '${BACKUP_FORMAT_VERSION}').`,
            runs: [],
        };
    }

    if (!Array.isArray(parsed.runs)) {
        return { ok: false, message: "Backup file is missing the 'runs' array.", runs: [] };
    }

    if (parsed.runs.length > MAX_BACKUP_RUNS) {
        return {
            ok: false,
            message: `Backup contains too many runs (maximum ${MAX_BACKUP_RUNS}).`,
            runs: [],
        };
    }

    const validated = [];
    const seenIds = new Set();
    for (let i = 0; i < parsed.runs.length; i += 1) {
        const res = validateRunRecord(parsed.runs[i]);
        if (!res.ok) {
            return {
                ok: false,
                message: `Invalid entry #${i + 1} in backup: ${res.message}`,
                runs: [],
            };
        }
        if (seenIds.has(res.record.runId)) {
            continue;
        }
        seenIds.add(res.record.runId);
        validated.push(res.record);
    }

    return { ok: true, message: "", runs: validated };
}

function requestToPromise(request) {
    return new Promise((resolve, reject) => {
        request.onsuccess = () => resolve(request.result);
        request.onerror = () =>
            reject(request.error || new Error("IndexedDB request failed."));
    });
}

function transactionDone(tx) {
    return new Promise((resolve, reject) => {
        tx.oncomplete = () => resolve();
        tx.onerror = () => reject(tx.error || new Error("IndexedDB transaction error."));
        tx.onabort = () => reject(tx.error || new Error("IndexedDB transaction aborted."));
    });
}

export class LocalStorageManager {
    constructor(options = {}) {
        this.indexedDBImpl =
            options.indexedDBImpl !== undefined
                ? options.indexedDBImpl
                : typeof globalThis !== "undefined"
                  ? globalThis.indexedDB
                  : null;
        this.dbName = options.dbName || DB_NAME;
        this.db = null;
        this.openPromise = null;
        this.unavailableReason = "";

        // Sequential latest-wins autosave queue prevents overlapping async
        // transactions from writing an older state over a newer state.
        this.autosaveEpoch = 0;
        this.pendingAutosave = null;
        this.autosaveInFlight = false;
        this.autosaveWaiters = [];
        this.lastAutosaveError = null;
    }

    isAvailable() {
        return Boolean(this.indexedDBImpl) && !this.unavailableReason;
    }

    getUnavailableReason() {
        return this.unavailableReason;
    }

    async open() {
        if (this.db) {
            return this.db;
        }
        if (this.openPromise) {
            return this.openPromise;
        }
        if (!this.indexedDBImpl || typeof this.indexedDBImpl.open !== "function") {
            this.unavailableReason =
                "Browser IndexedDB storage is unavailable in this environment.";
            return null;
        }

        this.openPromise = new Promise((resolve) => {
            let req;
            try {
                req = this.indexedDBImpl.open(this.dbName, DB_VERSION);
            } catch (err) {
                this.unavailableReason =
                    (err && err.message) || "Unable to open local IndexedDB storage.";
                this.openPromise = null;
                resolve(null);
                return;
            }

            req.onupgradeneeded = (event) => {
                const db = event.target.result;
                if (!db.objectStoreNames.contains(STORE_SAVES)) {
                    db.createObjectStore(STORE_SAVES, { keyPath: "slotId" });
                }
                if (!db.objectStoreNames.contains(STORE_RUNS)) {
                    const runsStore = db.createObjectStore(STORE_RUNS, { keyPath: "runId" });
                    runsStore.createIndex("by_score", "finalScore", { unique: false });
                    runsStore.createIndex("by_duration", "durationMs", { unique: false });
                    runsStore.createIndex("by_completed_at", "completedAt", { unique: false });
                }
                if (!db.objectStoreNames.contains(STORE_SETTINGS)) {
                    db.createObjectStore(STORE_SETTINGS, { keyPath: "key" });
                }
            };

            req.onsuccess = () => {
                this.db = req.result;
                this.unavailableReason = "";
                resolve(this.db);
            };

            req.onerror = () => {
                this.unavailableReason =
                    (req.error && req.error.message) ||
                    "Failed to open local IndexedDB database (storage may be blocked).";
                this.openPromise = null;
                resolve(null);
            };

            req.onblocked = () => {
                this.unavailableReason =
                    "Local database upgrade is blocked by another open tab.";
                this.openPromise = null;
                resolve(null);
            };
        });

        return this.openPromise;
    }

    close() {
        if (this.db && typeof this.db.close === "function") {
            this.db.close();
        }
        this.db = null;
        this.openPromise = null;
    }

    async putRecord(storeName, record) {
        const db = await this.open();
        if (!db) {
            return {
                ok: false,
                code: "storage_unavailable",
                message: this.unavailableReason || "Local IndexedDB storage is unavailable.",
            };
        }
        try {
            const tx = db.transaction([storeName], "readwrite");
            const store = tx.objectStore(storeName);
            const done = transactionDone(tx);
            await requestToPromise(store.put(record));
            await done;
            return { ok: true, code: "ok", message: "" };
        } catch (err) {
            return {
                ok: false,
                code: "storage_error",
                message: (err && err.message) || "Failed to write to local browser storage.",
            };
        }
    }

    async getRecord(storeName, key) {
        const db = await this.open();
        if (!db) {
            return {
                ok: false,
                code: "storage_unavailable",
                message: this.unavailableReason || "Local IndexedDB storage is unavailable.",
                record: null,
            };
        }
        try {
            const tx = db.transaction([storeName], "readonly");
            const store = tx.objectStore(storeName);
            const value = await requestToPromise(store.get(key));
            return { ok: true, code: "ok", message: "", record: value || null };
        } catch (err) {
            return {
                ok: false,
                code: "storage_error",
                message: (err && err.message) || "Failed to read from local browser storage.",
                record: null,
            };
        }
    }

    async deleteRecord(storeName, key) {
        const db = await this.open();
        if (!db) {
            return {
                ok: false,
                code: "storage_unavailable",
                message: this.unavailableReason || "Local IndexedDB storage is unavailable.",
            };
        }
        try {
            const tx = db.transaction([storeName], "readwrite");
            const store = tx.objectStore(storeName);
            const done = transactionDone(tx);
            await requestToPromise(store.delete(key));
            await done;
            return { ok: true, code: "ok", message: "" };
        } catch (err) {
            return {
                ok: false,
                code: "storage_error",
                message: (err && err.message) || "Failed to delete from local browser storage.",
            };
        }
    }

    async getAllRecords(storeName) {
        const db = await this.open();
        if (!db) {
            return {
                ok: false,
                code: "storage_unavailable",
                message: this.unavailableReason || "Local IndexedDB storage is unavailable.",
                records: [],
            };
        }
        try {
            const tx = db.transaction([storeName], "readonly");
            const store = tx.objectStore(storeName);
            const records = await requestToPromise(store.getAll());
            return {
                ok: true,
                code: "ok",
                message: "",
                records: Array.isArray(records) ? records : [],
            };
        } catch (err) {
            return {
                ok: false,
                code: "storage_error",
                message: (err && err.message) || "Failed to read local records.",
                records: [],
            };
        }
    }

    // ----- A. Autosave (sequential latest-wins coalescing queue) ------------
    enqueueAutosave(saveRecord) {
        if (!saveRecord || saveRecord.slotId !== AUTOSAVE_SLOT_ID) {
            return Promise.resolve({
                ok: false,
                code: "invalid_argument",
                message: "Autosave record must target the 'autosave' slot.",
            });
        }
        const epoch = ++this.autosaveEpoch;
        this.pendingAutosave = { epoch, record: saveRecord };

        return new Promise((resolve) => {
            this.autosaveWaiters.push(resolve);
            if (!this.autosaveInFlight) {
                this.drainAutosaveQueue();
            }
        });
    }

    async drainAutosaveQueue() {
        this.autosaveInFlight = true;
        let lastResult = { ok: true, code: "ok", message: "" };

        try {
            while (this.pendingAutosave !== null) {
                const job = this.pendingAutosave;
                this.pendingAutosave = null;
                lastResult = await this.putRecord(STORE_SAVES, job.record);
                this.lastAutosaveError = lastResult.ok ? null : lastResult.message;
            }
        } finally {
            this.autosaveInFlight = false;
            const waiters = this.autosaveWaiters.splice(0);
            for (const done of waiters) {
                done(lastResult);
            }
            // If another autosave was enqueued right as waiters resolved, drain again.
            if (this.pendingAutosave !== null) {
                this.drainAutosaveQueue();
            }
        }
    }

    getAutosave() {
        return this.getRecord(STORE_SAVES, AUTOSAVE_SLOT_ID);
    }

    clearAutosave() {
        this.pendingAutosave = null;
        return this.deleteRecord(STORE_SAVES, AUTOSAVE_SLOT_ID);
    }

    // ----- B. Manual Save Slots (1..3, strictly isolated from autosave) -----
    saveManualSlot(slotNumber, saveRecord) {
        const slotId = manualSlotId(slotNumber);
        if (!slotId) {
            return Promise.resolve({
                ok: false,
                code: "invalid_argument",
                message: `Invalid manual save slot '${slotNumber}' (expected 1, 2, or 3).`,
            });
        }
        if (!saveRecord || saveRecord.slotId !== slotId) {
            return Promise.resolve({
                ok: false,
                code: "invalid_argument",
                message: `Save record slotId mismatch (expected '${slotId}').`,
            });
        }
        return this.putRecord(STORE_SAVES, saveRecord);
    }

    getManualSlot(slotNumber) {
        const slotId = manualSlotId(slotNumber);
        if (!slotId) {
            return Promise.resolve({
                ok: false,
                code: "invalid_argument",
                message: `Invalid manual save slot '${slotNumber}'.`,
                record: null,
            });
        }
        return this.getRecord(STORE_SAVES, slotId);
    }

    deleteManualSlot(slotNumber) {
        const slotId = manualSlotId(slotNumber);
        if (!slotId) {
            return Promise.resolve({
                ok: false,
                code: "invalid_argument",
                message: `Invalid manual save slot '${slotNumber}'.`,
            });
        }
        return this.deleteRecord(STORE_SAVES, slotId);
    }

    async listManualSlots() {
        const allRes = await this.getAllRecords(STORE_SAVES);
        if (!allRes.ok) {
            return {
                ok: false,
                code: allRes.code,
                message: allRes.message,
                slots: MANUAL_SLOT_NUMBERS.map((n) => ({
                    slotNumber: n,
                    slotId: manualSlotId(n),
                    record: null,
                })),
                autosave: null,
            };
        }
        const byId = new Map();
        for (const rec of allRes.records) {
            if (rec && rec.slotId) {
                byId.set(rec.slotId, rec);
            }
        }
        return {
            ok: true,
            code: "ok",
            message: "",
            autosave: byId.get(AUTOSAVE_SLOT_ID) || null,
            slots: MANUAL_SLOT_NUMBERS.map((n) => {
                const id = manualSlotId(n);
                return {
                    slotNumber: n,
                    slotId: id,
                    record: byId.get(id) || null,
                };
            }),
        };
    }

    // ----- C. Completed Runs & Local Leaderboard ----------------------------
    async saveCompletedRun(runRecord) {
        const check = validateRunRecord(runRecord);
        if (!check.ok) {
            return {
                ok: false,
                duplicate: false,
                code: "validation_error",
                message: check.message,
                record: null,
            };
        }

        const db = await this.open();
        if (!db) {
            return {
                ok: false,
                duplicate: false,
                code: "storage_unavailable",
                message: this.unavailableReason || "Local IndexedDB storage is unavailable.",
                record: null,
            };
        }

        try {
            const tx = db.transaction([STORE_RUNS], "readwrite");
            const store = tx.objectStore(STORE_RUNS);
            const done = transactionDone(tx);
            const existing = await requestToPromise(store.get(check.record.runId));
            if (existing) {
                await done;
                return {
                    ok: true,
                    duplicate: true,
                    code: "duplicate",
                    message: "This completed run is already recorded in your local leaderboard.",
                    record: existing,
                };
            }
            await requestToPromise(store.add(check.record));
            await done;
            return {
                ok: true,
                duplicate: false,
                code: "created",
                message: "Run saved to your local browser leaderboard.",
                record: check.record,
            };
        } catch (err) {
            return {
                ok: false,
                duplicate: false,
                code: "storage_error",
                message: (err && err.message) || "Failed to save completed run locally.",
                record: null,
            };
        }
    }

    async listCompletedRuns() {
        const res = await this.getAllRecords(STORE_RUNS);
        return {
            ok: res.ok,
            code: res.code,
            message: res.message,
            runs: res.records,
        };
    }

    async getLeaderboard(category = LEADERBOARD_CATEGORIES.BEST_DETECTIVE) {
        if (
            category !== LEADERBOARD_CATEGORIES.BEST_DETECTIVE &&
            category !== LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN
        ) {
            return {
                ok: false,
                code: "invalid_category",
                category,
                entries: [],
                message: `Unknown leaderboard category '${category}'.`,
            };
        }
        const res = await this.listCompletedRuns();
        if (!res.ok) {
            return {
                ok: false,
                code: res.code,
                category,
                entries: [],
                message: res.message,
            };
        }
        const entries =
            category === LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN
                ? rankFastestSpeedrun(res.runs)
                : rankBestDetective(res.runs);
        return {
            ok: true,
            code: "ok",
            category,
            entries,
            totalRuns: res.runs.length,
            message: "",
        };
    }

    async exportBackupJson() {
        const res = await this.listCompletedRuns();
        if (!res.ok) {
            return { ok: false, message: res.message, json: "", count: 0 };
        }
        return {
            ok: true,
            message: "",
            json: exportRunsBackupJson(res.runs),
            count: res.runs.length,
        };
    }

    async importBackupJson(jsonText) {
        const parsed = parseAndValidateRunsBackup(jsonText);
        if (!parsed.ok) {
            return {
                ok: false,
                code: "invalid_backup",
                message: parsed.message,
                importedCount: 0,
                skippedDuplicates: 0,
            };
        }

        let importedCount = 0;
        let skippedDuplicates = 0;
        for (const run of parsed.runs) {
            const res = await this.saveCompletedRun(run);
            if (!res.ok) {
                return {
                    ok: false,
                    code: res.code,
                    message: res.message,
                    importedCount,
                    skippedDuplicates,
                };
            }
            if (res.duplicate) {
                skippedDuplicates += 1;
            } else {
                importedCount += 1;
            }
        }

        return {
            ok: true,
            code: "ok",
            message: `Imported ${importedCount} run(s)` +
                (skippedDuplicates > 0 ? ` (${skippedDuplicates} duplicate(s) skipped).` : "."),
            importedCount,
            skippedDuplicates,
        };
    }

    // ----- D. Settings Persistence (IndexedDB mirror) -----------------------
    saveSettings(prefs) {
        return this.putRecord(STORE_SETTINGS, {
            key: "ui_preferences",
            value: { ...prefs },
            updatedAt: new Date().toISOString(),
        });
    }

    async loadSettings() {
        const res = await this.getRecord(STORE_SETTINGS, "ui_preferences");
        if (!res.ok || !res.record || !res.record.value) {
            return { ok: res.ok, settings: null };
        }
        return { ok: true, settings: res.record.value };
    }
}
