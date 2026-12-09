// DEAD AIR — Node.js WebAssembly smoke test (Milestone M4).
//
// Exercises the ACTUAL compiled C++ game engine (web/engine/deadair.js + .wasm)
// through the complete M2 Felix Marr prototype sequence, including rejection
// of a locked dialogue choice before the archive clue is discovered.
//
// Run: node tools/wasm_smoke_test.cjs

"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");

const createDeadAirModule = require(path.resolve(__dirname, "../web/engine/deadair.js"));

function parseJson(raw, label) {
    assert.equal(typeof raw, "string", `${label} must return a JSON string`);
    return JSON.parse(raw);
}

async function runSmokeTest() {
    const Module = await createDeadAirModule();
    assert.equal(
        typeof Module.createPrototypeEngine,
        "function",
        "Module must expose createPrototypeEngine factory"
    );

    const engine = Module.createPrototypeEngine();
    assert.ok(engine, "createPrototypeEngine() must return a DeadAirEngine instance");

    try {
        // 1. Check initial pre-start view.
        const initialView = parseJson(engine.getView(), "initial getView()");
        assert.equal(initialView.apiVersion, 1, "apiVersion must be 1");
        assert.equal(initialView.phase, "not_started", "initial phase must be not_started");
        assert.equal(initialView.started, false, "initial started flag must be false");

        // 2. Start a new prototype investigation.
        const startRes = parseJson(engine.newGame(), "newGame()");
        assert.equal(startRes.ok, true, `newGame() failed: ${startRes.message}`);
        assert.equal(startRes.code, "ok");

        // 3. Verify intro scene in Broadcasting Studio.
        const introView = parseJson(engine.getView(), "intro getView()");
        assert.equal(introView.apiVersion, 1);
        assert.equal(introView.started, true);
        assert.equal(introView.phase, "scene");
        assert.equal(introView.currentLocation.id, "broadcasting_studio");
        assert.equal(introView.scene.id, "prototype_intro");
        assert.equal(introView.canAdvance, true);
        assert.ok(Array.isArray(introView.line.chunks) && introView.line.chunks.length > 0);

        // 4. Advance from intro into Investigation phase.
        const advIntro = parseJson(engine.advance(), "advance() out of intro");
        assert.equal(advIntro.ok, true);
        const hubView = parseJson(engine.getView(), "hub getView()");
        assert.equal(hubView.phase, "investigation");
        assert.equal(hubView.currentLocation.id, "broadcasting_studio");

        // 5. Negative test: interrogate Felix BEFORE finding the clue and verify
        //    that confront_17_seconds is hidden AND rejected by C++.
        const earlyTalk = parseJson(engine.interrogate("felix_marr"), "early interrogate()");
        assert.equal(earlyTalk.ok, true);

        const earlyTalkView = parseJson(engine.getView(), "early talk getView()");
        assert.equal(earlyTalkView.phase, "scene");
        assert.equal(
            earlyTalkView.choices.some((c) => c.id === "confront_17_seconds"),
            false,
            "confront_17_seconds must NOT appear before discovering recording_gap_17s"
        );

        const lockedAttempt = parseJson(
            engine.choose("confront_17_seconds"),
            "choose locked confront_17_seconds"
        );
        assert.equal(lockedAttempt.ok, false, "C++ must reject locked choice");
        assert.equal(lockedAttempt.code, "not_available");

        const leaveEarly = parseJson(engine.choose("end_conversation"), "choose end_conversation");
        assert.equal(leaveEarly.ok, true);

        // 6. Travel to Audio Archive.
        const toArchive = parseJson(engine.travelTo("audio_archive"), "travelTo(audio_archive)");
        assert.equal(toArchive.ok, true);
        const archiveView = parseJson(engine.getView(), "archive getView()");
        assert.equal(archiveView.currentLocation.id, "audio_archive");

        // 7. Inspect recording_gap_17s and verify discovery (plus duplicate guard).
        const inspectRes = parseJson(
            engine.inspectEvidence("recording_gap_17s"),
            "inspectEvidence(recording_gap_17s)"
        );
        assert.equal(inspectRes.ok, true);

        const dupInspect = parseJson(
            engine.inspectEvidence("recording_gap_17s"),
            "duplicate inspectEvidence()"
        );
        assert.equal(dupInspect.ok, false);
        assert.equal(dupInspect.code, "duplicate_id");

        const afterClueView = parseJson(engine.getView(), "after clue getView()");
        assert.equal(afterClueView.evidence.length, 1);
        assert.equal(afterClueView.evidence[0].id, "recording_gap_17s");

        // 8. Return to Broadcasting Studio.
        const backStudio = parseJson(
            engine.travelTo("broadcasting_studio"),
            "travelTo(broadcasting_studio)"
        );
        assert.equal(backStudio.ok, true);

        // 9. Interrogate Felix Marr — confront_17_seconds must now be unlocked.
        const talkAgain = parseJson(engine.interrogate("felix_marr"), "interrogate(felix_marr)");
        assert.equal(talkAgain.ok, true);

        const unlockedView = parseJson(engine.getView(), "unlocked talk getView()");
        const confrontChoice = unlockedView.choices.find((c) => c.id === "confront_17_seconds");
        assert.ok(confrontChoice, "confront_17_seconds must unlock after discovering clue");
        assert.equal(confrontChoice.unlockedByClue, true);

        // 10. Select unlocked confrontation choice and advance through Felix's reply.
        const chooseConfront = parseJson(
            engine.choose("confront_17_seconds"),
            "choose(confront_17_seconds)"
        );
        assert.equal(chooseConfront.ok, true);

        const replyView = parseJson(engine.getView(), "confront reply getView()");
        assert.equal(replyView.line.nodeId, "felix_gap_reply");
        assert.match(replyView.line.text, /17 seconds of audio/);
        assert.equal(replyView.flags.confronted_felix_gap, true);
        assert.equal(replyView.flags.felix_admitted_17s_edit, true);

        const advFollowup = parseJson(engine.advance(), "advance() to followup");
        assert.equal(advFollowup.ok, true);
        const advDone = parseJson(engine.advance(), "advance() back to investigation");
        assert.equal(advDone.ok, true);

        const finalView = parseJson(engine.getView(), "final getView()");
        assert.equal(finalView.phase, "investigation");
        assert.equal(finalView.flags.prototype_confrontation_done, true);
        assert.equal(finalView.evidence.length, 1);
        assert.equal(engine.isAccusationAvailable(), false);

        // Verify no hidden solution fields leak in view or run summary JSON.
        const rawView = engine.getView();
        const rawSummary = engine.getRunSummary();
        assert.equal(rawView.includes("correctSuspectId"), false);
        assert.equal(rawSummary.includes("correctSuspectId"), false);
        parseJson(rawSummary, "getRunSummary()");

        console.log(
            `WASM SMOKE TEST PASS (engine v${engine.getVersion()}, apiVersion=${finalView.apiVersion})`
        );
    } finally {
        // Release the C++ GameManager instance explicitly via Embind delete().
        engine.delete();
    }
}

runSmokeTest().catch((err) => {
    console.error("WASM SMOKE TEST FAIL:", err);
    process.exit(1);
});
