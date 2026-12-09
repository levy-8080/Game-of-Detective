// DEAD AIR — Milestone M5 JS presentation-module integration test against the
// ACTUAL compiled WebAssembly C++ engine (web/engine/deadair.js + deadair.wasm).
//
// Verifies DeadAirEngineAdapter, DialogueController (~4-word C++ chunks,
// skip-to-end, no duplicate reveals/blips), TransitionController trigger rules
// (2000ms hold on location change, no trigger on ordinary dialogue advances),
// and the central asset manifest against real files on disk.
//
// Run: node tools/web_modules_test.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import { createRequire } from "node:module";
import path from "node:path";
import { fileURLToPath } from "node:url";

import {
    BACKGROUNDS,
    CHARACTER_PORTRAITS,
    FALLBACK_BACKGROUND,
    FALLBACK_PORTRAIT,
    resolveBackgroundUrl,
    resolvePortraitUrl,
} from "../web/js/assets.js";
import { DialogueController } from "../web/js/dialogue.js";
import { DeadAirEngineAdapter } from "../web/js/engine.js";
import { BLACK_HOLD_MS, shouldTriggerSceneTransition } from "../web/js/transitions.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const webDir = path.resolve(__dirname, "../web");
const require = createRequire(import.meta.url);
const createDeadAirModule = require(path.resolve(webDir, "engine/deadair.js"));

function assertLocalAssetExists(relUrl) {
    const clean = relUrl.replace(/^\.\//, "");
    const abs = path.join(webDir, clean);
    assert.ok(fs.existsSync(abs), `Asset file missing on disk: ${abs}`);
    assert.ok(fs.statSync(abs).size > 0, `Asset file is empty: ${abs}`);
}

async function runTests() {
    // 1. Asset manifest & fallback verification.
    assertLocalAssetExists(FALLBACK_BACKGROUND);
    assertLocalAssetExists(FALLBACK_PORTRAIT);
    for (const url of Object.values(BACKGROUNDS)) {
        assertLocalAssetExists(url);
    }
    for (const url of Object.values(CHARACTER_PORTRAITS)) {
        assertLocalAssetExists(url);
    }
    assert.equal(resolveBackgroundUrl("bg_station_exterior"), BACKGROUNDS.bg_station_exterior);
    assert.equal(resolveBackgroundUrl("bg_broadcasting_studio"), BACKGROUNDS.bg_broadcasting_studio);
    assert.equal(resolveBackgroundUrl("bg_basement"), BACKGROUNDS.bg_basement);
    assert.equal(resolveBackgroundUrl("bg_records_office"), BACKGROUNDS.bg_records_office);
    assert.equal(resolveBackgroundUrl("unknown_bg"), FALLBACK_BACKGROUND);
    assert.equal(resolvePortraitUrl("felix_marr", "nervous"), CHARACTER_PORTRAITS["felix_marr:nervous"]);
    assert.equal(resolvePortraitUrl("nora_vale", "calm"), CHARACTER_PORTRAITS["nora_vale:calm"]);
    assert.equal(resolvePortraitUrl("evelyn_voss", "normal"), CHARACTER_PORTRAITS["evelyn_voss:normal"]);
    assert.equal(resolvePortraitUrl("arthur_hale", "angry"), CHARACTER_PORTRAITS["arthur_hale:angry"]);
    assert.equal(resolvePortraitUrl("unknown_char"), FALLBACK_PORTRAIT);
    assert.equal(resolvePortraitUrl(""), null);
    assert.equal(BLACK_HOLD_MS, 2000, "Scene transition black hold must remain 2000 ms");

    // 2. Real WASM engine adapter + full prototype sequence.
    const adapter = new DeadAirEngineAdapter({
        moduleFactory: createDeadAirModule,
        wasmBaseDir: `${path.join(webDir, "engine")}/`,
    });

    try {
        // Double init releases old handle cleanly.
        await adapter.initPrototypeEngine();
        const preView = await adapter.initPrototypeEngine();
        assert.equal(preView.phase, "not_started");
        assert.equal(adapter.isReady(), true);

        const startRes = adapter.newGame();
        assert.equal(startRes.ok, true);
        const introView = startRes.view;
        assert.equal(introView.phase, "scene");
        assert.equal(introView.currentLocation.id, "broadcasting_studio");
        assert.ok(introView.line.chunks.length >= 2);

        // 3. DialogueController: ~4-word C++ chunks, blip per chunk, skip, no dupes.
        const settingsStub = { getAll: () => ({ revealIntervalMs: 15 }) };
        let blipCount = 0;
        const audioSpy = {
            playDialogueBlip: () => {
                blipCount += 1;
            },
        };
        let lastText = "";
        let completedCount = 0;
        const dialogue = new DialogueController({
            settings: settingsStub,
            audio: audioSpy,
            onTextUpdate: (t) => {
                lastText = t;
            },
            onComplete: () => {
                completedCount += 1;
            },
        });

        assert.equal(dialogue.presentLine(introView.scene.id, introView.line), true);
        assert.equal(dialogue.isRevealing(), true);
        assert.equal(lastText, introView.line.chunks[0]);
        assert.equal(blipCount, 1, "First chunk triggers exactly one blip");

        // Re-presenting the identical line must NOT restart reveal or double-beep.
        assert.equal(dialogue.presentLine(introView.scene.id, introView.line), false);
        assert.equal(blipCount, 1);

        // Instant skip completes text immediately without extra blips.
        assert.equal(dialogue.skipToEnd(), true);
        assert.equal(dialogue.isRevealing(), false);
        assert.equal(lastText, introView.line.text);
        assert.equal(completedCount, 1);
        assert.equal(blipCount, 1);

        // 4. Advance into investigation (same room -> no 2-second scene transition).
        const hubRes = adapter.advance();
        assert.equal(hubRes.ok, true);
        assert.equal(shouldTriggerSceneTransition(introView, hubRes.view), false);
        assert.equal(hubRes.view.phase, "investigation");

        // 5. Interrogate Felix before clue -> confront_17_seconds locked & rejected by C++.
        const earlyTalk = adapter.interrogate("felix_marr");
        assert.equal(earlyTalk.ok, true);
        assert.equal(shouldTriggerSceneTransition(hubRes.view, earlyTalk.view), false);
        assert.equal(
            earlyTalk.view.choices.some((c) => c.id === "confront_17_seconds"),
            false
        );
        const lockedAttempt = adapter.choose("confront_17_seconds");
        assert.equal(lockedAttempt.ok, false);
        assert.equal(lockedAttempt.code, "not_available");

        const leftEarly = adapter.choose("end_conversation");
        assert.equal(leftEarly.ok, true);

        // 6. Travel to Audio Archive -> MUST trigger 2-second scene transition!
        const toArchive = adapter.travelTo("audio_archive");
        assert.equal(toArchive.ok, true);
        assert.equal(shouldTriggerSceneTransition(leftEarly.view, toArchive.view), true);

        // 7. Inspect recording_gap_17s -> same room -> NO scene transition!
        const inspected = adapter.inspectEvidence("recording_gap_17s");
        assert.equal(inspected.ok, true);
        assert.equal(shouldTriggerSceneTransition(toArchive.view, inspected.view), false);
        assert.equal(inspected.view.evidence.length, 1);
        assert.equal(inspected.view.evidence[0].id, "recording_gap_17s");

        // 8. Return to Broadcasting Studio -> MUST trigger 2-second scene transition!
        const toStudio = adapter.travelTo("broadcasting_studio");
        assert.equal(toStudio.ok, true);
        assert.equal(shouldTriggerSceneTransition(inspected.view, toStudio.view), true);

        // 9. Interrogate Felix -> confront_17_seconds unlocked -> choose -> verify reply!
        const talkAgain = adapter.interrogate("felix_marr");
        assert.equal(talkAgain.ok, true);
        assert.equal(
            talkAgain.view.choices.some((c) => c.id === "confront_17_seconds" && c.unlockedByClue),
            true
        );

        const confronted = adapter.choose("confront_17_seconds");
        assert.equal(confronted.ok, true);
        assert.equal(confronted.view.line.nodeId, "felix_gap_reply");
        assert.equal(confronted.view.flags.confronted_felix_gap, true);

        // Let DialogueController reveal all chunks via timer on Felix's response.
        dialogue.reset();
        blipCount = 0;
        completedCount = 0;
        dialogue.presentLine(confronted.view.scene.id, confronted.view.line);
        await new Promise((r) => setTimeout(r, 250));
        assert.equal(dialogue.isRevealing(), false);
        assert.equal(completedCount, 1);
        assert.equal(lastText, confronted.view.line.text);
        assert.equal(
            blipCount,
            confronted.view.line.chunks.length,
            "Exactly one blip per revealed C++ dialogue chunk"
        );

        assert.equal(adapter.advance().ok, true);
        const done = adapter.advance();
        assert.equal(done.ok, true);
        assert.equal(done.view.phase, "investigation");
        assert.equal(done.view.flags.prototype_confrontation_done, true);

        // 10. Production engine adapter: verify initProductionEngine(), 4 locations,
        //     5 suspects, accusation flow, and ending transition rule.
        const prodPre = await adapter.initProductionEngine();
        assert.equal(prodPre.phase, "not_started");
        const prodStart = adapter.newGame();
        assert.equal(prodStart.ok, true);
        assert.equal(prodStart.view.scene.id, "intro_arrival");
        assert.equal(prodStart.view.scene.background, "bg_station_exterior");
        assert.equal(adapter.advance().ok, true);
        const lastIntro = adapter.advance();
        assert.equal(lastIntro.ok, true);
        const prodHub = adapter.advance();
        assert.equal(prodHub.ok, true);
        assert.equal(shouldTriggerSceneTransition(lastIntro.view, prodHub.view), true);
        assert.equal(prodHub.view.phase, "investigation");
        assert.equal(prodHub.view.locations.length, 4);
        assert.equal(prodHub.view.availableSuspects.length, 5);
        assert.equal(prodHub.view.accusationAvailable, false);

        const firstClue = adapter.inspectEvidence("invitation_bundle");
        assert.equal(firstClue.ok, true);
        assert.equal(firstClue.view.accusationAvailable, true);
        const openedAcc = adapter.openAccusation();
        assert.equal(openedAcc.ok, true);
        assert.equal(openedAcc.view.phase, "accusation");
        const accused = adapter.accuse("arthur_hale");
        assert.equal(accused.ok, true);
        assert.equal(accused.view.phase, "ending");
        assert.equal(shouldTriggerSceneTransition(openedAcc.view, accused.view), true);
        const fin = adapter.finalizeRun(18000);
        assert.equal(fin.ok, true);
        assert.equal(fin.view.ending.id, "dead_air");
        assert.equal(fin.view.speedrunEligible, false);

        console.log(
            `WEB MODULES + WASM INTEGRATION PASS (${confronted.view.line.chunks.length} chunks verified, production + prototype ok, engine v${adapter.getVersion()})`
        );
    } finally {
        adapter.dispose();
        assert.equal(adapter.isReady(), false);
    }
}

runTests().catch((err) => {
    console.error("WEB MODULES INTEGRATION FAIL:", err);
    process.exit(1);
});
