// DEAD AIR — Milestone M6 Production WebAssembly Smoke Test (Node.js).
//
// Executes the ACTUAL compiled C++ production game engine via
// Module.createProductionEngine() across all four endings, verifying:
//   * All 4 locations, 5 suspects, 14 clues, and locked conditional choices
//   * Nora Vale / Evelyn Voss identity reveal (historical evelyn_voss speaker)
//   * All 4 production endings: The Last Broadcast, The Wrong Accusation,
//     Dead Air, and The Sixth Voice
//   * Deterministic scores, speedrun eligibility, and zero secret-solution leakage
//   * Proper Embind memory cleanup via engine.delete()
//
// Run: node tools/wasm_production_smoke_test.cjs

"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");

const engineDir = path.resolve(__dirname, "../web/engine");
const createDeadAirModule = require(path.join(engineDir, "deadair.js"));

function parse(raw, label) {
    assert.equal(typeof raw, "string", `${label} must return a JSON string`);
    return JSON.parse(raw);
}

function execOk(engine, fnName, ...args) {
    const res = parse(engine[fnName](...args), `${fnName}(${args.join(", ")})`);
    assert.equal(res.ok, true, `${fnName}(${args.join(", ")}) failed: ${res.code} — ${res.message}`);
    return res;
}

function skipIntro(engine) {
    execOk(engine, "newGame");
    const v0 = parse(engine.getView(), "getView(intro)");
    assert.equal(v0.apiVersion, 1);
    assert.equal(v0.phase, "scene");
    assert.equal(v0.scene.id, "intro_arrival");
    assert.ok(v0.line.chunks.length >= 2);
    execOk(engine, "advance");
    execOk(engine, "advance");
    execOk(engine, "advance");
    const hub = parse(engine.getView(), "getView(hub)");
    assert.equal(hub.phase, "investigation");
    assert.equal(hub.currentLocation.id, "broadcasting_studio");
    assert.equal(hub.locations.length, 4);
    assert.equal(hub.availableSuspects.length, 5);
    assert.equal(engine.isAccusationAvailable(), false);
    return hub;
}

async function runTests() {
    const Module = await createDeadAirModule({
        locateFile: (file) => path.join(engineDir, file),
    });

    assert.equal(
        typeof Module.createProductionEngine,
        "function",
        "WASM module must export createProductionEngine()"
    );
    assert.equal(
        typeof Module.createPrototypeEngine,
        "function",
        "WASM module must retain createPrototypeEngine()"
    );

    // ----- Route 1: The Last Broadcast (true ending, 5 clues) ---------------
    {
        const engine = Module.createProductionEngine();
        try {
            skipIntro(engine);
            execOk(engine, "inspectEvidence", "invitation_bundle");
            assert.equal(engine.isAccusationAvailable(), true);
            execOk(engine, "travelTo", "audio_archive");
            execOk(engine, "inspectEvidence", "spliced_master_tape");
            execOk(engine, "inspectEvidence", "edit_order_slip");
            execOk(engine, "travelTo", "basement");
            execOk(engine, "inspectEvidence", "cctv_override_log");
            execOk(engine, "travelTo", "records_office");
            execOk(engine, "inspectEvidence", "sealed_case_file");

            // Secret solution must never appear in getView().
            assert.equal(engine.getView().includes("correctSuspectId"), false);

            execOk(engine, "openAccusation");
            const badTarget = parse(engine.accuse("evelyn_voss"), "accuse(evelyn_voss)");
            assert.equal(badTarget.ok, false);
            assert.equal(badTarget.code, "not_available");

            execOk(engine, "accuse", "arthur_hale");
            execOk(engine, "finalizeRun", 95000);
            const view = parse(engine.getView(), "getView(true_ending)");
            assert.equal(view.phase, "ending");
            assert.equal(view.ending.id, "the_last_broadcast");
            assert.equal(view.finalScore, 1100);
            assert.equal(view.speedrunEligible, true);
        } finally {
            engine.delete();
        }
    }

    // ----- Route 2: The Wrong Accusation (no solution leak!) ----------------
    {
        const engine = Module.createProductionEngine();
        try {
            skipIntro(engine);
            execOk(engine, "inspectEvidence", "invitation_bundle");
            execOk(engine, "inspectEvidence", "burner_call_log");
            execOk(engine, "inspectEvidence", "throat_scar_photo");
            execOk(engine, "travelTo", "audio_archive");
            execOk(engine, "inspectEvidence", "spliced_master_tape");
            execOk(engine, "inspectEvidence", "edit_order_slip");
            execOk(engine, "openAccusation");
            execOk(engine, "accuse", "nora_vale");
            execOk(engine, "finalizeRun", 42000);

            const summaryRaw = engine.getRunSummary();
            assert.equal(summaryRaw.includes("correctSuspectId"), false);
            assert.equal(summaryRaw.includes("arthur_hale"), false);
            const summary = parse(summaryRaw, "getRunSummary(wrong)");
            assert.equal(summary.endingId, "the_wrong_accusation");
            assert.equal(summary.accusationCorrect, false);
            assert.equal(summary.speedrunEligible, false);
            assert.equal(summary.finalScore, 400);
        } finally {
            engine.delete();
        }
    }

    // ----- Route 3: Dead Air (rushed accusation, not speedrun eligible) -----
    {
        const engine = Module.createProductionEngine();
        try {
            skipIntro(engine);
            execOk(engine, "inspectEvidence", "invitation_bundle");
            execOk(engine, "openAccusation");
            execOk(engine, "accuse", "arthur_hale");
            execOk(engine, "finalizeRun", 12000);

            const summary = parse(engine.getRunSummary(), "getRunSummary(dead_air)");
            assert.equal(summary.endingId, "dead_air");
            assert.equal(summary.speedrunEligible, false);
            assert.equal(summary.finalScore, 175);
        } finally {
            engine.delete();
        }
    }

    // ----- Route 4: The Sixth Voice (full 14 clues + Evelyn reveal) ---------
    {
        const engine = Module.createProductionEngine();
        try {
            skipIntro(engine);

            // Locked choice rejected by C++ before evidence is discovered.
            execOk(engine, "interrogate", "nora_vale");
            const locked = parse(engine.choose("nora_reveal_evelyn"), "locked choice");
            assert.equal(locked.ok, false);
            assert.equal(locked.code, "not_available");
            execOk(engine, "choose", "nora_leave");

            // Studio clues (3)
            execOk(engine, "inspectEvidence", "invitation_bundle");
            execOk(engine, "inspectEvidence", "burner_call_log");
            execOk(engine, "inspectEvidence", "throat_scar_photo");

            // Archive clues (3 + Felix handover)
            execOk(engine, "travelTo", "audio_archive");
            execOk(engine, "inspectEvidence", "spliced_master_tape");
            execOk(engine, "inspectEvidence", "edit_order_slip");
            execOk(engine, "inspectEvidence", "listener_call_ledger");
            execOk(engine, "interrogate", "felix_marr");
            execOk(engine, "choose", "felix_confront_order");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "choose", "felix_leave");

            // Basement clues (3 + Jonah)
            execOk(engine, "travelTo", "basement");
            execOk(engine, "inspectEvidence", "cctv_override_log");
            execOk(engine, "inspectEvidence", "basement_intercom_log");
            execOk(engine, "inspectEvidence", "crawlspace_journal");
            execOk(engine, "interrogate", "jonah_pike");
            execOk(engine, "choose", "jonah_confront_cctv");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "choose", "jonah_leave");

            // Records Office clues (3 + Dr. Saira handover)
            execOk(engine, "travelTo", "records_office");
            execOk(engine, "inspectEvidence", "sealed_case_file");
            execOk(engine, "inspectEvidence", "john_doe_medical_report");
            execOk(engine, "inspectEvidence", "kestrel_expunged_record");
            execOk(engine, "interrogate", "saira_rahman");
            execOk(engine, "choose", "saira_confront_evelyn");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "choose", "saira_leave");

            // Studio return: Nora -> Evelyn historical portrait -> Sixth Voice -> Hale
            execOk(engine, "travelTo", "broadcasting_studio");
            execOk(engine, "interrogate", "nora_vale");
            execOk(engine, "choose", "nora_reveal_evelyn");
            const flashbackView = parse(engine.getView(), "getView(evelyn_flashback)");
            assert.equal(flashbackView.line.speakerId, "evelyn_voss");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "choose", "nora_confront_sixth_voice");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "choose", "nora_leave");

            execOk(engine, "interrogate", "arthur_hale");
            execOk(engine, "choose", "hale_confront_tape");
            execOk(engine, "advance");
            execOk(engine, "advance");
            execOk(engine, "choose", "hale_leave");

            execOk(engine, "openAccusation");
            execOk(engine, "accuse", "arthur_hale");
            execOk(engine, "finalizeRun", 215000);

            const view = parse(engine.getView(), "getView(sixth_voice)");
            assert.equal(view.phase, "ending");
            assert.equal(view.ending.id, "the_sixth_voice");
            assert.equal(view.evidence.length, 14);
            assert.equal(view.finalScore, 1850);
            assert.equal(view.speedrunEligible, true);
        } finally {
            engine.delete();
        }
    }

    // ----- Route 5: WASM Save Export & Cross-Instance Restore (M7) ----------
    {
        let exportedPayload = "";
        const sourceEngine = Module.createProductionEngine();
        try {
            skipIntro(sourceEngine);
            execOk(sourceEngine, "inspectEvidence", "invitation_bundle");
            execOk(sourceEngine, "travelTo", "audio_archive");
            execOk(sourceEngine, "inspectEvidence", "spliced_master_tape");
            execOk(sourceEngine, "inspectEvidence", "edit_order_slip");
            execOk(sourceEngine, "interrogate", "felix_marr");
            execOk(sourceEngine, "choose", "felix_confront_order");
            execOk(sourceEngine, "advance"); // felix_handover

            const exp = parse(sourceEngine.exportSave(), "exportSave()");
            assert.equal(exp.ok, true);
            assert.ok(exp.payload.startsWith("DEADAIR_SAVE_V1\n"));
            assert.ok(exp.payload.includes("END_DEADAIR_SAVE"));
            exportedPayload = exp.payload;
        } finally {
            sourceEngine.delete();
        }

        // Restore into a completely fresh WASM engine instance (simulating browser reload).
        const restoredEngine = Module.createProductionEngine();
        try {
            const badImport = parse(restoredEngine.importSave("corrupted"), "importSave(bad)");
            assert.equal(badImport.ok, false);
            assert.equal(badImport.code, "invalid_argument");

            execOk(restoredEngine, "importSave", exportedPayload);
            const restoredView = parse(restoredEngine.getView(), "getView(restored)");
            assert.equal(restoredView.phase, "scene");
            assert.equal(restoredView.currentLocation.id, "audio_archive");
            assert.equal(restoredView.line.nodeId, "felix_handover");
            assert.equal(restoredView.flags.felix_admitted_hale_order, true);
            assert.equal(restoredView.evidence.length, 4);

            // Corrupt import after restore must not clobber live restored state!
            const badAfter = parse(
                restoredEngine.importSave(exportedPayload.slice(0, -10)),
                "importSave(truncated)"
            );
            assert.equal(badAfter.ok, false);
            const stillIntact = parse(restoredEngine.getView(), "getView(intact)");
            assert.equal(stillIntact.line.nodeId, "felix_handover");
            assert.equal(stillIntact.evidence.length, 4);
        } finally {
            restoredEngine.delete();
        }
    }

    console.log(
        "WASM PRODUCTION SMOKE TEST PASS (all 4 production endings + 14 clues + WASM save/restore verified)"
    );
}

runTests().catch((err) => {
    console.error("WASM PRODUCTION SMOKE TEST FAIL:", err);
    process.exit(1);
});
