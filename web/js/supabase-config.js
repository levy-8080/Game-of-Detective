// DEAD AIR — Safe runtime loader and validator for browser Supabase config.
//
// Design:
//   * Loads optional git-ignored ./supabase-config.local.js dynamically (or
//     window.DEADAIR_SUPABASE_CONFIG if injected at deploy time).
//   * Missing local config NEVER crashes the game; local play continues normally.
//   * Enforces modern Supabase publishable keys (sb_publishable_...) and
//     explicitly blocks secret / service_role keys from ever being used in the
//     browser.

const PLACEHOLDER_TOKENS = [
    "YOUR_PROJECT_REF",
    "YOUR_PUBLISHABLE_KEY",
    "REPLACE_ME",
];

function hasPlaceholder(value) {
    const upper = String(value || "").toUpperCase();
    return PLACEHOLDER_TOKENS.some((token) => upper.includes(token));
}

function isLocalHttpHost(hostname) {
    return hostname === "localhost" || hostname === "127.0.0.1" || hostname === "::1";
}

function looksLikeServiceRoleJwt(key) {
    const parts = String(key || "").split(".");
    if (parts.length !== 3) {
        return false;
    }
    try {
        const padded = parts[1].replace(/-/g, "+").replace(/_/g, "/");
        const decoded =
            typeof atob === "function"
                ? atob(padded)
                : Buffer.from(padded, "base64").toString("utf8");
        const payload = JSON.parse(decoded);
        return payload && payload.role === "service_role";
    } catch {
        return false;
    }
}

export function validateSupabaseConfig(rawConfig) {
    const url = rawConfig && typeof rawConfig.url === "string" ? rawConfig.url.trim() : "";
    const publishableKey =
        rawConfig && typeof rawConfig.publishableKey === "string"
            ? rawConfig.publishableKey.trim()
            : "";

    if (!url && !publishableKey) {
        return {
            configured: false,
            valid: false,
            code: "not_configured",
            url: "",
            publishableKey: "",
            message:
                "Online leaderboard is not configured. Local investigation and endings remain fully playable.",
        };
    }

    if (hasPlaceholder(url) || hasPlaceholder(publishableKey)) {
        return {
            configured: false,
            valid: false,
            code: "not_configured",
            url: "",
            publishableKey: "",
            message:
                "Online leaderboard contains placeholder credentials. Update web/js/supabase-config.local.js (see docs/SUPABASE_SETUP.md).",
        };
    }

    if (!url || !publishableKey) {
        return {
            configured: true,
            valid: false,
            code: "invalid_config",
            url: "",
            publishableKey: "",
            message:
                "Incomplete Supabase configuration: both project URL and publishable API key are required.",
        };
    }

    // Explicitly block secret or service_role keys in browser code.
    if (
        publishableKey.startsWith("sb_secret_") ||
        publishableKey.toLowerCase().includes("service_role") ||
        looksLikeServiceRoleJwt(publishableKey)
    ) {
        return {
            configured: true,
            valid: false,
            code: "secret_key_forbidden",
            url: "",
            publishableKey: "",
            message:
                "Security error: secret or service-role Supabase keys are forbidden in browser configuration. Use a publishable key (sb_publishable_...).",
        };
    }

    let parsedUrl;
    try {
        parsedUrl = new URL(url);
    } catch {
        return {
            configured: true,
            valid: false,
            code: "invalid_config",
            url: "",
            publishableKey: "",
            message: "Invalid Supabase project URL format.",
        };
    }

    const protocolAllowed =
        parsedUrl.protocol === "https:" ||
        (parsedUrl.protocol === "http:" && isLocalHttpHost(parsedUrl.hostname));
    if (!protocolAllowed) {
        return {
            configured: true,
            valid: false,
            code: "invalid_config",
            url: "",
            publishableKey: "",
            message: "Supabase project URL must use HTTPS (or http://127.0.0.1 for local dev).",
        };
    }

    if (!publishableKey.startsWith("sb_publishable_") || publishableKey.length < 24) {
        return {
            configured: true,
            valid: false,
            code: "invalid_config",
            url: "",
            publishableKey: "",
            message:
                "Invalid Supabase key format: expected a current publishable API key starting with 'sb_publishable_'.",
        };
    }

    const normalizedUrl = parsedUrl.origin + parsedUrl.pathname.replace(/\/+$/, "");
    return {
        configured: true,
        valid: true,
        code: "ok",
        url: normalizedUrl,
        publishableKey,
        message: "Online leaderboard configured.",
    };
}

export async function loadSupabaseConfig() {
    if (
        typeof window !== "undefined" &&
        window.DEADAIR_SUPABASE_CONFIG &&
        typeof window.DEADAIR_SUPABASE_CONFIG === "object"
    ) {
        return validateSupabaseConfig(window.DEADAIR_SUPABASE_CONFIG);
    }

    try {
        const mod = await import("./supabase-config.local.js");
        return validateSupabaseConfig(mod && mod.SUPABASE_CONFIG ? mod.SUPABASE_CONFIG : null);
    } catch {
        return validateSupabaseConfig(null);
    }
}
