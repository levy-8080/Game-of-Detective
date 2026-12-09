// DEAD AIR — Milestone M8 Release QA, Offline & Local Server Audit.
//
// Verifies:
//   1. Zero external runtime dependencies (no CDNs, remote URLs, Supabase,
//      Firebase, Netlify, analytics, or fetch() calls in active game files).
//   2. Zero placeholder/prototype markers in web/index.html or C++ production story.
//   3. All 6 backgrounds + 6 character portraits + SVG fallbacks exist locally
//      with valid JPEG/SVG file headers and cover every C++ production asset ID.
//   4. tools/serve_local.py binds cleanly to 127.0.0.1, serves /, index.html,
//      dev-smoke.html, and deadair.wasm with Content-Type: application/wasm,
//      returns clean 404 for missing files, and stops cleanly on SIGINT.
//
// Run: node tools/release_qa_check.mjs

import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import fs from "node:fs";
import http from "node:http";
import net from "node:net";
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
import { AudioController } from "../web/js/audio.js";
import { DEFAULT_SETTINGS, SettingsManager } from "../web/js/settings.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(__dirname, "..");
const webDir = path.join(repoRoot, "web");

const ACTIVE_WEB_FILES = [
    "index.html",
    "css/main.css",
    "css/menu.css",
    "css/game.css",
    "css/dialogue.css",
    "css/transitions.css",
    "css/leaderboard.css",
    "js/main.js",
    "js/engine.js",
    "js/renderer.js",
    "js/dialogue.js",
    "js/audio.js",
    "js/controls.js",
    "js/transitions.js",
    "js/settings.js",
    "js/assets.js",
    "js/local-storage.js",
    "js/saves-ui.js",
    "js/leaderboard.js",
];

function checkAssetSignature(relUrl) {
    const clean = relUrl.replace(/^\.\//, "");
    const abs = path.join(webDir, clean);
    assert.ok(fs.existsSync(abs), `Missing asset: ${abs}`);
    const buf = fs.readFileSync(abs);
    assert.ok(buf.length > 0, `Empty asset: ${abs}`);
    if (abs.endsWith(".jpg") || abs.endsWith(".jpeg")) {
        assert.equal(buf[0], 0xff, `Invalid JPEG header byte 0 in ${relUrl}`);
        assert.equal(buf[1], 0xd8, `Invalid JPEG header byte 1 in ${relUrl}`);
        assert.equal(buf[2], 0xff, `Invalid JPEG header byte 2 in ${relUrl}`);
    } else if (abs.endsWith(".svg")) {
        assert.ok(buf.toString("utf8").includes("<svg"), `Invalid SVG content in ${relUrl}`);
    }
}

function findFreePort() {
    return new Promise((resolve, reject) => {
        const srv = net.createServer();
        srv.listen(0, "127.0.0.1", () => {
            const addr = srv.address();
            const port = addr && typeof addr === "object" ? addr.port : 0;
            srv.close(() => resolve(port));
        });
        srv.on("error", reject);
    });
}

function httpGet(port, reqPath) {
    return new Promise((resolve, reject) => {
        const req = http.get(
            { host: "127.0.0.1", port, path: reqPath, timeout: 4000 },
            (res) => {
                const chunks = [];
                res.on("data", (c) => chunks.push(c));
                res.on("end", () =>
                    resolve({
                        status: res.statusCode,
                        headers: res.headers,
                        body: Buffer.concat(chunks),
                    })
                );
            }
        );
        req.on("error", reject);
        req.on("timeout", () => {
            req.destroy(new Error(`Timeout fetching ${reqPath}`));
        });
    });
}

async function waitForServer(port, attempts = 30) {
    for (let i = 0; i < attempts; i += 1) {
        try {
            const res = await httpGet(port, "/");
            if (res.status === 200) {
                return res;
            }
        } catch {
            // retry shortly
        }
        await new Promise((r) => setTimeout(r, 100));
    }
    throw new Error(`serve_local.py did not respond on 127.0.0.1:${port}`);
}

async function runAudit() {
    // 1. Offline / zero external runtime dependencies check
    const forbiddenPatterns = [
        /https?:\/\/(?!127\.0\.0\.1|localhost)/i,
        /fonts\.googleapis\.com/i,
        /cdn\.jsdelivr\.net/i,
        /unpkg\.com/i,
        /supabase/i,
        /firebase/i,
        /netlify/i,
        /google-analytics|gtag\(/i,
        /\bfetch\s*\(/,
    ];

    for (const rel of ACTIVE_WEB_FILES) {
        const abs = path.join(webDir, rel);
        assert.ok(fs.existsSync(abs), `Active frontend file missing: ${abs}`);
        const content = fs.readFileSync(abs, "utf8");
        for (const pat of forbiddenPatterns) {
            assert.equal(
                pat.test(content),
                false,
                `Forbidden external/online pattern ${pat} found in web/${rel}`
            );
        }
    }

    // 2. Zero placeholder/debug text in index.html & C++ production story
    const indexHtml = fs.readFileSync(path.join(webDir, "index.html"), "utf8");
    for (const bad of ["[Prototype]", "[Synthetic", "TODO", "FIXME", "Milestone M5"]) {
        assert.equal(indexHtml.includes(bad), false, `Placeholder text '${bad}' in web/index.html`);
    }

    const prodCppFiles = [
        "engine/src/content/ProductionWorld.cpp",
        "engine/src/content/ScenesIntroAndNora.cpp",
        "engine/src/content/ScenesFelixAndSaira.cpp",
        "engine/src/content/ScenesJonahAndHale.cpp",
    ];
    for (const rel of prodCppFiles) {
        const cpp = fs.readFileSync(path.join(repoRoot, rel), "utf8");
        for (const bad of ["[Prototype]", "[Synthetic", "TODO", "FIXME"]) {
            assert.equal(cpp.includes(bad), false, `Placeholder marker '${bad}' in ${rel}`);
        }
        // Verify every backgroundId referenced in production C++ resolves in assets.js.
        for (const m of cpp.matchAll(/backgroundId\s*=\s*"([^"]+)"/g)) {
            const bgId = m[1];
            assert.notEqual(
                resolveBackgroundUrl(bgId),
                FALLBACK_BACKGROUND,
                `Production background '${bgId}' in ${rel} fell back to placeholder SVG`
            );
        }
    }

    // 3. Verify every mapped artwork file exists and has valid JPEG/SVG headers.
    checkAssetSignature(FALLBACK_BACKGROUND);
    checkAssetSignature(FALLBACK_PORTRAIT);
    for (const url of Object.values(BACKGROUNDS)) {
        checkAssetSignature(url);
    }
    for (const url of Object.values(CHARACTER_PORTRAITS)) {
        checkAssetSignature(url);
    }
    for (const charId of [
        "nora_vale",
        "felix_marr",
        "saira_rahman",
        "jonah_pike",
        "arthur_hale",
        "evelyn_voss",
    ]) {
        assert.notEqual(
            resolvePortraitUrl(charId, "normal"),
            FALLBACK_PORTRAIT,
            `Character '${charId}' must have dedicated portrait artwork`
        );
    }

    // 4. Audio & Settings sanity (Node environment without Web Audio must degrade cleanly).
    const settings = new SettingsManager();
    const prefs = settings.getAll();
    assert.equal(prefs.soundEnabled, DEFAULT_SETTINGS.soundEnabled);
    assert.equal(prefs.masterVolume, DEFAULT_SETTINGS.masterVolume);
    assert.equal(prefs.dialogueVolume, DEFAULT_SETTINGS.dialogueVolume);
    assert.equal(prefs.ambientVolume, DEFAULT_SETTINGS.ambientVolume);

    const audio = new AudioController(settings);
    assert.equal(audio.isSupported(), false);
    assert.equal(await audio.unlock(), false);
    audio.setAmbience("bg_broadcasting_studio");
    audio.playDialogueBlip(1.0, false);
    audio.playTransitionCue();
    audio.playEndingCue(true);
    audio.dispose();

    // 5. Verify tools/serve_local.py end-to-end (200 OK, application/wasm MIME, 404, SIGINT)
    const port = await findFreePort();
    const serverProc = spawn(
        "python3",
        [path.join(repoRoot, "tools/serve_local.py"), "--port", String(port)],
        { stdio: ["ignore", "pipe", "pipe"] }
    );

    let stdoutBuf = "";
    let stderrBuf = "";
    serverProc.stdout.on("data", (d) => {
        stdoutBuf += d.toString("utf8");
    });
    serverProc.stderr.on("data", (d) => {
        stderrBuf += d.toString("utf8");
    });

    try {
        const rootRes = await waitForServer(port);
        assert.equal(rootRes.status, 200);
        assert.ok(String(rootRes.headers["content-type"] || "").includes("text/html"));
        assert.ok(rootRes.body.toString("utf8").includes("DEAD AIR"));

        const wasmRes = await httpGet(port, "/engine/deadair.wasm");
        assert.equal(wasmRes.status, 200);
        assert.equal(
            String(wasmRes.headers["content-type"] || "").split(";")[0].trim(),
            "application/wasm",
            "serve_local.py must serve .wasm with Content-Type: application/wasm"
        );
        assert.ok(wasmRes.body.length > 50000);

        const jsRes = await httpGet(port, "/engine/deadair.js");
        assert.equal(jsRes.status, 200);
        assert.ok(String(jsRes.headers["content-type"] || "").includes("javascript"));

        const devRes = await httpGet(port, "/dev-smoke.html");
        assert.equal(devRes.status, 200, "M4 dev-smoke.html must remain preserved");

        const missingRes = await httpGet(port, "/does-not-exist-404-check.txt");
        assert.equal(missingRes.status, 404);
        assert.ok(missingRes.body.toString("utf8").includes("404"));
    } finally {
        const exitPromise = new Promise((resolve) => {
            serverProc.once("exit", (code, sig) => resolve({ code, sig }));
        });
        serverProc.kill("SIGINT");
        const exitInfo = await exitPromise;
        assert.equal(
            exitInfo.code,
            0,
            `serve_local.py must exit cleanly with code 0 on SIGINT (got code=${exitInfo.code}, sig=${exitInfo.sig}, stderr=${stderrBuf})`
        );
    }

    assert.ok(
        stdoutBuf.includes(`http://127.0.0.1:${port}/`),
        "serve_local.py must print the local 127.0.0.1 URL"
    );

    console.log(
        "M8 RELEASE QA AUDIT PASS (0 external deps, 0 placeholders, 12 verified noir artworks, audio degradation ok, serve_local.py MIME/404/SIGINT verified)"
    );
}

runAudit().catch((err) => {
    console.error("M8 RELEASE QA AUDIT FAIL:", err);
    process.exit(1);
});
