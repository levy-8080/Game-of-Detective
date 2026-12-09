// DEAD AIR — Vanilla JavaScript Supabase REST client (Milestone M7).
//
// Communicates directly with Supabase PostgREST using fetch() and modern
// publishable keys (sent via the `apikey` header, NEVER Authorization Bearer).
//
// Architectural rules:
//   * NEVER recalculates detective score or speedrun eligibility in JavaScript.
//   * Always maps fields directly from the authoritative C++ FinalRunResult JSON.
//   * Gracefully handles missing/invalid config, offline networks, HTTP errors,
//     rate limits, and duplicate submissions via client_run_id.

import { validateSupabaseConfig } from "./supabase-config.js";

export const LEADERBOARD_CATEGORIES = Object.freeze({
    BEST_DETECTIVE: "best_detective",
    FASTEST_SPEEDRUN: "fastest_speedrun",
});

const CATEGORY_VIEWS = Object.freeze({
    best_detective: {
        view: "leaderboard_best_detective",
        select: "rank,player_name,final_score,score_formula_version,ending_id,accusation_correct,clues_found,locations_visited,duration_ms,created_at",
    },
    fastest_speedrun: {
        view: "leaderboard_fastest_speedrun",
        select: "rank,player_name,duration_ms,final_score,score_formula_version,ending_id,clues_found,locations_visited,created_at",
    },
});

const VALID_ENDINGS = new Set([
    "the_last_broadcast",
    "the_wrong_accusation",
    "dead_air",
    "the_sixth_voice",
]);

const VALID_SUSPECTS = new Set([
    "nora_vale",
    "felix_marr",
    "saira_rahman",
    "jonah_pike",
    "arthur_hale",
]);

const NICKNAME_PATTERN = /^[A-Za-z0-9][A-Za-z0-9 _-]{1,18}[A-Za-z0-9]$/;
const UUID_PATTERN = /^[0-9a-f]{8}-[0-9a-f]{4}-[1-5][0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/i;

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
                "Use letters, numbers, single spaces, hyphens, or underscores (must start and end with a letter or number).",
        };
    }
    return {
        ok: true,
        value: trimmed,
        message: "",
    };
}

export function generateClientRunId() {
    if (typeof globalThis.crypto !== "undefined" && typeof globalThis.crypto.randomUUID === "function") {
        return globalThis.crypto.randomUUID();
    }
    // RFC-4122 v4 fallback using getRandomValues or Math.random (UI idempotency token only).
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

// Maps the authoritative C++ FinalRunResult JSON into submit_game_run RPC args.
// Never recalculates score or speedrun eligibility.
export function buildSubmissionPayload(finalResult, playerName, clientRunId) {
    const nickCheck = validateNickname(playerName);
    if (!nickCheck.ok) {
        return { ok: false, code: "invalid_nickname", message: nickCheck.message, payload: null };
    }

    const runId = typeof clientRunId === "string" ? clientRunId.trim() : "";
    if (!UUID_PATTERN.test(runId)) {
        return {
            ok: false,
            code: "invalid_run_id",
            message: "Internal error: missing valid client_run_id.",
            payload: null,
        };
    }

    if (!finalResult || typeof finalResult !== "object") {
        return {
            ok: false,
            code: "missing_result",
            message: "No completed C++ run result is available to submit.",
            payload: null,
        };
    }

    if (finalResult.completed !== true || finalResult.finalized !== true) {
        return {
            ok: false,
            code: "incomplete_run",
            message: "Only completed, finalized investigations can be submitted.",
            payload: null,
        };
    }

    if (!VALID_ENDINGS.has(finalResult.endingId)) {
        return {
            ok: false,
            code: "invalid_result",
            message: `Unrecognized ending identifier '${finalResult.endingId}'.`,
            payload: null,
        };
    }

    if (!VALID_SUSPECTS.has(finalResult.accusedSuspectId)) {
        return {
            ok: false,
            code: "invalid_result",
            message: `Unrecognized accused suspect identifier '${finalResult.accusedSuspectId}'.`,
            payload: null,
        };
    }

    if (!Number.isInteger(finalResult.finalScore) || finalResult.finalScore < 0) {
        return {
            ok: false,
            code: "invalid_result",
            message: "Invalid finalScore from engine result.",
            payload: null,
        };
    }

    if (!Number.isInteger(finalResult.completionDurationMs) || finalResult.completionDurationMs < 0) {
        return {
            ok: false,
            code: "invalid_result",
            message: "Invalid completionDurationMs from engine result.",
            payload: null,
        };
    }

    return {
        ok: true,
        code: "ok",
        message: "",
        payload: {
            p_client_run_id: runId,
            p_player_name: nickCheck.value,
            p_final_score: finalResult.finalScore,
            p_score_formula_version: String(finalResult.scoreFormulaVersion || "1.0-provisional"),
            p_duration_ms: finalResult.completionDurationMs,
            p_ending_id: finalResult.endingId,
            p_accused_suspect_id: finalResult.accusedSuspectId,
            p_accusation_correct: Boolean(finalResult.accusationCorrect),
            p_clues_found: Number(finalResult.discoveredCluesCount),
            p_locations_visited: Number(finalResult.visitedLocationsCount),
            p_completed: Boolean(finalResult.completed),
            p_speedrun_eligible: Boolean(finalResult.speedrunEligible),
        },
    };
}

async function safeParseJson(response) {
    try {
        const text = await response.text();
        if (!text) {
            return null;
        }
        return JSON.parse(text);
    } catch {
        return null;
    }
}

function classifyHttpError(status, body) {
    const serverMsg =
        body && typeof body === "object"
            ? body.message || body.error_description || body.hint || body.details || ""
            : "";

    if (status === 429) {
        return {
            code: "rate_limited",
            message: "Too many leaderboard requests. Please wait a moment and try again.",
        };
    }
    if (status === 401 || status === 403) {
        return {
            code: "permission_denied",
            message:
                serverMsg ||
                "Leaderboard access was denied. Verify the Supabase publishable key and RLS policies.",
        };
    }
    if (status === 400 || status === 422) {
        return {
            code: "validation_error",
            message: serverMsg || "The leaderboard rejected the request parameters.",
        };
    }
    if (status >= 500) {
        return {
            code: "server_error",
            message: "The online leaderboard service is temporarily unavailable.",
        };
    }
    return {
        code: "http_error",
        message: serverMsg || `Unexpected leaderboard response (HTTP ${status}).`,
    };
}

export class SupabaseLeaderboardClient {
    constructor(rawConfig = null, options = {}) {
        this.config = validateSupabaseConfig(rawConfig);
        this.fetchImpl = options.fetchImpl || (typeof fetch === "function" ? fetch.bind(globalThis) : null);
        this.timeoutMs = Number(options.timeoutMs) > 0 ? Number(options.timeoutMs) : 10000;
    }

    setConfig(rawConfig) {
        this.config = validateSupabaseConfig(rawConfig);
        return this.getStatus();
    }

    getStatus() {
        return {
            configured: this.config.configured,
            valid: this.config.valid,
            code: this.config.code,
            message: this.config.message,
        };
    }

    isAvailable() {
        return Boolean(this.config.valid && typeof this.fetchImpl === "function");
    }

    buildHeaders(includeJsonBody = false) {
        // Modern Supabase publishable keys (sb_publishable_...) MUST be sent via
        // the `apikey` header and NOT inside `Authorization: Bearer`.
        const headers = {
            apikey: this.config.publishableKey,
            Accept: "application/json",
        };
        if (includeJsonBody) {
            headers["Content-Type"] = "application/json";
        }
        return headers;
    }

    async performFetch(url, init) {
        const controller = typeof AbortController === "function" ? new AbortController() : null;
        let timer = null;
        if (controller) {
            timer = setTimeout(() => controller.abort(), this.timeoutMs);
        }
        try {
            return await this.fetchImpl(url, {
                ...init,
                signal: controller ? controller.signal : undefined,
            });
        } finally {
            if (timer !== null) {
                clearTimeout(timer);
            }
        }
    }

    async fetchLeaderboard(category = LEADERBOARD_CATEGORIES.BEST_DETECTIVE, limit = 25) {
        if (!this.config.valid) {
            return {
                ok: false,
                code: this.config.code,
                category,
                entries: [],
                message: this.config.message,
            };
        }
        if (typeof this.fetchImpl !== "function") {
            return {
                ok: false,
                code: "network_error",
                category,
                entries: [],
                message: "Fetch API is unavailable in this environment.",
            };
        }

        const spec = CATEGORY_VIEWS[category];
        if (!spec) {
            return {
                ok: false,
                code: "invalid_category",
                category,
                entries: [],
                message: `Unknown leaderboard category '${category}'.`,
            };
        }

        const safeLimit = Math.min(100, Math.max(1, Math.floor(Number(limit) || 25)));
        const endpoint =
            `${this.config.url}/rest/v1/${spec.view}` +
            `?select=${encodeURIComponent(spec.select)}` +
            `&order=rank.asc&limit=${safeLimit}`;

        try {
            const response = await this.performFetch(endpoint, {
                method: "GET",
                headers: this.buildHeaders(false),
            });
            const body = await safeParseJson(response);
            if (!response.ok) {
                const err = classifyHttpError(response.status, body);
                return {
                    ok: false,
                    code: err.code,
                    category,
                    entries: [],
                    message: err.message,
                };
            }
            if (!Array.isArray(body)) {
                return {
                    ok: false,
                    code: "invalid_response",
                    category,
                    entries: [],
                    message: "Leaderboard returned an unexpected response format.",
                };
            }
            return {
                ok: true,
                code: "ok",
                category,
                entries: body,
                message: "",
            };
        } catch (err) {
            const isAbort = err && err.name === "AbortError";
            return {
                ok: false,
                code: "network_error",
                category,
                entries: [],
                message: isAbort
                    ? "Leaderboard request timed out. Check your connection and retry."
                    : "Unable to reach the online leaderboard. You may be offline.",
            };
        }
    }

    fetchBestDetective(limit = 25) {
        return this.fetchLeaderboard(LEADERBOARD_CATEGORIES.BEST_DETECTIVE, limit);
    }

    fetchFastestSpeedrun(limit = 25) {
        return this.fetchLeaderboard(LEADERBOARD_CATEGORIES.FASTEST_SPEEDRUN, limit);
    }

    async submitRun({ finalResult, playerName, clientRunId }) {
        if (!this.config.valid) {
            return {
                ok: false,
                duplicate: false,
                code: this.config.code,
                record: null,
                message: this.config.message,
            };
        }
        if (typeof this.fetchImpl !== "function") {
            return {
                ok: false,
                duplicate: false,
                code: "network_error",
                record: null,
                message: "Fetch API is unavailable in this environment.",
            };
        }

        const mapped = buildSubmissionPayload(finalResult, playerName, clientRunId);
        if (!mapped.ok) {
            return {
                ok: false,
                duplicate: false,
                code: mapped.code,
                record: null,
                message: mapped.message,
            };
        }

        const endpoint = `${this.config.url}/rest/v1/rpc/submit_game_run`;
        try {
            const response = await this.performFetch(endpoint, {
                method: "POST",
                headers: this.buildHeaders(true),
                body: JSON.stringify(mapped.payload),
            });
            const body = await safeParseJson(response);

            if (response.status === 409) {
                return {
                    ok: true,
                    duplicate: true,
                    code: "duplicate",
                    record: body,
                    message: "This completed run was already recorded on the leaderboard.",
                };
            }

            if (!response.ok) {
                const err = classifyHttpError(response.status, body);
                return {
                    ok: false,
                    duplicate: false,
                    code: err.code,
                    record: null,
                    message: err.message,
                };
            }

            if (!body || typeof body !== "object") {
                return {
                    ok: false,
                    duplicate: false,
                    code: "invalid_response",
                    record: null,
                    message: "Submission returned an unexpected response format.",
                };
            }

            const isDuplicate = Boolean(body.duplicate) || body.status === "duplicate";
            return {
                ok: true,
                duplicate: isDuplicate,
                code: isDuplicate ? "duplicate" : "created",
                record: body,
                message: isDuplicate
                    ? "This completed run was already recorded on the leaderboard."
                    : "Run submitted to the Blackwood Detective Archive.",
            };
        } catch (err) {
            const isAbort = err && err.name === "AbortError";
            return {
                ok: false,
                duplicate: false,
                code: "network_error",
                record: null,
                message: isAbort
                    ? "Submission timed out. You can safely retry without creating duplicates."
                    : "Unable to reach the online leaderboard. Check your connection and retry.",
            };
        }
    }
}
