// DEAD AIR — Milestone M4 minimal browser diagnostic script.
//
// Strictly presentation/diagnostic glue: calls the compiled C++ DeadAirEngine
// via Embind and displays the returned JSON results without implementing any
// game rules in JavaScript.

const initStatusEl = document.getElementById("init-status");
const cmdStatusEl = document.getElementById("cmd-status");
const viewOutputEl = document.getElementById("view-output");

const buttons = {
    start: document.getElementById("btn-start"),
    advance: document.getElementById("btn-advance"),
    view: document.getElementById("btn-view"),
    travelArchive: document.getElementById("btn-travel-archive"),
    inspectGap: document.getElementById("btn-inspect-gap"),
    travelStudio: document.getElementById("btn-travel-studio"),
    talkFelix: document.getElementById("btn-talk-felix"),
    confront: document.getElementById("btn-confront"),
    leave: document.getElementById("btn-leave"),
    release: document.getElementById("btn-release"),
};

let engine = null;

function setControlsEnabled(enabled) {
    for (const btn of Object.values(buttons)) {
        btn.disabled = !enabled;
    }
}

function setStatus(element, text, ok) {
    element.textContent = text;
    element.className = ok ? "status-ok" : "status-err";
}

function renderView() {
    if (!engine) {
        viewOutputEl.textContent = "// Engine not instantiated.";
        return;
    }
    const parsed = JSON.parse(engine.getView());
    viewOutputEl.textContent = JSON.stringify(parsed, null, 2);
}

function runCommand(label, fn) {
    if (!engine) {
        setStatus(cmdStatusEl, `${label}: engine has been released.`, false);
        return;
    }
    try {
        const result = JSON.parse(fn());
        const detail = result.ok
            ? `${label} -> OK (${result.code})`
            : `${label} -> FAILED [${result.code}]: ${result.message}`;
        setStatus(cmdStatusEl, detail, result.ok);
        renderView();
    } catch (err) {
        setStatus(cmdStatusEl, `${label} threw error: ${err.message}`, false);
    }
}

function releaseEngine() {
    if (engine) {
        engine.delete();
        engine = null;
        setControlsEnabled(false);
        setStatus(initStatusEl, "Engine released cleanly via delete(). Reload to restart.", true);
        setStatus(cmdStatusEl, "release -> OK", true);
        renderView();
    }
}

window.addEventListener("beforeunload", () => {
    if (engine) {
        engine.delete();
        engine = null;
    }
});

async function bootstrap() {
    try {
        if (typeof window.createDeadAirModule !== "function") {
            throw new Error("createDeadAirModule was not loaded from ./engine/deadair.js");
        }
        const Module = await window.createDeadAirModule({
            locateFile: (file) => `./engine/${file}`,
        });
        engine = Module.createPrototypeEngine();
        setStatus(
            initStatusEl,
            `Initialized DeadAirEngine v${engine.getVersion()} (WASM ready).`,
            true
        );
        setControlsEnabled(true);
        renderView();
    } catch (err) {
        setStatus(initStatusEl, `Initialization failed: ${err.message}`, false);
        setControlsEnabled(false);
    }
}

buttons.start.addEventListener("click", () => runCommand("newGame()", () => engine.newGame()));
buttons.advance.addEventListener("click", () => runCommand("advance()", () => engine.advance()));
buttons.view.addEventListener("click", () => {
    renderView();
    setStatus(cmdStatusEl, "getView() -> refreshed", true);
});
buttons.travelArchive.addEventListener("click", () =>
    runCommand("travelTo('audio_archive')", () => engine.travelTo("audio_archive"))
);
buttons.inspectGap.addEventListener("click", () =>
    runCommand("inspectEvidence('recording_gap_17s')", () =>
        engine.inspectEvidence("recording_gap_17s")
    )
);
buttons.travelStudio.addEventListener("click", () =>
    runCommand("travelTo('broadcasting_studio')", () => engine.travelTo("broadcasting_studio"))
);
buttons.talkFelix.addEventListener("click", () =>
    runCommand("interrogate('felix_marr')", () => engine.interrogate("felix_marr"))
);
buttons.confront.addEventListener("click", () =>
    runCommand("choose('confront_17_seconds')", () => engine.choose("confront_17_seconds"))
);
buttons.leave.addEventListener("click", () =>
    runCommand("choose('end_conversation')", () => engine.choose("end_conversation"))
);
buttons.release.addEventListener("click", releaseEngine);

bootstrap();
