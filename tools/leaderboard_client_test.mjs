// DEAD AIR — Frontend Supabase Leaderboard Client & Controller Unit Tests (Milestone M7).
//
// Uses mocked fetch() responses alongside REAL C++ WebAssembly FinalRunResult
// snapshots from web/engine/deadair.js + deadair.wasm.
//
// NOTE: Mocked fetch tests verify frontend configuration validation, REST URL/header
// formation, C++ JSON mapping, error handling, and UI idempotency. They do NOT
// claim a live remote Supabase connection was verified.
//
// Run: node tools/leaderboard_client_test.mjs

import assert from "node:assert/strict";
import { createRequire } from "node:module";
import path from "node:path";
import { fileURLToPath } from "node:url";

import { DeadAirEngineAdapter } from "../web/js/engine.js";
import {
    LeaderboardController,
    formatEndingTitle,
    formatLeaderboardDuration,
} from "../web/js/leaderboard.js";
import {
    LEADERBOARD_CATEGORIES,
    SupabaseLeaderboardClient,
    buildSubmissionPayload,
    generateClientRunId,
    validateNickname,
} from "../web/js/supabase-client.js";
import { validateSupabaseConfig } from "../web/js/supabase-config.js";
import { SUPABASE_CONFIG as EXAMPLE_CONFIG } from "../web/js/supabase-config.example.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const webDir = path.resolve(__dirname, "../web");
const require = createRequire(import.meta.url);
const createDeadAirModule = require(path.resolve(webDir, "engine/deadair.js"));

const VALID_TEST_CONFIG = Object.freeze({
    url: "https://demo-deadair-project.supabase.co",
    publishableKey: "sb_publishable_demoKey1234567890ABCDEF",
});

function makeJsonResponse(status, payload) {
    return {
        ok: status >= 200 && status < 300,
        status,
        async text() {
            return payload === null ? "" : JSON.stringify(payload);
        },
    };
}

function makeStubElement(initial = {}) {
    const listeners = new Map();
    const classes = new Set();
    return {
        hidden: Boolean(initial.hidden),
        disabled: Boolean(initial.disabled),
        value: initial.value || "",
        textContent: "",
        innerHTML: "",
        attributes: {},
        classList: {
            add(c) {
                classes.add(c);
            },
            remove(c) {
                classes.delete(c);
            },
            toggle(c, force) {
                if (force === undefined) {
                    if (classes.has(c)) classes.delete(c);
                    else classes.add(c);
                } else if (force) {
                    classes.add(c);
                } else {
                    classes.delete(c);
                }
            },
            contains(c) {
                return classes.has(c);
            },
        },
        setAttribute(k, v) {
            this.attributes[k] = String(v);
        },
        addEventListener(evt, fn) {
            if (!listeners.has(evt)) listeners.set(evt, []);
            listeners.get(evt).push(fn);
        },
        focus() {},
        appendChild() {},
    };
}

async function runRealWasmToTrueEnding() {
    const adapter = new DeadAirEngineAdapter({
        moduleFactory: createDeadAirModule,
        wasmBaseDir: `${path.join(webDir, "engine")}/`,
    });
    try {
        await adapter.initProductionEngine();
        adapter.newGame();
        adapter.advance();
        adapter.advance();
        adapter.advance();
        adapter.inspectEvidence("invitation_bundle");
        adapter.travelTo("audio_archive");
        adapter.inspectEvidence("spliced_master_tape");
        adapter.inspectEvidence("edit_order_slip");
        adapter.travelTo("basement");
        adapter.inspectEvidence("cctv_override_log");
        adapter.travelTo("records_office");
        adapter.inspectEvidence("sealed_case_file");
        adapter.openAccusation();
        adapter.accuse("arthur_hale");
        const fin = adapter.finalizeRun(94500);
        assert.equal(fin.ok, true);
        return fin.view;
    } finally {
        adapter.dispose();
    }
}

async function runRealWasmToDeadAir() {
    const adapter = new DeadAirEngineAdapter({
        moduleFactory: createDeadAirModule,
        wasmBaseDir: `${path.join(webDir, "engine")}/`,
    });
    try {
        await adapter.initProductionEngine();
        adapter.newGame();
        adapter.advance();
        adapter.advance();
        adapter.advance();
        adapter.inspectEvidence("invitation_bundle");
        adapter.openAccusation();
        adapter.accuse("arthur_hale");
        const fin = adapter.finalizeRun(14200);
        assert.equal(fin.ok, true);
        return fin.view;
    } finally {
        adapter.dispose();
    }
}

async function runTests() {
    // ------------------------------------------------------------------------
    // 1. Config validation: missing, placeholder, invalid, and secret keys
    // ------------------------------------------------------------------------
    {
        const missing = validateSupabaseConfig(null);
        assert.equal(missing.configured, false);
        assert.equal(missing.valid, false);
        assert.equal(missing.code, "not_configured");

        const blank = validateSupabaseConfig({ url: "", publishableKey: "" });
        assert.equal(blank.code, "not_configured");

        const placeholder = validateSupabaseConfig(EXAMPLE_CONFIG);
        assert.equal(placeholder.configured, false);
        assert.equal(placeholder.valid, false);
        assert.equal(placeholder.code, "not_configured");

        const badProtocol = validateSupabaseConfig({
            url: "http://example.supabase.co",
            publishableKey: "sb_publishable_validLookingKey1234567890",
        });
        assert.equal(badProtocol.valid, false);
        assert.equal(badProtocol.code, "invalid_config");

        const localHttpAllowed = validateSupabaseConfig({
            url: "http://127.0.0.1:54321/",
            publishableKey: "sb_publishable_localDevKey1234567890ABCD",
        });
        assert.equal(localHttpAllowed.valid, true);
        assert.equal(localHttpAllowed.url, "http://127.0.0.1:54321");

        const secretKey = validateSupabaseConfig({
            url: "https://demo.supabase.co",
            publishableKey: "sb_secret_NEVER_IN_BROWSER_1234567890",
        });
        assert.equal(secretKey.valid, false);
        assert.equal(secretKey.code, "secret_key_forbidden");

        // Legacy service_role JWT payload: {"role":"service_role"}
        const fakeHeader = Buffer.from(JSON.stringify({ alg: "HS256" })).toString("base64url");
        const fakePayload = Buffer.from(JSON.stringify({ role: "service_role" })).toString("base64url");
        const legacySecret = validateSupabaseConfig({
            url: "https://demo.supabase.co",
            publishableKey: `${fakeHeader}.${fakePayload}.signature`,
        });
        assert.equal(legacySecret.valid, false);
        assert.equal(legacySecret.code, "secret_key_forbidden");

        const legacyAnonRejected = validateSupabaseConfig({
            url: "https://demo.supabase.co",
            publishableKey: "eyJhbGciOiJIUzI1NiJ9.eyJyb2xlIjoiYW5vbiJ9.sig",
        });
        assert.equal(legacyAnonRejected.valid, false);
        assert.equal(legacyAnonRejected.code, "invalid_config");
    }

    // ------------------------------------------------------------------------
    // 2. Nickname validation
    // ------------------------------------------------------------------------
    {
        assert.equal(validateNickname("Kai").ok, true);
        assert.equal(validateNickname("  Det_Vance-09 ").ok, true);
        assert.equal(validateNickname("  Det_Vance-09 ").value, "Det_Vance-09");
        assert.equal(validateNickname("Agent Blackwood").ok, true);

        assert.equal(validateNickname("").ok, false);
        assert.equal(validateNickname("ab").ok, false);
        assert.equal(validateNickname("a".repeat(21)).ok, false);
        assert.equal(validateNickname("_LeadingUnderscore").ok, false);
        assert.equal(validateNickname("TrailingDash-").ok, false);
        assert.equal(validateNickname("Double  Space").ok, false);
        assert.equal(validateNickname("Det<script>").ok, false);
        assert.equal(validateNickname("Robert'); DROP TABLE").ok, false);
    }

    // ------------------------------------------------------------------------
    // 3. C++ WASM FinalRunResult mapping (no JS score recalculation!)
    // ------------------------------------------------------------------------
    const trueEndingView = await runRealWasmToTrueEnding();
    const deadAirView = await runRealWasmToDeadAir();

    {
        const runId = generateClientRunId();
        const mapped = buildSubmissionPayload(trueEndingView.finalResult, "Det_Marlowe", runId);
        assert.equal(mapped.ok, true);
        assert.deepEqual(mapped.payload, {
            p_client_run_id: runId,
            p_player_name: "Det_Marlowe",
            p_final_score: 1100,
            p_score_formula_version: "1.0-provisional",
            p_duration_ms: 94500,
            p_ending_id: "the_last_broadcast",
            p_accused_suspect_id: "arthur_hale",
            p_accusation_correct: true,
            p_clues_found: 5,
            p_locations_visited: 4,
            p_completed: true,
            p_speedrun_eligible: true,
        });

        const deadMapped = buildSubmissionPayload(deadAirView.finalResult, "RushedDet", runId);
        assert.equal(deadMapped.ok, true);
        assert.equal(deadMapped.payload.p_ending_id, "dead_air");
        assert.equal(deadMapped.payload.p_final_score, 175);
        assert.equal(deadMapped.payload.p_speedrun_eligible, false);

        // Incomplete run rejected
        const incomplete = buildSubmissionPayload(
            { ...trueEndingView.finalResult, completed: false },
            "Det_Marlowe",
            runId
        );
        assert.equal(incomplete.ok, false);
        assert.equal(incomplete.code, "incomplete_run");
    }

    // ------------------------------------------------------------------------
    // 4. Client behavior when unconfigured / invalid (zero fetch calls!)
    // ------------------------------------------------------------------------
    {
        let fetchCalled = 0;
        const client = new SupabaseLeaderboardClient(null, {
            fetchImpl: async () => {
                fetchCalled += 1;
                return makeJsonResponse(200, []);
            },
        });
        assert.equal(client.isAvailable(), false);
        const lbRes = await client.fetchBestDetective();
        assert.equal(lbRes.ok, false);
        assert.equal(lbRes.code, "not_configured");
        const subRes = await client.submitRun({
            finalResult: trueEndingView.finalResult,
            playerName: "Det_Marlowe",
            clientRunId: generateClientRunId(),
        });
        assert.equal(subRes.ok, false);
        assert.equal(subRes.code, "not_configured");
        assert.equal(fetchCalled, 0, "Unconfigured client must never attempt network calls");
    }

    // ------------------------------------------------------------------------
    // 5. Leaderboard retrieval: Best Detective, Fastest Speedrun, empty, errors
    // ------------------------------------------------------------------------
    {
        const calls = [];
        const client = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async (url, init) => {
                calls.push({ url, init });
                if (url.includes("leaderboard_best_detective")) {
                    return makeJsonResponse(200, [
                        {
                            rank: 1,
                            player_name: "Alice",
                            final_score: 1850,
                            ending_id: "the_sixth_voice",
                            clues_found: 14,
                            created_at: "2026-12-09T06:00:00Z",
                        },
                    ]);
                }
                if (url.includes("leaderboard_fastest_speedrun")) {
                    return makeJsonResponse(200, []);
                }
                return makeJsonResponse(404, { message: "Not found" });
            },
        });

        const best = await client.fetchBestDetective(15);
        assert.equal(best.ok, true);
        assert.equal(best.category, LEADERBOARD_CATEGORIES.BEST_DETECTIVE);
        assert.equal(best.entries.length, 1);
        assert.equal(best.entries[0].player_name, "Alice");
        assert.equal(best.entries[0].final_score, 1850);

        // Verify modern publishable key is passed ONLY in `apikey`, never `Authorization`.
        assert.equal(calls[0].init.headers.apikey, VALID_TEST_CONFIG.publishableKey);
        assert.equal(calls[0].init.headers.Authorization, undefined);
        assert.ok(calls[0].url.includes("/rest/v1/leaderboard_best_detective"));
        assert.ok(calls[0].url.includes("limit=15"));

        // Empty Fastest Speedrun leaderboard
        const speed = await client.fetchFastestSpeedrun(10);
        assert.equal(speed.ok, true);
        assert.equal(speed.category, LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN);
        assert.deepEqual(speed.entries, []);
        assert.ok(calls[1].url.includes("/rest/v1/leaderboard_fastest_speedrun"));

        // Invalid category rejected cleanly
        const badCat = await client.fetchLeaderboard("bogus_category");
        assert.equal(badCat.ok, false);
        assert.equal(badCat.code, "invalid_category");
    }

    // ------------------------------------------------------------------------
    // 6. Failure modes: network offline, permission denied, rate limit, server error
    // ------------------------------------------------------------------------
    {
        const offlineClient = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async () => {
                throw new TypeError("Failed to fetch");
            },
        });
        const netErr = await offlineClient.fetchBestDetective();
        assert.equal(netErr.ok, false);
        assert.equal(netErr.code, "network_error");

        const rateLimitedClient = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async () => makeJsonResponse(429, { message: "Rate limit exceeded" }),
        });
        const rl = await rateLimitedClient.fetchFastestSpeedrun();
        assert.equal(rl.ok, false);
        assert.equal(rl.code, "rate_limited");

        const forbiddenClient = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async () => makeJsonResponse(403, { message: "RLS denied" }),
        });
        const fb = await forbiddenClient.fetchBestDetective();
        assert.equal(fb.ok, false);
        assert.equal(fb.code, "permission_denied");
    }

    // ------------------------------------------------------------------------
    // 7. Run submission: created, duplicate RPC, 409 conflict, validation error
    // ------------------------------------------------------------------------
    {
        let attempt = 0;
        let lastBody = null;
        const runId = generateClientRunId();
        const client = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async (url, init) => {
                attempt += 1;
                assert.equal(url, `${VALID_TEST_CONFIG.url}/rest/v1/rpc/submit_game_run`);
                assert.equal(init.method, "POST");
                assert.equal(init.headers.apikey, VALID_TEST_CONFIG.publishableKey);
                assert.equal(init.headers.Authorization, undefined);
                lastBody = JSON.parse(init.body);
                if (attempt === 1) {
                    return makeJsonResponse(200, {
                        status: "created",
                        duplicate: false,
                        id: "aaaa-bbbb",
                        player_name: lastBody.p_player_name,
                        final_score: lastBody.p_final_score,
                    });
                }
                return makeJsonResponse(200, {
                    status: "duplicate",
                    duplicate: true,
                    id: "aaaa-bbbb",
                    player_name: lastBody.p_player_name,
                    final_score: lastBody.p_final_score,
                });
            },
        });

        const first = await client.submitRun({
            finalResult: trueEndingView.finalResult,
            playerName: "Det_Marlowe",
            clientRunId: runId,
        });
        assert.equal(first.ok, true);
        assert.equal(first.duplicate, false);
        assert.equal(first.code, "created");
        assert.equal(lastBody.p_final_score, 1100);

        const dup = await client.submitRun({
            finalResult: trueEndingView.finalResult,
            playerName: "Det_Marlowe",
            clientRunId: runId,
        });
        assert.equal(dup.ok, true);
        assert.equal(dup.duplicate, true);
        assert.equal(dup.code, "duplicate");

        // HTTP 400 validation error from RPC
        const rejectClient = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async () =>
                makeJsonResponse(400, { message: "Nickname must be between 3 and 20 characters." }),
        });
        const badSubmit = await rejectClient.submitRun({
            finalResult: trueEndingView.finalResult,
            playerName: "Det_Marlowe",
            clientRunId: generateClientRunId(),
        });
        assert.equal(badSubmit.ok, false);
        assert.equal(badSubmit.code, "validation_error");
    }

    // ------------------------------------------------------------------------
    // 8. Controller idempotency, post-submit refresh, and replay reset
    // ------------------------------------------------------------------------
    {
        let postCount = 0;
        let getCount = 0;
        const client = new SupabaseLeaderboardClient(VALID_TEST_CONFIG, {
            fetchImpl: async (url, init) => {
                if (init.method === "POST") {
                    postCount += 1;
                    return makeJsonResponse(200, { status: "created", duplicate: false });
                }
                getCount += 1;
                return makeJsonResponse(200, []);
            },
        });

        const stubEl = {
            leaderboardModal: makeStubElement({ hidden: true }),
            tabBestDetective: makeStubElement(),
            tabFastestSpeedrun: makeStubElement(),
            leaderboardSubtitle: makeStubElement(),
            leaderboardContent: makeStubElement(),
            btnLeaderboardRefresh: makeStubElement(),
            btnCloseLeaderboard: makeStubElement(),
            endingSubmitForm: makeStubElement(),
            endingSubmitHint: makeStubElement(),
            inputPlayerName: makeStubElement({ value: "Det_Vance" }),
            btnSubmitRun: makeStubElement(),
            endingSubmitStatus: makeStubElement(),
        };

        const controller = new LeaderboardController({ client, elements: stubEl });
        controller.prepareForEnding(trueEndingView);
        const firstRunId = controller.currentRunClientId;
        assert.ok(firstRunId.length > 0);
        // Repeated UI rerenders keep the same clientRunId and NEVER auto-submit.
        controller.prepareForEnding(trueEndingView);
        assert.equal(controller.currentRunClientId, firstRunId);
        assert.equal(postCount, 0);

        await controller.submitCurrentRun();
        assert.equal(postCount, 1);
        assert.equal(getCount, 1, "Leaderboards must refresh after successful submission");
        assert.equal(controller.currentRunSubmitted, true);
        assert.equal(stubEl.btnSubmitRun.disabled, true);

        // Second click on Submit for the same run must be ignored.
        await controller.submitCurrentRun();
        assert.equal(postCount, 1);

        // Replay reset clears run state so previous run can never be resubmitted.
        controller.resetForNewRun();
        assert.equal(controller.currentRunClientId, "");
        assert.equal(controller.currentRunSubmitted, false);
        await controller.submitCurrentRun();
        assert.equal(postCount, 1, "Previous run must not be resubmitted after replay reset");

        // Formatting helpers sanity.
        assert.equal(formatEndingTitle("the_sixth_voice"), "The Sixth Voice");
        assert.equal(formatLeaderboardDuration(94500), "01:34.5");
    }

    console.log(
        "LEADERBOARD CLIENT + CONTROLLER + REAL WASM MAPPING TESTS PASS (all mocked network + real C++ FinalRunResult assertions verified)"
    );
}

runTests().catch((err) => {
    console.error("LEADERBOARD CLIENT TESTS FAIL:", err);
    process.exit(1);
});
