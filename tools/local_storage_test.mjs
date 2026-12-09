// DEAD AIR — Milestone M7 Local IndexedDB, Save/Reload, and Local Leaderboard Tests.
//
// Uses an in-memory IndexedDB simulator paired with the ACTUAL compiled C++17
// WebAssembly production engine (web/engine/deadair.js + deadair.wasm).
//
// NOTE: This suite uses a faithful in-memory IndexedDB mock in Node.js (distinguished
// clearly from real Chrome persistence verification across an actual browser reload).
// All game state export/import and scoring use the real compiled C++ WASM binary.
//
// Run: node tools/local_storage_test.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import { createRequire } from "node:module";
import path from "node:path";
import { fileURLToPath } from "node:url";

import { DeadAirEngineAdapter } from "../web/js/engine.js";
import {
    AUTOSAVE_SLOT_ID,
    LEADERBOARD_CATEGORIES,
    LocalStorageManager,
    buildCompletedRunRecord,
    buildSaveRecord,
    generateLocalRunId,
    manualSlotId,
    parseAndValidateRunsBackup,
    rankBestDetective,
    rankFastestSpeedrun,
    validateNickname,
} from "../web/js/local-storage.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const webDir = path.resolve(__dirname, "../web");
const require = createRequire(import.meta.url);
const createDeadAirModule = require(path.resolve(webDir, "engine/deadair.js"));

// ----- Faithful in-memory IndexedDB simulator (persists across open/close) ---
function createFakeIndexedDB({ writeDelayMs = 0 } = {}) {
    const databases = new Map();

    function schedule(fn, delay = 0) {
        if (delay > 0) {
            setTimeout(fn, delay);
        } else {
            queueMicrotask(fn);
        }
    }

    function cloneValue(val) {
        return val === undefined ? undefined : JSON.parse(JSON.stringify(val));
    }

    return {
        open(name, version = 1) {
            const req = { result: null, error: null, onupgradeneeded: null, onsuccess: null, onerror: null };
            schedule(() => {
                let dbData = databases.get(name);
                const needsUpgrade = !dbData || dbData.version < version;
                if (!dbData) {
                    dbData = { version, stores: new Map() };
                    databases.set(name, dbData);
                } else {
                    dbData.version = Math.max(dbData.version, version);
                }

                const dbHandle = {
                    name,
                    version: dbData.version,
                    objectStoreNames: {
                        contains: (storeName) => dbData.stores.has(storeName),
                    },
                    createObjectStore(storeName, opts = {}) {
                        const storeObj = {
                            keyPath: opts.keyPath || "id",
                            rows: new Map(),
                            indexes: new Map(),
                        };
                        dbData.stores.set(storeName, storeObj);
                        return {
                            createIndex(idxName, keyPath, idxOpts) {
                                storeObj.indexes.set(idxName, { keyPath, options: idxOpts });
                            },
                        };
                    },
                    transaction(storeNames) {
                        const tx = { oncomplete: null, onerror: null, onabort: null };
                        let pendingOps = 0;
                        let failed = false;

                        function finishOp() {
                            pendingOps -= 1;
                            if (pendingOps === 0 && !failed) {
                                schedule(() => {
                                    if (typeof tx.oncomplete === "function") {
                                        tx.oncomplete();
                                    }
                                });
                            }
                        }

                        tx.objectStore = (storeName) => {
                            if (!storeNames.includes(storeName) || !dbData.stores.has(storeName)) {
                                throw new Error(`Unknown object store '${storeName}'`);
                            }
                            const storeData = dbData.stores.get(storeName);

                            function makeOp(executor, delay = 0) {
                                pendingOps += 1;
                                const opReq = { result: undefined, error: null, onsuccess: null, onerror: null };
                                schedule(() => {
                                    try {
                                        opReq.result = executor();
                                        if (typeof opReq.onsuccess === "function") {
                                            opReq.onsuccess({ target: opReq });
                                        }
                                        finishOp();
                                    } catch (err) {
                                        failed = true;
                                        opReq.error = err;
                                        if (typeof opReq.onerror === "function") {
                                            opReq.onerror({ target: opReq });
                                        }
                                        if (typeof tx.onerror === "function") {
                                            tx.onerror({ target: tx });
                                        }
                                    }
                                }, delay);
                                return opReq;
                            }

                            return {
                                put(record) {
                                    return makeOp(() => {
                                        const key = record[storeData.keyPath];
                                        storeData.rows.set(key, cloneValue(record));
                                        return key;
                                    }, writeDelayMs);
                                },
                                add(record) {
                                    return makeOp(() => {
                                        const key = record[storeData.keyPath];
                                        if (storeData.rows.has(key)) {
                                            throw new Error(`ConstraintError: duplicate key '${key}'`);
                                        }
                                        storeData.rows.set(key, cloneValue(record));
                                        return key;
                                    }, writeDelayMs);
                                },
                                get(key) {
                                    return makeOp(() => cloneValue(storeData.rows.get(key)));
                                },
                                delete(key) {
                                    return makeOp(() => {
                                        storeData.rows.delete(key);
                                    });
                                },
                                getAll() {
                                    return makeOp(() =>
                                        Array.from(storeData.rows.values(), (row) => cloneValue(row))
                                    );
                                },
                            };
                        };

                        return tx;
                    },
                    close() {},
                };

                req.result = dbHandle;
                if (needsUpgrade && typeof req.onupgradeneeded === "function") {
                    req.onupgradeneeded({ target: req });
                }
                if (typeof req.onsuccess === "function") {
                    req.onsuccess({ target: req });
                }
            });
            return req;
        },
    };
}

async function runTests() {
    // ------------------------------------------------------------------------
    // 1. Verify active browser game uses ZERO online/Supabase services
    // ------------------------------------------------------------------------
    for (const rel of [
        "index.html",
        "js/main.js",
        "js/local-storage.js",
        "js/saves-ui.js",
        "js/leaderboard.js",
    ]) {
        const src = fs.readFileSync(path.join(webDir, rel), "utf8");
        assert.equal(src.toLowerCase().includes("supabase"), false, `${rel} must not reference Supabase`);
        assert.equal(/\bfetch\s*\(/.test(src), false, `${rel} must not make remote fetch() calls`);
    }

    // ------------------------------------------------------------------------
    // 2. Real C++ WASM progress + Autosave overlap safety + simulated reload
    // ------------------------------------------------------------------------
    const fakeIdb = createFakeIndexedDB({ writeDelayMs: 12 });
    const storage1 = new LocalStorageManager({ indexedDBImpl: fakeIdb });
    await storage1.open();

    const engine1 = new DeadAirEngineAdapter({
        moduleFactory: createDeadAirModule,
        wasmBaseDir: `${path.join(webDir, "engine")}/`,
    });

    try {
        await engine1.initProductionEngine();
        engine1.newGame();
        engine1.advance();
        engine1.advance();
        const hub = engine1.advance();
        assert.equal(hub.view.phase, "investigation");

        // Rapid overlapping autosaves: Studio (0 clues) -> Studio (1 clue) -> Archive (2 clues)
        const exp0 = engine1.exportSave();
        const rec0 = buildSaveRecord({
            slotId: AUTOSAVE_SLOT_ID,
            view: hub.view,
            payload: exp0.payload,
            elapsedMs: 5000,
        }).record;

        const clue1 = engine1.inspectEvidence("invitation_bundle");
        const exp1 = engine1.exportSave();
        const rec1 = buildSaveRecord({
            slotId: AUTOSAVE_SLOT_ID,
            view: clue1.view,
            payload: exp1.payload,
            elapsedMs: 12000,
        }).record;

        engine1.travelTo("audio_archive");
        const clue2 = engine1.inspectEvidence("spliced_master_tape");
        const exp2 = engine1.exportSave();
        const rec2 = buildSaveRecord({
            slotId: AUTOSAVE_SLOT_ID,
            view: clue2.view,
            payload: exp2.payload,
            elapsedMs: 27500,
        }).record;

        // Fire all three concurrently without awaiting — latest-wins queue MUST persist rec2!
        const [r0, r1, r2] = await Promise.all([
            storage1.enqueueAutosave(rec0),
            storage1.enqueueAutosave(rec1),
            storage1.enqueueAutosave(rec2),
        ]);
        assert.equal(r0.ok && r1.ok && r2.ok, true);

        const autoNow = await storage1.getAutosave();
        assert.equal(autoNow.ok, true);
        assert.equal(autoNow.record.locationId, "audio_archive");
        assert.equal(autoNow.record.cluesCount, 2);
        assert.equal(autoNow.record.elapsedMs, 27500);

        // Save to Manual Slot 1 & Slot 2, delete Slot 2 -> autosave MUST stay untouched!
        const slot1Rec = buildSaveRecord({
            slotId: manualSlotId(1),
            view: clue2.view,
            payload: exp2.payload,
            elapsedMs: 27500,
        }).record;
        const slot2Rec = buildSaveRecord({
            slotId: manualSlotId(2),
            view: clue1.view,
            payload: exp1.payload,
            elapsedMs: 12000,
        }).record;

        assert.equal((await storage1.saveManualSlot(1, slot1Rec)).ok, true);
        assert.equal((await storage1.saveManualSlot(2, slot2Rec)).ok, true);
        assert.equal((await storage1.deleteManualSlot(2)).ok, true);

        const listed = await storage1.listManualSlots();
        assert.equal(listed.ok, true);
        assert.equal(listed.autosave.locationId, "audio_archive");
        assert.equal(listed.slots[0].record.locationId, "audio_archive");
        assert.equal(listed.slots[1].record, null);
        assert.equal(listed.slots[2].record, null);

        // Settings persistence in IndexedDB.
        assert.equal(
            (await storage1.saveSettings({ soundEnabled: false, volume: 0.25, revealIntervalMs: 190, reducedMotion: true })).ok,
            true
        );
    } finally {
        engine1.dispose();
        storage1.close();
    }

    // Simulate full browser reload: brand-new LocalStorageManager + fresh WASM engine!
    const storage2 = new LocalStorageManager({ indexedDBImpl: fakeIdb });
    const engine2 = new DeadAirEngineAdapter({
        moduleFactory: createDeadAirModule,
        wasmBaseDir: `${path.join(webDir, "engine")}/`,
    });

    let trueEndingResult;
    let deadAirResult;
    let wrongResult;
    let sixthVoiceResult;

    try {
        const loadedSettings = await storage2.loadSettings();
        assert.equal(loadedSettings.ok, true);
        assert.equal(loadedSettings.settings.soundEnabled, false);
        assert.equal(loadedSettings.settings.volume, 0.25);
        assert.equal(loadedSettings.settings.revealIntervalMs, 190);
        assert.equal(loadedSettings.settings.reducedMotion, true);

        const autoAfterReload = await storage2.getAutosave();
        assert.equal(autoAfterReload.ok, true);
        assert.ok(autoAfterReload.record);

        await engine2.initProductionEngine();
        const imported = engine2.importSave(autoAfterReload.record.payload);
        assert.equal(imported.ok, true);
        assert.equal(imported.view.currentLocation.id, "audio_archive");
        assert.equal(imported.view.evidence.length, 2);

        // Finish this restored run to The Last Broadcast!
        engine2.inspectEvidence("edit_order_slip");
        engine2.travelTo("basement");
        engine2.inspectEvidence("cctv_override_log");
        engine2.travelTo("records_office");
        engine2.inspectEvidence("sealed_case_file");
        engine2.openAccusation();
        engine2.accuse("arthur_hale");
        const fin1 = engine2.finalizeRun(82000);
        assert.equal(fin1.ok, true);
        trueEndingResult = fin1.view.finalResult;

        // Run 2: Dead Air (rushed, 15s -> NOT speedrun eligible!)
        engine2.newGame();
        engine2.advance();
        engine2.advance();
        engine2.advance();
        engine2.inspectEvidence("invitation_bundle");
        engine2.openAccusation();
        engine2.accuse("arthur_hale");
        deadAirResult = engine2.finalizeRun(15000).view.finalResult;

        // Run 3: Wrong Accusation (35s -> NOT speedrun eligible!)
        engine2.newGame();
        engine2.advance();
        engine2.advance();
        engine2.advance();
        engine2.inspectEvidence("invitation_bundle");
        engine2.inspectEvidence("burner_call_log");
        engine2.inspectEvidence("throat_scar_photo");
        engine2.travelTo("audio_archive");
        engine2.inspectEvidence("spliced_master_tape");
        engine2.inspectEvidence("edit_order_slip");
        engine2.openAccusation();
        engine2.accuse("felix_marr");
        wrongResult = engine2.finalizeRun(35000).view.finalResult;

        // Run 4: The Sixth Voice (slower 195s, highest score 1850!)
        engine2.newGame();
        engine2.advance();
        engine2.advance();
        engine2.advance();
        engine2.inspectEvidence("invitation_bundle");
        engine2.inspectEvidence("burner_call_log");
        engine2.inspectEvidence("throat_scar_photo");
        engine2.travelTo("audio_archive");
        engine2.inspectEvidence("spliced_master_tape");
        engine2.inspectEvidence("edit_order_slip");
        engine2.inspectEvidence("listener_call_ledger");
        engine2.interrogate("felix_marr");
        engine2.choose("felix_confront_order");
        engine2.advance();
        engine2.advance();
        engine2.advance();
        engine2.choose("felix_leave");
        engine2.travelTo("basement");
        engine2.inspectEvidence("cctv_override_log");
        engine2.inspectEvidence("basement_intercom_log");
        engine2.inspectEvidence("crawlspace_journal");
        engine2.interrogate("jonah_pike");
        engine2.choose("jonah_confront_cctv");
        engine2.advance();
        engine2.advance();
        engine2.choose("jonah_leave");
        engine2.travelTo("records_office");
        engine2.inspectEvidence("sealed_case_file");
        engine2.inspectEvidence("john_doe_medical_report");
        engine2.inspectEvidence("kestrel_expunged_record");
        engine2.interrogate("saira_rahman");
        engine2.choose("saira_confront_evelyn");
        engine2.advance();
        engine2.advance();
        engine2.advance();
        engine2.choose("saira_leave");
        engine2.travelTo("broadcasting_studio");
        engine2.interrogate("nora_vale");
        engine2.choose("nora_reveal_evelyn");
        engine2.advance();
        engine2.advance();
        engine2.advance();
        engine2.choose("nora_confront_sixth_voice");
        engine2.advance();
        engine2.advance();
        engine2.choose("nora_leave");
        engine2.interrogate("arthur_hale");
        engine2.choose("hale_confront_tape");
        engine2.advance();
        engine2.advance();
        engine2.choose("hale_leave");
        engine2.openAccusation();
        engine2.accuse("arthur_hale");
        sixthVoiceResult = engine2.finalizeRun(195000).view.finalResult;
    } finally {
        engine2.dispose();
    }

    // ------------------------------------------------------------------------
    // 3. Local Leaderboard storage, duplicate prevention, ranking, & backup
    // ------------------------------------------------------------------------
    assert.equal(validateNickname("Det_Vance").ok, true);
    assert.equal(validateNickname("a").ok, false);
    assert.equal(validateNickname("Bad<tag>").ok, false);

    // Incomplete run rejected
    const incCheck = buildCompletedRunRecord({
        finalResult: { ...trueEndingResult, completed: false },
        playerName: "Det_Vance",
        runId: generateLocalRunId(),
    });
    assert.equal(incCheck.ok, false);

    const runId1 = generateLocalRunId();
    const runRec1 = buildCompletedRunRecord({
        finalResult: trueEndingResult,
        playerName: "Det_Speed",
        runId: runId1,
        completedAt: "2026-12-09T08:00:00.000Z",
    }).record;
    const runRec2 = buildCompletedRunRecord({
        finalResult: deadAirResult,
        playerName: "Det_Rushed",
        runId: generateLocalRunId(),
        completedAt: "2026-12-09T08:05:00.000Z",
    }).record;
    const runRec3 = buildCompletedRunRecord({
        finalResult: wrongResult,
        playerName: "Det_Wrong",
        runId: generateLocalRunId(),
        completedAt: "2026-12-09T08:10:00.000Z",
    }).record;
    const runRec4 = buildCompletedRunRecord({
        finalResult: sixthVoiceResult,
        playerName: "Det_Thorough",
        runId: generateLocalRunId(),
        completedAt: "2026-12-09T08:15:00.000Z",
    }).record;

    const firstSave = await storage2.saveCompletedRun(runRec1);
    assert.equal(firstSave.ok, true);
    assert.equal(firstSave.duplicate, false);

    // Duplicate runId prevented!
    const dupSave = await storage2.saveCompletedRun(runRec1);
    assert.equal(dupSave.ok, true);
    assert.equal(dupSave.duplicate, true);
    assert.equal(dupSave.code, "duplicate");

    assert.equal((await storage2.saveCompletedRun(runRec2)).ok, true);
    assert.equal((await storage2.saveCompletedRun(runRec3)).ok, true);
    assert.equal((await storage2.saveCompletedRun(runRec4)).ok, true);

    // Best Detective ordering: 1850 (#1) > 1100 (#2) > 400 (#3) > 175 (#4)
    const best = await storage2.getLeaderboard(LEADERBOARD_CATEGORIES.BEST_DETECTIVE);
    assert.equal(best.ok, true);
    assert.equal(best.entries.length, 4);
    assert.equal(best.entries[0].playerName, "Det_Thorough");
    assert.equal(best.entries[0].finalScore, 1850);
    assert.equal(best.entries[1].playerName, "Det_Speed");
    assert.equal(best.entries[1].finalScore, 1100);
    assert.equal(best.entries[2].playerName, "Det_Wrong");
    assert.equal(best.entries[3].playerName, "Det_Rushed");

    // Tie-breaker test: same score -> correct accusation beats wrong accusation -> shorter time wins!
    const tieOrdered = rankBestDetective([
        { ...runRec3, runId: generateLocalRunId(), finalScore: 500, accusationCorrect: false, durationMs: 20000 },
        { ...runRec1, runId: generateLocalRunId(), finalScore: 500, accusationCorrect: true, durationMs: 60000 },
        { ...runRec1, runId: generateLocalRunId(), finalScore: 500, accusationCorrect: true, durationMs: 40000 },
    ]);
    assert.equal(tieOrdered[0].durationMs, 40000);
    assert.equal(tieOrdered[1].durationMs, 60000);
    assert.equal(tieOrdered[2].accusationCorrect, false);

    // Fastest Speedrun: excludes Dead Air (15s) & Wrong (35s), ranks Det_Speed (82s) #1 over Det_Thorough (195s) #2!
    const speed = await storage2.getLeaderboard(LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN);
    assert.equal(speed.ok, true);
    assert.equal(speed.entries.length, 2);
    assert.equal(speed.entries[0].playerName, "Det_Speed");
    assert.equal(speed.entries[0].durationMs, 82000);
    assert.equal(speed.entries[1].playerName, "Det_Thorough");
    assert.equal(speed.entries[1].durationMs, 195000);
    assert.equal(rankFastestSpeedrun([{ ...runRec1, durationMs: 0 }]).length, 0);

    // JSON Backup export & import + invalid backup rejection!
    const backup = await storage2.exportBackupJson();
    assert.equal(backup.ok, true);
    assert.equal(backup.count, 4);

    // Import into a fresh browser DB
    const freshStorage = new LocalStorageManager({ indexedDBImpl: createFakeIndexedDB() });
    const imp1 = await freshStorage.importBackupJson(backup.json);
    assert.equal(imp1.ok, true);
    assert.equal(imp1.importedCount, 4);
    assert.equal(imp1.skippedDuplicates, 0);

    // Re-importing same backup skips duplicates cleanly
    const imp2 = await freshStorage.importBackupJson(backup.json);
    assert.equal(imp2.ok, true);
    assert.equal(imp2.importedCount, 0);
    assert.equal(imp2.skippedDuplicates, 4);

    // Invalid backups rejected before touching storage
    assert.equal(parseAndValidateRunsBackup("not json").ok, false);
    assert.equal(parseAndValidateRunsBackup(JSON.stringify({ format: "wrong", runs: [] })).ok, false);
    assert.equal(
        (
            await freshStorage.importBackupJson(
                JSON.stringify({
                    format: "deadair_local_runs_v1",
                    runs: [{ ...runRec2, speedrunEligible: true }], // forged Dead Air speedrun!
                })
            )
        ).ok,
        false
    );

    // ------------------------------------------------------------------------
    // 4. Graceful degradation when IndexedDB is unavailable
    // ------------------------------------------------------------------------
    const unavailable = new LocalStorageManager({ indexedDBImpl: null });
    assert.equal(await unavailable.open(), null);
    assert.equal(unavailable.isAvailable(), false);
    assert.equal((await unavailable.getAutosave()).code, "storage_unavailable");
    assert.equal((await unavailable.saveCompletedRun(runRec1)).code, "storage_unavailable");
    assert.equal((await unavailable.getLeaderboard()).code, "storage_unavailable");

    storage2.close();
    freshStorage.close();

    console.log(
        "LOCAL STORAGE + SAVE/RELOAD + LOCAL LEADERBOARD TESTS PASS (real C++ WASM + simulated IndexedDB verified)"
    );
}

runTests().catch((err) => {
    console.error("LOCAL STORAGE TESTS FAIL:", err);
    process.exit(1);
});
