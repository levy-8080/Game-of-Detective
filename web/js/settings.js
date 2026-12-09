// DEAD AIR — Local UI settings persistence (Milestone M5 / M7 / M8).
//
// Stores presentation-only preferences in localStorage and mirrors them to
// IndexedDB. Settings never modify C++ game state or story progression.

const STORAGE_KEY = "deadair.ui.settings.v1";

export const DEFAULT_SETTINGS = Object.freeze({
    soundEnabled: true,
    masterVolume: 0.75,    // 0.0 to 1.0
    dialogueVolume: 0.65,  // 0.0 to 1.0
    ambientVolume: 0.4,    // 0.0 to 1.0
    volume: 0.65,          // alias kept in sync with dialogueVolume
    revealIntervalMs: 290, // milliseconds per ~4-word C++ dialogue chunk
    reducedMotion: false,
});

function detectSystemReducedMotion() {
    if (typeof window === "undefined" || typeof window.matchMedia !== "function") {
        return false;
    }
    return window.matchMedia("(prefers-reduced-motion: reduce)").matches;
}

function clamp(value, min, max, fallback) {
    const num = Number(value);
    if (!Number.isFinite(num)) {
        return fallback;
    }
    return Math.min(max, Math.max(min, num));
}

function normalizePrefs(raw, defaults) {
    const src = raw && typeof raw === "object" ? raw : {};
    const dialogueVol = clamp(
        src.dialogueVolume !== undefined ? src.dialogueVolume : src.volume,
        0,
        1,
        defaults.dialogueVolume
    );
    return {
        soundEnabled:
            typeof src.soundEnabled === "boolean" ? src.soundEnabled : defaults.soundEnabled,
        masterVolume: clamp(src.masterVolume, 0, 1, defaults.masterVolume),
        dialogueVolume: dialogueVol,
        ambientVolume: clamp(src.ambientVolume, 0, 1, defaults.ambientVolume),
        volume: dialogueVol,
        revealIntervalMs: Math.round(
            clamp(src.revealIntervalMs, 150, 450, defaults.revealIntervalMs)
        ),
        reducedMotion:
            typeof src.reducedMotion === "boolean" ? src.reducedMotion : defaults.reducedMotion,
    };
}

export class SettingsManager {
    constructor() {
        this.listeners = new Set();
        this.storageManager = null;
        this.values = this.load();
    }

    async attachIndexedDb(localStorageManager) {
        this.storageManager = localStorageManager;
        if (!localStorageManager) {
            return;
        }
        const loaded = await localStorageManager.loadSettings();
        if (loaded.ok && loaded.settings) {
            let hasLocal = false;
            try {
                hasLocal = Boolean(window.localStorage.getItem(STORAGE_KEY));
            } catch {
                hasLocal = false;
            }
            if (!hasLocal) {
                this.update(loaded.settings);
                return;
            }
        }
        localStorageManager.saveSettings(this.values);
    }

    load() {
        const defaults = {
            ...DEFAULT_SETTINGS,
            reducedMotion: detectSystemReducedMotion(),
        };
        try {
            const raw = window.localStorage.getItem(STORAGE_KEY);
            if (!raw) {
                return defaults;
            }
            return normalizePrefs(JSON.parse(raw), defaults);
        } catch {
            return defaults;
        }
    }

    save() {
        try {
            window.localStorage.setItem(STORAGE_KEY, JSON.stringify(this.values));
        } catch {
            // Ignore storage quota or private-mode restrictions gracefully.
        }
        if (this.storageManager) {
            this.storageManager.saveSettings(this.values);
        }
    }

    getAll() {
        return { ...this.values };
    }

    update(patch) {
        const merged = { ...this.values, ...(patch || {}) };
        if (patch && patch.dialogueVolume === undefined && patch.volume !== undefined) {
            merged.dialogueVolume = patch.volume;
        }
        this.values = normalizePrefs(merged, this.values);
        this.save();
        this.applyDocumentPreferences();
        for (const listener of this.listeners) {
            listener(this.getAll());
        }
    }

    applyDocumentPreferences() {
        if (typeof document !== "undefined" && document.documentElement) {
            document.documentElement.classList.toggle(
                "reduced-motion",
                Boolean(this.values.reducedMotion)
            );
        }
    }

    subscribe(listener) {
        this.listeners.add(listener);
        return () => this.listeners.delete(listener);
    }
}
