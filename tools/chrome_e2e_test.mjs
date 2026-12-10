// DEAD AIR — Real Google Chrome Headless End-to-End Verification (Milestone M8).
//
// Starts tools/serve_local.py on 127.0.0.1, launches real google-chrome-stable
// with an isolated temporary profile, and drives the live page over local CDP
// using Node.js built-in WebSocket (zero external npm dependencies).
//
// Verifies in REAL Chrome:
//   * Zero console errors, zero uncaught exceptions, zero failed asset requests
//   * Responsive layout at 1920x1080, 1366x768, and 1280x720
//   * Settings persistence across real reload
//   * New Investigation (real Release C++ WASM), dialogue reveal, keyboard advance
//   * Location travel, evidence collection, manual Save Slot 1
//   * Real Chrome page reload -> Continue enabled -> exact IndexedDB + C++ restore
//   * Full Accusation -> Ending ("The Last Broadcast", score 1100)
//   * Local Leaderboard save + second real Chrome reload -> Best Detective & Speedrun
//   * Preserved dev-smoke.html diagnostic page
//
// Run: node tools/chrome_e2e_test.mjs

import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import fs from "node:fs";
import http from "node:http";
import net from "node:net";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(__dirname, "..");

function findFreePort() {
    return new Promise((resolve, reject) => {
        const srv = net.createServer();
        srv.listen(0, "127.0.0.1", () => {
            const port = srv.address().port;
            srv.close(() => resolve(port));
        });
        srv.on("error", reject);
    });
}

function httpGetJson(port, reqPath) {
    return new Promise((resolve, reject) => {
        http.get({ host: "127.0.0.1", port, path: reqPath, timeout: 3000 }, (res) => {
            const chunks = [];
            res.on("data", (c) => chunks.push(c));
            res.on("end", () => {
                try {
                    resolve(JSON.parse(Buffer.concat(chunks).toString("utf8")));
                } catch (err) {
                    reject(err);
                }
            });
        }).on("error", reject);
    });
}

async function waitForHttp(port, reqPath = "/", attempts = 50) {
    for (let i = 0; i < attempts; i += 1) {
        try {
            await new Promise((resolve, reject) => {
                http.get({ host: "127.0.0.1", port, path: reqPath, timeout: 1000 }, (res) => {
                    res.resume();
                    if (res.statusCode === 200) resolve();
                    else reject(new Error(`HTTP ${res.statusCode}`));
                }).on("error", reject);
            });
            return;
        } catch {
            await new Promise((r) => setTimeout(r, 120));
        }
    }
    throw new Error(`Timed out waiting for http://127.0.0.1:${port}${reqPath}`);
}

async function waitForChromeWs(cdpPort, attempts = 50) {
    for (let i = 0; i < attempts; i += 1) {
        try {
            const targets = await httpGetJson(cdpPort, "/json/list");
            const page = targets.find((t) => t.type === "page" && t.webSocketDebuggerUrl);
            if (page) {
                return page.webSocketDebuggerUrl;
            }
        } catch {
            // retry
        }
        await new Promise((r) => setTimeout(r, 120));
    }
    throw new Error(`Timed out waiting for Chrome DevTools on 127.0.0.1:${cdpPort}`);
}

class SimpleCDP {
    constructor(wsUrl) {
        this.wsUrl = wsUrl;
        this.ws = null;
        this.nextId = 1;
        this.pending = new Map();
        this.listeners = new Map();
    }

    async connect() {
        await new Promise((resolve, reject) => {
            const ws = new WebSocket(this.wsUrl);
            this.ws = ws;
            ws.addEventListener("open", () => resolve());
            ws.addEventListener("error", (ev) => reject(new Error(`CDP WS error: ${ev.message || ev}`)));
            ws.addEventListener("message", (ev) => {
                const msg = JSON.parse(String(ev.data));
                if (msg.id && this.pending.has(msg.id)) {
                    const { resolve: res, reject: rej } = this.pending.get(msg.id);
                    this.pending.delete(msg.id);
                    if (msg.error) rej(new Error(msg.error.message || JSON.stringify(msg.error)));
                    else res(msg.result);
                } else if (msg.method && this.listeners.has(msg.method)) {
                    for (const fn of this.listeners.get(msg.method)) {
                        fn(msg.params || {});
                    }
                }
            });
        });
    }

    on(method, fn) {
        if (!this.listeners.has(method)) this.listeners.set(method, []);
        this.listeners.get(method).push(fn);
    }

    send(method, params = {}) {
        const id = this.nextId++;
        return new Promise((resolve, reject) => {
            this.pending.set(id, { resolve, reject });
            this.ws.send(JSON.stringify({ id, method, params }));
        });
    }

    async evalExpr(expression) {
        const res = await this.send("Runtime.evaluate", {
            expression,
            awaitPromise: true,
            returnByValue: true,
        });
        if (res.exceptionDetails) {
            throw new Error(
                `Page exception: ${res.exceptionDetails.text || JSON.stringify(res.exceptionDetails)}`
            );
        }
        return res.result ? res.result.value : undefined;
    }

    async waitFor(expression, label, timeoutMs = 12000) {
        const start = Date.now();
        while (Date.now() - start < timeoutMs) {
            const ok = await this.evalExpr(`Boolean(${expression})`);
            if (ok) {
                return;
            }
            await new Promise((r) => setTimeout(r, 120));
        }
        throw new Error(`Timed out waiting for: ${label}`);
    }

    close() {
        if (this.ws) {
            this.ws.close();
        }
    }
}

async function runChromeE2E() {
    const httpPort = await findFreePort();
    const cdpPort = await findFreePort();
    const tempProfile = fs.mkdtempSync(path.join(os.tmpdir(), "deadair-chrome-qa-"));

    const serverProc = spawn(
        "python3",
        [path.join(repoRoot, "tools/serve_local.py"), "--port", String(httpPort)],
        { stdio: ["ignore", "pipe", "pipe"] }
    );

    let chromeProc = null;
    let cdp = null;
    const consoleErrors = [];
    const pageExceptions = [];
    const failedRequests = [];
    let serverLogs = "";
    serverProc.stderr.on("data", (d) => {
        serverLogs += d.toString("utf8");
    });

    try {
        await waitForHttp(httpPort, "/");

        chromeProc = spawn(
            "google-chrome-stable",
            [
                "--headless=new",
                "--disable-gpu",
                "--no-sandbox",
                "--no-first-run",
                "--no-default-browser-check",
                `--user-data-dir=${tempProfile}`,
                `--remote-debugging-port=${cdpPort}`,
                "about:blank",
            ],
            { stdio: ["ignore", "pipe", "pipe"] }
        );

        const wsUrl = await waitForChromeWs(cdpPort);
        cdp = new SimpleCDP(wsUrl);
        await cdp.connect();

        await cdp.send("Page.enable");
        await cdp.send("Runtime.enable");
        await cdp.send("Network.enable");

        cdp.on("Runtime.consoleAPICalled", (p) => {
            if (p.type === "error") {
                consoleErrors.push(p.args.map((a) => a.value || a.description || "").join(" "));
            }
        });
        cdp.on("Runtime.exceptionThrown", (p) => {
            const d = p.exceptionDetails || {};
            const detail =
                (d.exception && (d.exception.description || d.exception.value)) ||
                d.text ||
                "Unknown exception";
            pageExceptions.push(`${detail} (${d.url || ""}:${d.lineNumber ?? "?"}:${d.columnNumber ?? "?"})`);
        });
        cdp.on("Network.loadingFailed", (p) => {
            if (!p.canceled) {
                failedRequests.push(`${p.errorText} (${p.type})`);
            }
        });

        const baseUrl = `http://127.0.0.1:${httpPort}`;

        // 1. Navigate to index.html and test responsive viewports (1920x1080, 1366x768, 1280x720)
        await cdp.send("Emulation.setDeviceMetricsOverride", {
            width: 1920,
            height: 1080,
            deviceScaleFactor: 1,
            mobile: false,
        });
        await cdp.send("Page.navigate", { url: `${baseUrl}/index.html` });
        await cdp.waitFor(
            `document.getElementById("btn-new-game") && !document.getElementById("screen-menu").hidden`,
            "Main Menu visible"
        );

        // Verify Continue is initially disabled with "No Save"
        const initContinue = await cdp.evalExpr(`({
            disabled: document.getElementById("btn-continue").disabled,
            note: document.getElementById("btn-continue-note").textContent.trim(),
            title: document.querySelector(".menu-title").textContent.trim(),
        })`);
        assert.equal(initContinue.disabled, true);
        assert.equal(initContinue.note, "No Save");
        assert.equal(initContinue.title, "DEAD AIR");

        for (const [w, h] of [
            [1920, 1080],
            [1366, 768],
            [1280, 720],
        ]) {
            await cdp.send("Emulation.setDeviceMetricsOverride", {
                width: w,
                height: h,
                deviceScaleFactor: 1,
                mobile: false,
            });
            const layout = await cdp.evalExpr(`(() => {
                const btn = document.getElementById("btn-new-game").getBoundingClientRect();
                return {
                    overflowX: document.documentElement.scrollWidth > window.innerWidth + 2,
                    btnVisible: btn.width > 100 && btn.height > 20 && btn.bottom <= window.innerHeight + 60,
                };
            })()`);
            assert.equal(layout.overflowX, false, `Horizontal overflow at ${w}x${h}`);
            assert.equal(layout.btnVisible, true, `Primary menu button clipped at ${w}x${h}`);
        }

        // 2. Enable reduced motion & custom volumes in Settings (for faster transition & persistence check)
        await cdp.evalExpr(`(() => {
            document.getElementById("btn-menu-settings").click();
            const rm = document.getElementById("setting-reduced-motion");
            rm.checked = true;
            rm.dispatchEvent(new Event("change", { bubbles: true }));
            const master = document.getElementById("setting-master-volume");
            master.value = "50";
            master.dispatchEvent(new Event("input", { bubbles: true }));
            document.getElementById("btn-close-settings").click();
        })()`);

        // 3. Start New Investigation (real Release WASM!)
        await cdp.evalExpr(`document.getElementById("btn-new-game").click()`);
        await cdp.waitFor(
            `!document.getElementById("screen-game").hidden && !document.getElementById("dialogue-panel").hidden && document.getElementById("dialogue-text").textContent.length > 0`,
            "Opening scene loaded from Release WASM"
        );

        const introBg = await cdp.evalExpr(`document.getElementById("scene-bg-img").getAttribute("src")`);
        assert.ok(introBg.includes("station_exterior.jpg"), `Expected station_exterior.jpg, got ${introBg}`);

        // Wait for menu entry fade-in to finish so input is unlocked.
        await cdp.waitFor(
            `!document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Menu fade-in complete"
        );
        await new Promise((r) => setTimeout(r, 250));

        // Advance through all 3 opening lines via clicks on dialogue-body (skip + advance).
        for (let i = 0; i < 14; i += 1) {
            const doneIntro = await cdp.evalExpr(
                `!document.getElementById("investigation-panel").hidden || document.getElementById("transition-curtain").classList.contains("is-black")`
            );
            if (doneIntro) break;
            await cdp.evalExpr(`document.getElementById("dialogue-body").click()`);
            await new Promise((r) => setTimeout(r, 180));
        }
        // Wait for 2-second fade-to-black curtain from exterior into Broadcasting Studio!
        await cdp.waitFor(
            `!document.getElementById("investigation-panel").hidden && !document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Investigation hub visible after 2s transition",
            10000
        );
        await new Promise((r) => setTimeout(r, 250));

        // 4. Inspect invitation_bundle, travel to Audio Archive, inspect 2 clues, save Manual Slot 1
        await cdp.evalExpr(`(() => {
            const btn = Array.from(document.querySelectorAll("#hotspots-list button"))
                .find((b) => b.textContent.includes("Station Invitations"));
            btn.click();
        })()`);
        await cdp.waitFor(`document.getElementById("hud-evidence-count").textContent === "1"`, "Clue 1 logged");

        await cdp.evalExpr(`(() => {
            const btn = Array.from(document.querySelectorAll("#locations-list button"))
                .find((b) => b.textContent.includes("Audio Archive"));
            btn.click();
        })()`);
        await cdp.waitFor(
            `document.getElementById("hud-location").textContent === "Audio Archive" && !document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Arrived in Audio Archive after 2s transition",
            10000
        );
        await new Promise((r) => setTimeout(r, 250));

        await cdp.evalExpr(`(() => {
            const btns = Array.from(document.querySelectorAll("#hotspots-list button"));
            btns.find((b) => b.textContent.includes("Master Reel")).click();
        })()`);
        await cdp.waitFor(`document.getElementById("hud-evidence-count").textContent === "2"`, "Clue 2 logged");
        await cdp.evalExpr(`(() => {
            const btns = Array.from(document.querySelectorAll("#hotspots-list button"));
            btns.find((b) => b.textContent.includes("Transfer Memo")).click();
        })()`);
        await cdp.waitFor(`document.getElementById("hud-evidence-count").textContent === "3"`, "Clue 3 logged");

        // Save to Manual Slot 1 via top-left Gear Menu -> Save / Load modal
        await cdp.evalExpr(`document.getElementById("btn-hud-menu-toggle").click()`);
        await cdp.waitFor(`!document.getElementById("hud-menu-dropdown").hidden`, "Top-left gear menu opened");
        await cdp.evalExpr(`document.getElementById("btn-hud-saves").click()`);
        await cdp.waitFor(`document.getElementById("hud-menu-dropdown").hidden`, "Gear menu closed after selecting Save / Load");
        await cdp.waitFor(`document.querySelectorAll("#manual-slots-list .save-slot-card").length === 3`, "3 manual slots rendered");
        await cdp.evalExpr(`document.querySelector("#manual-slots-list .save-slot-card button").click()`);
        await cdp.waitFor(`document.getElementById("saves-status").textContent.includes("Slot 1")`, "Slot 1 saved");
        await cdp.evalExpr(`document.getElementById("btn-close-saves").click()`);

        // Brief pause so IndexedDB autosave transaction commits cleanly
        await new Promise((r) => setTimeout(r, 300));

        // 5. REAL CHROME PAGE RELOAD -> verify Settings + Continue + IndexedDB + C++ restore!
        await cdp.send("Page.navigate", { url: "about:blank" });
        await new Promise((r) => setTimeout(r, 200));
        await cdp.send("Page.navigate", { url: `${baseUrl}/index.html` });
        await cdp.waitFor(
            `document.getElementById("btn-continue") && !document.getElementById("btn-continue").disabled`,
            "Continue button enabled after real Chrome reload"
        );

        const afterReload = await cdp.evalExpr(`({
            continueNote: document.getElementById("btn-continue-note").textContent.trim(),
            reducedMotion: document.documentElement.classList.contains("reduced-motion"),
            masterVal: document.getElementById("setting-master-volume").value,
        })`);
        assert.ok(afterReload.continueNote.includes("Audio Archive"), `Expected Audio Archive in Continue note, got ${afterReload.continueNote}`);
        assert.equal(afterReload.reducedMotion, true, "Reduced motion setting did not persist across reload");
        assert.equal(afterReload.masterVal, "50", "Master volume setting did not persist across reload");

        // Click Continue -> resume right in Audio Archive with 3 clues!
        await cdp.evalExpr(`document.getElementById("btn-continue").click()`);
        await cdp.waitFor(
            `!document.getElementById("screen-game").hidden && document.getElementById("hud-location").textContent === "Audio Archive" && document.getElementById("hud-evidence-count").textContent === "3" && !document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Exact Audio Archive state restored via Continue"
        );
        await new Promise((r) => setTimeout(r, 250));

        // 6. Complete investigation to The Last Broadcast!
        // Travel Basement -> inspect cctv_override_log
        await cdp.evalExpr(`Array.from(document.querySelectorAll("#locations-list button")).find((b) => b.textContent.includes("Basement")).click()`);
        await cdp.waitFor(
            `document.getElementById("hud-location").textContent === "Basement" && !document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Arrived in Basement",
            10000
        );
        await new Promise((r) => setTimeout(r, 250));
        await cdp.evalExpr(`Array.from(document.querySelectorAll("#hotspots-list button")).find((b) => b.textContent.includes("Override Log")).click()`);
        await cdp.waitFor(`document.getElementById("hud-evidence-count").textContent === "4"`, "Clue 4 logged");

        // Travel Records Office -> inspect sealed_case_file
        await cdp.evalExpr(`Array.from(document.querySelectorAll("#locations-list button")).find((b) => b.textContent.includes("Records Office")).click()`);
        await cdp.waitFor(
            `document.getElementById("hud-location").textContent === "Records Office" && !document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Arrived in Records Office",
            10000
        );
        await new Promise((r) => setTimeout(r, 250));
        await cdp.evalExpr(`Array.from(document.querySelectorAll("#hotspots-list button")).find((b) => b.textContent.includes("Closed Missing-Person File")).click()`);
        await cdp.waitFor(`document.getElementById("hud-evidence-count").textContent === "5"`, "Clue 5 logged");

        // Open Final Accusation -> Accuse Arthur Hale -> Scrolling Credits -> Ending Details Card!
        await cdp.evalExpr(`document.getElementById("btn-open-accusation").click()`);
        await cdp.waitFor(`!document.getElementById("accusation-panel").hidden`, "Accusation panel open");
        await cdp.evalExpr(`Array.from(document.querySelectorAll("#accusation-suspects-list button")).find((b) => b.textContent.includes("Arthur Hale")).click()`);
        await cdp.evalExpr(`document.getElementById("btn-confirm-accusation").click()`);
        await cdp.waitFor(
            `!document.getElementById("ending-panel").hidden && !document.getElementById("transition-curtain").classList.contains("is-black")`,
            "Ending screen visible after 2s fade",
            10000
        );

        // Verify cinematic scrolling credits stage appears first on correct culprit, then reveals details card.
        const crawlCheck = await cdp.evalExpr(`({
            creditsCount: document.querySelectorAll(".ending-credits-list li").length,
            creditsText: document.querySelector(".ending-credits-block").textContent,
            sadMusic: Boolean(window.__deadAirApp && window.__deadAirApp.audio.sadMusicWanted),
        })`);
        assert.equal(crawlCheck.creditsCount, 15, "Expected 15 Game Development Credits items");
        assert.ok(crawlCheck.creditsText.includes("Hassan") && crawlCheck.creditsText.includes("Essa") && crawlCheck.creditsText.includes("Usman") && crawlCheck.creditsText.includes("2026"));
        assert.equal(crawlCheck.sadMusic, true, "Sad ending music must activate on correct culprit");

        await cdp.waitFor(
            `!document.getElementById("ending-card").hidden && document.getElementById("ending-crawl-stage").hidden`,
            "Case details card revealed after scrolling credits animation",
            8000
        );

        const endingData = await cdp.evalExpr(`({
            title: document.getElementById("ending-title").textContent.trim(),
            score: document.getElementById("ending-score").textContent.trim(),
            speedrun: document.getElementById("ending-speedrun").textContent.trim(),
        })`);
        assert.equal(endingData.title, "The Last Broadcast");
        assert.equal(endingData.score, "1100");
        assert.equal(endingData.speedrun, "Speedrun: Eligible");

        // 7. Save result locally + second real Chrome reload -> verify Local Leaderboard!
        await cdp.evalExpr(`(() => {
            const input = document.getElementById("input-player-name");
            input.value = "ChromeQA_01";
            document.getElementById("btn-submit-run").click();
        })()`);
        await cdp.waitFor(
            `document.getElementById("btn-submit-run").disabled && document.getElementById("ending-submit-status").textContent.includes("saved")`,
            "Completed run saved to Chrome IndexedDB"
        );

        await cdp.send("Page.navigate", { url: "about:blank" });
        await new Promise((r) => setTimeout(r, 200));
        await cdp.send("Page.navigate", { url: `${baseUrl}/index.html` });
        await cdp.waitFor(
            `document.getElementById("screen-menu") && !document.getElementById("screen-menu").hidden && document.getElementById("btn-continue") && !document.getElementById("btn-continue").disabled`,
            "Menu and local storage initialized after 2nd reload"
        );

        await cdp.evalExpr(`document.getElementById("btn-menu-leaderboard").click()`);
        await cdp.waitFor(
            `document.querySelectorAll("#leaderboard-content tbody tr").length === 1`,
            "Best Detective local leaderboard row persisted in real Chrome"
        );
        const bestRow = await cdp.evalExpr(`document.querySelector("#leaderboard-content tbody tr").textContent`);
        assert.ok(bestRow.includes("ChromeQA_01") && bestRow.includes("1100"));

        await cdp.evalExpr(`document.getElementById("tab-fastest-speedrun").click()`);
        await cdp.waitFor(
            `document.querySelectorAll("#leaderboard-content tbody tr").length === 1`,
            "Fastest Speedrun local leaderboard row persisted in real Chrome"
        );

        // 8. Verify preserved M4 dev-smoke.html loads with zero errors
        await cdp.send("Page.navigate", { url: `${baseUrl}/dev-smoke.html` });
        await cdp.waitFor(`document.body.textContent.includes("DEAD AIR")`, "dev-smoke.html loaded");

        assert.deepEqual(consoleErrors, [], `Chrome console errors: ${consoleErrors.join("; ")}`);
        assert.deepEqual(pageExceptions, [], `Chrome uncaught exceptions: ${pageExceptions.join("; ")}`);
        assert.deepEqual(failedRequests, [], `Chrome failed requests: ${failedRequests.join("; ")}`);

        console.log(
            "REAL CHROME HEADLESS E2E PASS (0 console errors, 0 failed requests, 3 viewports, settings/autosave/slot/reload/Continue, The Last Broadcast score 1100, and Local Leaderboard persistence verified in live Google Chrome!)"
        );
    } catch (err) {
        if (cdp) {
            try {
                const diag = await cdp.evalExpr(`({
                    menuHidden: document.getElementById("screen-menu")?.hidden,
                    gameHidden: document.getElementById("screen-game")?.hidden,
                    menuStatus: document.getElementById("menu-status")?.textContent,
                    hudLoc: document.getElementById("hud-location")?.textContent,
                    notice: document.getElementById("notice-banner")?.textContent,
                })`);
                console.error("Chrome DOM diagnostics:", diag);
                console.error("Chrome consoleErrors:", consoleErrors);
                console.error("Chrome pageExceptions:", pageExceptions);
                console.error("Chrome failedRequests:", failedRequests);
                console.error("Server stderr (last 1000 chars):", serverLogs.slice(-1000));
            } catch {
                // ignore
            }
        }
        throw err;
    } finally {
        if (cdp) cdp.close();
        if (chromeProc) chromeProc.kill("SIGTERM");
        serverProc.kill("SIGINT");
        await new Promise((r) => setTimeout(r, 250));
        fs.rmSync(tempProfile, { recursive: true, force: true });
    }
}

runChromeE2E().catch((err) => {
    console.error("REAL CHROME E2E FAIL:", err);
    process.exit(1);
});
