# DEAD AIR — Development Roadmap

Each milestone ends with a **definition of done** that must be verified (build +
tests + manual check) before the next milestone starts. Milestones are ordered so
that the engine can progress while the story canon is still being finalized.

| # | Milestone | Depends on | Status |
|---|---|---|---|
| M0 | Project initialization & documentation | — | ✅ Done (2026-12-09) |
| M1 | Build skeleton & engine foundations (native) | M0 | ✅ Done (2026-12-09) |
| M2 | Core gameplay systems (native) | M1 | ✅ Done (2026-12-09) |
| M3 | Endings, scoring & scripted playthroughs | M2 | ✅ Done (2026-12-09) |
| M4 | WebAssembly bridge (Emscripten + Embind) | M1, emsdk installed | ✅ Done (2026-12-09) |
| M5 | Browser presentation layer | M3, M4 | ✅ Done (2026-12-09) |
| M6 | Story canon lock & full content | M3, `OPEN_QUESTIONS` resolved | ✅ Done (2026-12-09) |
| M7 | Local persistence, save games & local leaderboard | M5, M6 | ✅ Done (2026-12-09) |
| M8 | Final polish, QA & local Chrome release | M1–M7 | ✅ Done (2026-12-09) |
| M9 | Optional online services (not required for local release) | — | ⏸ Deferred |

---

## M0 — Project initialization ✅
- Inspect workspace and environment (`ENVIRONMENT_REPORT.md`).
- Define rules, brief, architecture, roadmap, story canon, open questions.
- **Done when:** all seven documents exist and are reviewed by the project lead.

## M1 — Build skeleton & engine foundations (native only) ✅
- Root `CMakeLists.txt`, `CMakePresets.json` (`gcc-debug`, `clang-debug`), `.gitignore`, `.clang-format`, `README.md`.
- `engine/` static library `deadair_core` with `Version.h`, `Types`, `ContentTypes.h`, `JsonWriter`, `TextChunker`, `ContentLibrary`, empty `ContentRegistry`, and initial `GameManager` (`newGame`, `advance`, `choose`, `travelTo`, `accuse`, `getView`, `getLastError`, `getVersion`).
- `native/main.cpp` (`deadair_cli`) printing the valid JSON view snapshot.
- `tests/` with zero-dependency `TestHelpers.h` and CTest suites (`test_json_writer`, `test_text_chunker`, `test_content_library`, `test_game_manager`, `test_cli_smoke`).
- `wasm/` Embind preparation (`wasm/CMakeLists.txt`, `wasm/Bindings.cpp`), gated behind `if(EMSCRIPTEN)`.
- **Verified:** both `gcc-debug` (g++ 16.2.1) and `clang-debug` (clang++ 23.1.4) build warning-free (`-Werror`, ASan + UBSan) and pass 5/5 CTest suites.

## M2 — Core gameplay systems (native) ✅
- Single authoritative `GameState` owned by `GameManager`; stateless managers operate on `(const ContentLibrary&, GameState&)`:
  - `EvidenceManager`, `CharacterManager`, `LocationManager`, `DecisionManager`, `DialogueManager`, `StoryManager`.
- Data-driven `Condition` evaluation and `Effect` application (including `InterrogatedCharacter`, `NotInterrogatedCharacter`, `MarkInterrogated`, and `ResultCode::NotAvailable`).
- `StoryValidator` checking ID validity, uniqueness, starting location/scene, and cross-references before `newGame()`.
- Isolated **prototype-only** dataset (`buildPrototypeContent()` in `engine/src/content/PrototypeContent.cpp`, strictly separate from empty `buildDefaultContent()`): Broadcasting Studio, Audio Archive, Felix Marr, 17-second gap recording clue, and conditional confrontation dialogue (placeholder text only; no unresolved canon decisions made).
- `GameManager` updated with `interrogate()` and `inspectEvidence()`, full state-driven `getView()` JSON snapshot (with ~4-word `TextChunker` chunks), and matching `wasm/Bindings.cpp` wrappers.
- `deadair_cli` preserves default JSON-only stdout and adds `--interactive` mode (`help`, `new`, `status`, `look`, `travel`, `inspect`, `talk`, `choose`, `advance`, `view`, `quit`).
- Unit tests for every manager + `StoryValidator` + full automated prototype integration test.
- **Verified:** both `gcc-debug` (g++ 16.2.1) and `clang-debug` (clang++ 23.1.4) build warning-free (`-Werror`, ASan + UBSan), pass 13/13 CTest suites, pass `clang-format --dry-run --Werror`, and complete the prototype end-to-end via `deadair_cli --interactive`.

## M3 — Endings, scoring & scripted playthroughs ✅
- `EndingManager` evaluating data-driven `EndingRule`s by descending priority via `DecisionManager`, rejecting missing references, zero matches, and equal-priority ties (`ResultCode::Ambiguous`).
- Configurable `CaseSolutionDef` in `ContentLibrary` (absent from unresolved production/prototype content; never exposed in player-facing JSON) + full accusation workflow (`openAccusation()`, `accuse(suspectId)`, `isAccusationAvailable()`, `getAvailableSuspects()`).
- `ScoreManager` with configurable provisional `ScoreConfig` (`formulaVersion = "1.0-provisional"`), independent Best Detective scoring and Speedrun eligibility (`completed && accusationCorrect && duration > 0 ms`), host-supplied `finalizeRun(elapsedMilliseconds)`, `FinalRunResult`, and `getRunSummary()` JSON.
- Extended `GameManager::getView()` JSON snapshot and synchronized `wasm/Bindings.cpp` (unbuilt until M4).
- Isolated synthetic ending-test fixture (`buildSyntheticEndingTestContent()` in `engine/src/content/SyntheticTestContent.cpp`, strictly separate from `buildDefaultContent()` and `buildPrototypeContent()`), using generic fictional suspects for all four ending slots (`the_last_broadcast`, `the_wrong_accusation`, `dead_air`, `the_sixth_voice`).
- Native scripted playthrough runner (`native/ScriptRunner.h/.cpp`, `deadair_cli --script <path>`) with comments, deterministic timing (`finalize <ms>` or `finalize auto`), `expect_*` assertions, and `file:line` error reporting.
- Five CTest-automated playthrough scripts (`the_last_broadcast.txt`, `the_wrong_accusation.txt`, `dead_air.txt`, `the_sixth_voice.txt`, `prototype_felix.txt`) plus unit tests (`test_ending_manager`, `test_accusation`, `test_score_manager`).
- **Verified:** both `gcc-debug` (g++ 16.2.1) and `clang-debug` (clang++ 23.1.4) build warning-free (`-Werror`, ASan + UBSan), pass 21/21 CTest suites, pass `clang-format --dry-run --Werror`, and execute all 5 playthroughs deterministically.

## M4 — WebAssembly bridge ✅
- Installed official Emscripten SDK **7.0.4** in `$HOME/.local/share/emsdk` (no `sudo`, no pacman, `config.fish` untouched; activated per shell via `source /home/hassan/.local/share/emsdk/emsdk_env.fish`).
- Added `wasm-debug` preset in `CMakePresets.json` (`build/wasm-debug/`, `DEADAIR_WARNINGS_AS_ERRORS=ON`, `DEADAIR_ENABLE_SANITIZERS=OFF`); compiled the exact same `deadair_core` C++17 source into `web/engine/deadair.js` + `web/engine/deadair.wasm` (`-lembind`, `-sMODULARIZE=1`, `-sEXPORT_NAME=createDeadAirModule`, `-sENVIRONMENT=web,node`, `-sALLOW_MEMORY_GROWTH=1`, `-sASSERTIONS=1` in Debug; output git-ignored).
- Completed `wasm/Bindings.cpp` exposing `DeadAirEngine` (`GameManager`) with JSON-string command results (`{"ok","code","message"}`), `getView()`, `getRunSummary()`, `isAccusationAvailable()`, and `createPrototypeEngine()` returning `std::unique_ptr<GameManager>` (released via `engine.delete()`). Internal managers, `GameState`, `ContentLibrary`, and `CaseSolutionDef` are not exposed.
- Added Node.js WASM smoke test (`tools/wasm_smoke_test.cjs`) running the complete M2 Felix Marr prototype sequence plus locked-choice rejection against the compiled WASM binary.
- Added minimal development-only browser diagnostic page (`web/dev-smoke.html`, `web/js/dev-smoke.js`), verified HTTP 200 serving and `application/wasm` MIME type via Python `http.server`.
- **Verified:** Emscripten 7.0.4 build passes with 0 warnings; `node tools/wasm_smoke_test.cjs` passes; native `gcc-debug` and `clang-debug` builds and 21/21 CTest suites remain 100% passing; `clang-format --dry-run --Werror` clean. (Live Chrome automation was unavailable because Chrome remote debugging was not active; manual browser commands documented.)

## M5 — Browser presentation layer ✅
- Dark-noir visual-novel browser presentation layer in `web/` built with vanilla HTML5, CSS3, and ES modules on top of the actual compiled C++17 WebAssembly engine (`web/engine/deadair.js` + `deadair.wasm`); zero frameworks, zero game logic in JS.
- Modular frontend: `web/index.html`, `web/css/{main,menu,game,dialogue,transitions}.css`, `web/js/{main,engine,assets,settings,audio,dialogue,transitions,renderer,controls}.js`. Preserves M4 `web/dev-smoke.html` + `web/js/dev-smoke.js`.
- Dedicated `DeadAirEngineAdapter` (`web/js/engine.js`) as the sole Embind consumer (`createPrototypeEngine()`, JSON command results, fresh `getView()` snapshots, clean `engine.delete()` lifecycle).
- Screens & overlays: full-screen Main Menu (`New Investigation`, disabled `Continue`, `Settings`, `About / Controls`), Gameplay HUD + visual-novel stage, bottom Dialogue Box (~4-word C++ `TextChunker` reveal, configurable speed, instant Enter/Space/click skip, `↑`/`↓` choice highlight, `Evidence` unlock badge), Investigation Console (characters present, inspectable clues, unlocked/visited/locked locations), non-destructive Evidence Inventory drawer, and local `Settings` persistence.
- Web Audio API subtle ~32 ms filtered triangle electronic blip per newly revealed chunk (speaker pitch scaled, unlocked on user gesture, mute + volume control, duplicate-blip protection).
- Scene transition controller (`web/js/transitions.js`): fade-out → intentional 2000 ms black hold (with background preloading) → render next snapshot → fade-in, with input lock and overlap protection, triggering on location/background changes only.
- Original temporary dark-noir prototype artwork (`web/assets/backgrounds/{main_menu,broadcasting_studio,audio_archive}.jpg`, `web/assets/characters/felix_marr.jpg`) + local SVG fallbacks + central asset manifest (`web/js/assets.js`) + `web/assets/CREDITS.md`.
- **Verified:** all 12 JS files pass `node --check`; M4 `node tools/wasm_smoke_test.cjs` passes; M5 `node tools/web_modules_test.mjs` passes against real compiled WASM; HTTP static check confirms 26/26 pages/assets return `200 OK` (`application/wasm` for `.wasm`); GCC & Clang Debug builds pass 21/21 CTest suites; `clang-format --dry-run --Werror` clean. *(Live Chrome DevTools automation was unavailable because Chrome remote debugging was not active; manual browser checklist documented.)*

## M6 — Story canon lock & full content ✅
- Authored complete narrative bible (`docs/STORY_BIBLE.md`), resolved all blocking 🔴 story questions in `docs/OPEN_QUESTIONS.md`, and locked `docs/STORY_CANON.md`.
- Implemented the full production detective mystery inside `buildDefaultContent()` across modular C++17 files (`ProductionContentInternal.h`, `ProductionWorld.cpp`, `ScenesIntroAndNora.cpp`, `ScenesFelixAndSaira.cpp`, `ScenesJonahAndHale.cpp`), keeping `buildPrototypeContent()` (M2) and `buildSyntheticEndingTestContent()` (M3) strictly isolated:
  - 4 freely explorable locations (`broadcasting_studio`, `audio_archive`, `basement`, `records_office`) with zero softlocks.
  - 5 present-day suspects (`nora_vale`, `felix_marr`, `saira_rahman`, `jonah_pike`, `arthur_hale`) plus historical `evelyn_voss` identity portrait during the 2010 flashback reveal.
  - 14 major clues (12 physical room clues + 2 interrogation-granted clues: `sixth_voice_fragment` from Felix Marr and `saira_laryngeal_note` from Dr. Saira Rahman).
  - 6 branching scenes / 54 dialogue nodes with evidence-conditioned unlocks across every suspect.
  - 4 complete endings (`the_last_broadcast`, `the_wrong_accusation`, `dead_air`, `the_sixth_voice`) via 5 disjoint priority rules (`40, 30, 20, 15, 10`); added `EndingDef::countsAsSolved` so failed-case `dead_air` endings never earn the solved-case bonus or speedrun eligibility.
- Added `Module.createProductionEngine()` in `wasm/Bindings.cpp` and `initProductionEngine()` in `web/js/engine.js` while retaining `createPrototypeEngine()` for `dev-smoke.html` and prototype tests.
- Upgraded browser GUI (`web/index.html`, `web/css/game.css`, `web/js/{renderer,main,transitions,assets}.js`) for full production play: Main Menu starts production engine, Investigation shows `Make Final Accusation` when C++ sets `accusationAvailable`, dedicated Final Accusation screen (suspect cards with confirmation guard), and cinematic Ending & Final Score screen (`finalizeRun(elapsedMs)`, score, duration, speedrun eligibility, evidence review, replay).
- Generated and integrated original cohesive dark-noir artwork for all remaining locations (`basement.jpg`, `records_office.jpg`) and cast portraits (`nora_vale.jpg`, `saira_rahman.jpg`, `jonah_pike.jpg`, `arthur_hale.jpg`, `evelyn_voss.jpg`); updated `web/js/assets.js` and `web/assets/CREDITS.md`.
- Updated `deadair_cli --interactive` to launch production content by default (`--interactive --prototype` preserves the M2 Felix prototype).
- Added `tests/test_production_story.cpp`, 4 CTest-automated production playthrough scripts (`prod_the_last_broadcast.txt`, `prod_the_wrong_accusation.txt`, `prod_dead_air.txt`, `prod_the_sixth_voice.txt`), and Node.js WASM test `tools/wasm_production_smoke_test.cjs` + extended `tools/web_modules_test.mjs`.
- **Verified:** GCC 16.2.1 & Clang 23.1.4 Debug builds pass with 0 warnings (`-Werror`, ASan + UBSan) and **26/26 CTest suites** (up from 21/21); Emscripten 7.0.4 WASM rebuild passes with 0 warnings (`web/engine/deadair.js` 127K + `deadair.wasm` 6.6M debug); `node tools/wasm_smoke_test.cjs`, `node tools/wasm_production_smoke_test.cjs`, and `node tools/web_modules_test.mjs` all pass; HTTP static serving confirms 34/34 files `200 OK`; `clang-format --dry-run --Werror` clean. *(Live Chrome DevTools automation remains unavailable on host; manual browser verification documented.)*

## M7 — Local persistence, save games & local leaderboard ✅
- Implemented C++17 `SaveSerializer` (`engine/include/deadair/SaveSerializer.h`, `engine/src/SaveSerializer.cpp`) and `ContentLibrary::contentVersion()` (`deadair-production-1.0` / `deadair-prototype-1.0` / `deadair-synthetic-1.0`):
  - Deterministic, versioned `DEADAIR_SAVE_V1` format with FNV-1a 64-bit integrity checksum and strict size/line/character limits.
  - Validates `save_version`, `game_version`, `content_version`, and every `ContentLibrary` reference into a temporary `GameState` before committing — zero partial restores on corrupted, truncated, or incompatible payloads.
  - Exposed through `GameManager::exportSave()` / `importSave()` and Embind (`wasm/Bindings.cpp`, `web/js/engine.js`) as opaque payloads without exposing internal `GameState`.
- Implemented 100% offline/local browser persistence in `web/js/local-storage.js` (`LocalStorageManager` using IndexedDB `dead_air_local_db` with `saves`, `completed_runs`, and `settings` stores; zero network requests, zero Supabase/remote services):
  - Sequential latest-wins autosave queue triggered after every state-changing C++ action (never during visual dialogue reveal timers).
  - Three isolated manual save slots (`Slot 1`, `Slot 2`, `Slot 3`) with Save, Overwrite (inline confirmation), Load, and Delete (inline confirmation) that never overwrite autosave (`web/js/saves-ui.js`).
  - Enabled Main Menu **Continue** (resumes autosave via C++ `importSave()`) and **Load Game**, plus in-game **Save / Load** HUD button.
  - Local **Best Detective** and **Fastest Speedrun** leaderboards (`web/js/leaderboard.js`) reading authoritative C++ `FinalRunResult` values without recalculating scores in JS, preventing duplicate `runId` entries, clearly disclosing browser-local limitations, and providing validated JSON backup export/import.
  - Settings persistence across Chrome restarts via `localStorage` + IndexedDB mirror (`web/js/settings.js`).
- Added comprehensive tests: C++ `tests/test_save_serializer.cpp` (registered in CTest → **27/27 CTest PASS** on both GCC and Clang), extended `tools/wasm_production_smoke_test.cjs` with cross-instance WASM save/restore, and `tools/local_storage_test.mjs` (real compiled C++ WASM + faithful in-memory IndexedDB simulator verifying autosave overlap, simulated browser reload, manual slot isolation, local leaderboard ranking/tie-breakers, duplicate prevention, JSON backup validation, and zero online imports).
- Documented full architecture and manual Chrome reload verification checklist in `docs/LOCAL_STORAGE.md`.
- **Verified:** GCC & Clang Debug builds pass **27/27 CTest suites** (0 warnings, ASan + UBSan); Emscripten 7.0.4 `wasm-debug` passes (0 warnings); `clang-format --dry-run --Werror` clean; `node --check` passes on all JS/MJS/CJS files; `wasm_smoke_test.cjs`, `wasm_production_smoke_test.cjs`, `web_modules_test.mjs`, and `local_storage_test.mjs` all PASS; HTTP static serving confirms 43/43 files `200 OK`. *(Real Chrome DevTools automation was unavailable on host; manual Chrome reload steps documented in `docs/LOCAL_STORAGE.md`.)*

## M8 — Final polish, QA & local Chrome release ✅
- Added optimized `wasm-release` CMake preset (`-O3 -flto -sASSERTIONS=0 -g0`) alongside preserved `wasm-debug`, `gcc-debug`, and `clang-debug`:
  - `web/engine/deadair.js`: reduced from `129,706 B` (Debug) → **`42,118 B` (41.1 KiB)** (`-67.5%`).
  - `web/engine/deadair.wasm`: reduced from `7,224,268 B` (Debug) → **`483,059 B` (471.7 KiB)** (`-93.3%`, 15× smaller).
  - Total self-contained `web/` application size: **`7,934,319 B` (~7.57 MiB)** (`web/assets` 6.9 MiB, `web/engine` 516 KiB, `web/css` 48 KiB, `web/js` 228 KiB).
- Upgraded procedural Web Audio sound design (`web/js/audio.js`, `web/js/settings.js`, `web/index.html`, `web/js/main.js`, `web/js/transitions.js`) with **zero external audio dependencies**:
  - Global Mute, Master Volume, Dialogue Volume, and Ambient Volume sliders persisted across restarts.
  - Dialogue blips, evidence discovery chimes, analog radio-static scene transition sweeps, continuous per-location/screen procedural ambience (menu, station exterior rain, studio hum, archive, basement electrical drone, records office, accusation tension, solved/failed endings), and ending audio stings.
  - Fixed real-Chrome `AudioContext.resume()` autoplay/missing-audio-device hang via bounded `Promise.race` so unavailable audio never freezes gameplay.
- Polished responsive layout (`1920×1080`, `1600×900`, `1366×768`, `1280×720`, narrow/mobile), custom dark-noir scrollbars, and added a two-step unsaved-ending safeguard so players cannot accidentally lose completed scores/speedruns before saving locally.
- Created Python standard-library localhost release server `tools/serve_local.py` (binds `127.0.0.1:8000` by default, configurable `--port`, strict `application/wasm` MIME type, startup asset check, clean 404, clean `Ctrl+C` exit).
- Created automated QA suites: `tools/release_qa_check.mjs` (0 external URLs/CDNs/online APIs, 0 placeholders, valid JPEG/SVG headers across all 12 artworks, `serve_local.py` MIME/404/SIGINT verification) and `tools/chrome_e2e_test.mjs` (live headless Google Chrome verification across 3 viewports, real Release WASM loading, settings persistence, autosave + Manual Slot 1, two real Chrome reloads, **Continue**, full playthrough to *The Last Broadcast* score `1100`, Local Leaderboard persistence, and `dev-smoke.html` — with 0 console errors and 0 failed requests).
- Authored player manual `docs/USER_GUIDE.md` and finalized `README.md`, `docs/ARCHITECTURE.md`, `docs/DEVELOPMENT_ROADMAP.md`, and `docs/ENVIRONMENT_REPORT.md`.
- **Project Status:** **LOCAL CHROME RELEASE COMPLETE (M1–M8 VERIFIED).**

## Optional Future Extensions (Out of Scope for Local Release)
- Per-expression portrait artwork variants (currently mapped through expression slots in `web/js/assets.js` with mood captions; base high-res noir portraits are complete for all 6 identities).
- Optional remote Supabase / Netlify hosting (explicitly excluded from this local release).

---

## Final Release Status
All Milestones **M1–M8** are complete and verified for local Chrome execution via `python3 tools/serve_local.py` (`http://127.0.0.1:8000/`).
