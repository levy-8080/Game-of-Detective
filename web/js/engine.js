// DEAD AIR — Dedicated WebAssembly / Embind engine adapter (Milestone M5).
//
// THIS IS THE ONLY FRONTEND MODULE THAT COMMUNICATES DIRECTLY WITH EMBIND.
// All game logic, story conditions, evidence discovery, dialogue progression,
// and state management remain strictly inside C++ (deadair_core).

export class DeadAirEngineAdapter {
    constructor(options = {}) {
        this.wasmBaseDir = options.wasmBaseDir || "./engine/";
        this.moduleFactory = options.moduleFactory || null;
        this.module = null;
        this.modulePromise = null;
        this.engine = null;
    }

    isReady() {
        return this.engine !== null;
    }

    async loadModule() {
        if (this.module) {
            return this.module;
        }
        if (this.modulePromise) {
            return this.modulePromise;
        }

        const factory =
            this.moduleFactory ||
            (typeof window !== "undefined" ? window.createDeadAirModule : null);

        if (typeof factory !== "function") {
            const protoHint =
                typeof window !== "undefined" &&
                window.location &&
                window.location.protocol === "file:"
                    ? " Open the game over HTTP (python3 tools/serve_local.py -> http://127.0.0.1:8000/) instead of file://."
                    : " Ensure ./engine/deadair.js is served over HTTP.";
            throw new Error(
                `WebAssembly module loader (createDeadAirModule) is unavailable.${protoHint}`
            );
        }

        const baseDir = this.wasmBaseDir;
        const attemptInit = () =>
            Promise.resolve(
                factory({
                    locateFile: (file) => `${baseDir}${file}`,
                })
            );

        this.modulePromise = attemptInit()
            .catch(async (firstErr) => {
                // Retry once after a short delay for transient mobile / GitHub Pages hiccups.
                await new Promise((r) => setTimeout(r, 600));
                try {
                    return await attemptInit();
                } catch {
                    throw firstErr;
                }
            })
            .then((mod) => {
                this.module = mod;
                return mod;
            })
            .catch((err) => {
                this.modulePromise = null;
                throw new Error(`Failed to initialize WebAssembly engine: ${err.message || err}`);
            });

        return this.modulePromise;
    }

    // Loads WASM once and creates a fresh C++ production DeadAirEngine instance.
    // Safely releases any previous engine handle to prevent Embind leaks.
    async initProductionEngine() {
        const mod = await this.loadModule();
        if (typeof mod.createProductionEngine !== "function") {
            throw new Error("Compiled WASM module does not export createProductionEngine().");
        }
        this.dispose();
        this.engine = mod.createProductionEngine();
        if (!this.engine) {
            throw new Error("C++ createProductionEngine() returned an empty engine handle.");
        }
        return this.getView();
    }

    // Loads WASM once and creates a fresh C++ prototype DeadAirEngine instance
    // (retained for dev-smoke.html and M2/M4/M5 diagnostic tests).
    async initPrototypeEngine() {
        const mod = await this.loadModule();
        if (typeof mod.createPrototypeEngine !== "function") {
            throw new Error("Compiled WASM module does not export createPrototypeEngine().");
        }
        this.dispose();
        this.engine = mod.createPrototypeEngine();
        if (!this.engine) {
            throw new Error("C++ createPrototypeEngine() returned an empty engine handle.");
        }
        return this.getView();
    }

    dispose() {
        if (this.engine) {
            try {
                this.engine.delete();
            } catch {
                // Ignore double-delete edge cases on page unload.
            }
            this.engine = null;
        }
    }

    parseJson(raw, contextLabel) {
        if (typeof raw !== "string") {
            throw new Error(`${contextLabel} returned non-string data from WebAssembly.`);
        }
        try {
            return JSON.parse(raw);
        } catch (err) {
            throw new Error(`${contextLabel} returned invalid JSON: ${err.message}`);
        }
    }

    getView() {
        if (!this.engine) {
            throw new Error("Engine is not initialized.");
        }
        const snapshot = this.parseJson(this.engine.getView(), "getView()");
        if (snapshot.apiVersion !== 1) {
            throw new Error(`Unsupported engine view apiVersion: ${snapshot.apiVersion}`);
        }
        return snapshot;
    }

    getRunSummary() {
        if (!this.engine) {
            throw new Error("Engine is not initialized.");
        }
        return this.parseJson(this.engine.getRunSummary(), "getRunSummary()");
    }

    isAccusationAvailable() {
        if (!this.engine) {
            return false;
        }
        return Boolean(this.engine.isAccusationAvailable());
    }

    getVersion() {
        if (!this.engine) {
            return "";
        }
        return String(this.engine.getVersion());
    }

    executeCommand(label, invoker) {
        if (!this.engine) {
            return {
                ok: false,
                code: "invalid_state",
                message: "Engine is not initialized.",
                view: null,
            };
        }
        try {
            const rawResult = invoker(this.engine);
            const result = this.parseJson(rawResult, label);
            const view = this.getView();
            return {
                ok: Boolean(result.ok),
                code: String(result.code || "internal_error"),
                message: String(result.message || ""),
                view,
            };
        } catch (err) {
            return {
                ok: false,
                code: "internal_error",
                message: err.message || `Unexpected error during ${label}.`,
                view: this.engine ? this.safeGetView() : null,
            };
        }
    }

    safeGetView() {
        try {
            return this.getView();
        } catch {
            return null;
        }
    }

    // ----- C++ Engine Facade Commands ---------------------------------------
    newGame() {
        return this.executeCommand("newGame()", (e) => e.newGame());
    }

    advance() {
        return this.executeCommand("advance()", (e) => e.advance());
    }

    choose(choiceId) {
        return this.executeCommand(`choose(${choiceId})`, (e) => e.choose(String(choiceId)));
    }

    travelTo(locationId) {
        return this.executeCommand(`travelTo(${locationId})`, (e) =>
            e.travelTo(String(locationId))
        );
    }

    interrogate(characterId) {
        return this.executeCommand(`interrogate(${characterId})`, (e) =>
            e.interrogate(String(characterId))
        );
    }

    inspectEvidence(evidenceId) {
        return this.executeCommand(`inspectEvidence(${evidenceId})`, (e) =>
            e.inspectEvidence(String(evidenceId))
        );
    }

    openAccusation() {
        return this.executeCommand("openAccusation()", (e) => e.openAccusation());
    }

    accuse(suspectId) {
        return this.executeCommand(`accuse(${suspectId})`, (e) => e.accuse(String(suspectId)));
    }

    finalizeRun(elapsedMs) {
        return this.executeCommand(`finalizeRun(${elapsedMs})`, (e) =>
            e.finalizeRun(Number(elapsedMs))
        );
    }

    exportSave() {
        if (!this.engine) {
            return {
                ok: false,
                code: "invalid_state",
                message: "Engine is not initialized.",
                payload: "",
            };
        }
        try {
            const result = this.parseJson(this.engine.exportSave(), "exportSave()");
            return {
                ok: Boolean(result.ok),
                code: String(result.code || "internal_error"),
                message: String(result.message || ""),
                payload: typeof result.payload === "string" ? result.payload : "",
            };
        } catch (err) {
            return {
                ok: false,
                code: "internal_error",
                message: err.message || "Unexpected error during exportSave().",
                payload: "",
            };
        }
    }

    importSave(saveData) {
        return this.executeCommand("importSave()", (e) => e.importSave(String(saveData || "")));
    }
}
