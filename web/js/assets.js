// DEAD AIR — Central asset manifest (Milestone M6 full production cast & locations).
//
// Maps C++ presentation asset IDs to local relative paths so UI code never
// hardcodes scattered filenames. Distinct expression portrait variants can be
// dropped into the "characterId:expression" entries during Milestone M7 without
// touching C++ or UI rendering code.

export const FALLBACK_BACKGROUND = "./assets/ui/fallback-bg.svg";
export const FALLBACK_PORTRAIT = "./assets/ui/fallback-portrait.svg";

export const BACKGROUNDS = Object.freeze({
    bg_main_menu: "./assets/backgrounds/main_menu.jpg",
    bg_station_exterior: "./assets/backgrounds/station_exterior.jpg",
    bg_broadcasting_studio: "./assets/backgrounds/broadcasting_studio.jpg",
    bg_audio_archive: "./assets/backgrounds/audio_archive.jpg",
    bg_basement: "./assets/backgrounds/basement.jpg",
    bg_records_office: "./assets/backgrounds/records_office.jpg",
});

// Expression keys ("characterId:expression") allow per-expression artwork to be
// swapped in independently; missing keys fall back cleanly to the character's
// base portrait, then to FALLBACK_PORTRAIT.
export const CHARACTER_PORTRAITS = Object.freeze({
    nora_vale: "./assets/characters/nora_vale.jpg",
    "nora_vale:normal": "./assets/characters/nora_vale.jpg",
    "nora_vale:calm": "./assets/characters/nora_vale.jpg",
    "nora_vale:suspicious": "./assets/characters/nora_vale.jpg",
    "nora_vale:nervous": "./assets/characters/nora_vale.jpg",
    "nora_vale:shocked": "./assets/characters/nora_vale.jpg",

    felix_marr: "./assets/characters/felix_marr.jpg",
    "felix_marr:normal": "./assets/characters/felix_marr.jpg",
    "felix_marr:nervous": "./assets/characters/felix_marr.jpg",
    "felix_marr:impatient": "./assets/characters/felix_marr.jpg",
    "felix_marr:suspicious": "./assets/characters/felix_marr.jpg",
    "felix_marr:shocked": "./assets/characters/felix_marr.jpg",
    "felix_marr:tense": "./assets/characters/felix_marr.jpg",

    saira_rahman: "./assets/characters/saira_rahman.jpg",
    "saira_rahman:normal": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:calm": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:suspicious": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:nervous": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:shocked": "./assets/characters/saira_rahman.jpg",

    jonah_pike: "./assets/characters/jonah_pike.jpg",
    "jonah_pike:normal": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:calm": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:nervous": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:suspicious": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:shocked": "./assets/characters/jonah_pike.jpg",

    arthur_hale: "./assets/characters/arthur_hale.jpg",
    "arthur_hale:normal": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:calm": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:suspicious": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:shocked": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:angry": "./assets/characters/arthur_hale.jpg",

    evelyn_voss: "./assets/characters/evelyn_voss.jpg",
    "evelyn_voss:normal": "./assets/characters/evelyn_voss.jpg",
});

export function resolveBackgroundUrl(backgroundId) {
    if (backgroundId && Object.prototype.hasOwnProperty.call(BACKGROUNDS, backgroundId)) {
        return BACKGROUNDS[backgroundId];
    }
    return FALLBACK_BACKGROUND;
}

export function resolvePortraitUrl(characterId, expression = "") {
    if (!characterId) {
        return null;
    }
    const exprKey = expression ? `${characterId}:${expression}` : "";
    if (exprKey && Object.prototype.hasOwnProperty.call(CHARACTER_PORTRAITS, exprKey)) {
        return CHARACTER_PORTRAITS[exprKey];
    }
    if (Object.prototype.hasOwnProperty.call(CHARACTER_PORTRAITS, characterId)) {
        return CHARACTER_PORTRAITS[characterId];
    }
    return FALLBACK_PORTRAIT;
}

const loadedImages = new Set();
const inFlightPreloads = new Map();
let prefetchScheduled = false;

export function withRetryParam(url, attempt) {
    if (!url || attempt <= 0) {
        return url;
    }
    const base = url.split("?")[0];
    return `${base}?r=${attempt}`;
}

function loadSingleImageAttempt(src, timeoutMs) {
    return new Promise((resolve) => {
        if (!src || typeof Image === "undefined") {
            resolve(false);
            return;
        }
        let settled = false;
        const img = new Image();
        img.decoding = "async";

        const finish = (ok) => {
            if (settled) {
                return;
            }
            settled = true;
            if (timerId !== null) {
                clearTimeout(timerId);
            }
            img.onload = null;
            img.onerror = null;
            resolve(ok);
        };

        const timerId = setTimeout(() => finish(false), timeoutMs);

        img.onload = () => {
            if (typeof img.decode === "function") {
                img.decode().then(
                    () => finish(true),
                    () => finish(true)
                );
            } else {
                finish(true);
            }
        };
        img.onerror = () => finish(false);
        img.src = src;
    });
}

// Preloads an image URL with deduplication, bounded timeout, and automatic retry
// on transient network errors so slow/flaky GitHub Pages mobile connections never
// freeze scene transitions or silently leave missing images.
export function preloadImage(url, options = {}) {
    if (!url || typeof Image === "undefined") {
        return Promise.resolve(false);
    }
    if (loadedImages.has(url)) {
        return Promise.resolve(true);
    }
    if (inFlightPreloads.has(url)) {
        return inFlightPreloads.get(url);
    }

    const retries = Number.isInteger(options.retries) ? options.retries : 1;
    const timeoutMs = Number.isFinite(options.timeoutMs) ? options.timeoutMs : 4500;

    const task = (async () => {
        for (let attempt = 0; attempt <= retries; attempt += 1) {
            if (attempt > 0) {
                await new Promise((r) => setTimeout(r, attempt * 450));
            }
            const candidate = withRetryParam(url, attempt);
            const ok = await loadSingleImageAttempt(candidate, timeoutMs);
            if (ok) {
                loadedImages.add(url);
                return true;
            }
        }
        return false;
    })().finally(() => {
        inFlightPreloads.delete(url);
    });

    inFlightPreloads.set(url, task);
    return task;
}

// Quietly warms the browser cache in the background AFTER initial menu + WASM
// load finishes, using a small concurrency limit so it never competes with
// active gameplay requests.
export function prefetchGameAssets() {
    if (prefetchScheduled || typeof Image === "undefined" || typeof window === "undefined") {
        return;
    }
    prefetchScheduled = true;

    // Ordered by likelihood of appearing next during a playthrough.
    const queue = [
        BACKGROUNDS.bg_station_exterior,
        BACKGROUNDS.bg_broadcasting_studio,
        CHARACTER_PORTRAITS.nora_vale,
        CHARACTER_PORTRAITS.arthur_hale,
        BACKGROUNDS.bg_audio_archive,
        CHARACTER_PORTRAITS.felix_marr,
        BACKGROUNDS.bg_basement,
        CHARACTER_PORTRAITS.jonah_pike,
        BACKGROUNDS.bg_records_office,
        CHARACTER_PORTRAITS.saira_rahman,
        CHARACTER_PORTRAITS.evelyn_voss,
    ].filter((u) => Boolean(u) && !loadedImages.has(u));

    const startPrefetch = () => {
        let cursor = 0;
        const worker = async () => {
            while (cursor < queue.length) {
                const nextUrl = queue[cursor++];
                await preloadImage(nextUrl, { retries: 1, timeoutMs: 7000 });
            }
        };
        // Max 2 concurrent background image fetches to keep mobile links responsive.
        worker();
        worker();
    };

    if (typeof window.requestIdleCallback === "function") {
        window.requestIdleCallback(startPrefetch, { timeout: 1500 });
    } else {
        setTimeout(startPrefetch, 400);
    }
}
