# DEAD AIR — Local Persistence, Save Games & Local Leaderboard

**Milestone:** M7 (100% Local Browser Implementation — Chrome & `localhost`).
**Network usage:** Zero. All saves, completed runs, local leaderboard rankings,
and settings live strictly inside the user's browser on their own machine.

---

## 1. Architecture Overview

DEAD AIR splits local persistence cleanly across the C++17 / JavaScript boundary:

| Layer | File(s) | Responsibility |
|---|---|---|
| **C++17 Save Core** | `engine/include/deadair/SaveSerializer.h`, `engine/src/SaveSerializer.cpp`, `GameManager::exportSave()` / `importSave()` | Deterministic serialization of authoritative `GameState` into an opaque versioned payload with FNV-1a 64-bit checksum; strict structural, version, and `ContentLibrary` validation before atomic state commit. |
| **Embind Bridge** | `wasm/Bindings.cpp`, `web/js/engine.js` | Passes opaque save strings between C++ and JS (`engine.exportSave()`, `engine.importSave(saveData)`). Never exposes internal `GameState`. |
| **IndexedDB Storage** | `web/js/local-storage.js` (`LocalStorageManager`) | Manages `dead_air_local_db` (`saves`, `completed_runs`, `settings`), latest-wins sequential autosave queue, 3 manual save slots, duplicate-free local run storage, deterministic Best Detective & Fastest Speedrun sorting, and JSON backup export/import. |
| **UI Controllers** | `web/js/saves-ui.js`, `web/js/leaderboard.js`, `web/js/settings.js`, `web/js/main.js` | Main Menu **Continue** & **Load Game**, in-game **Save / Load** modal, **Local Leaderboard** modal with JSON backup/restore, and persistent UI settings (`localStorage` + IndexedDB mirror). |

---

## 2. C++ Save Payload Schema & Compatibility Rules

`SaveSerializer` produces a deterministic, line-oriented text payload framed by
explicit header, checksum, and footer sentinels:

```text
DEADAIR_SAVE_V1
save_version=1
game_version=0.1.0
content_version=deadair-production-1.0
started=1
phase=investigation
current_location=audio_archive
current_scene=
current_node=
current_character=
current_ending=
accused_suspect=
accusation_correct=0
run_completed=0
run_finalized=0
completion_duration_ms=0
discovered_evidence=invitation_bundle,spliced_master_tape
visited_locations=broadcasting_studio,audio_archive
unlocked_locations=broadcasting_studio,audio_archive,basement,records_office
interrogated_characters=felix_marr
revealed_secrets=
decision_log=felix_interrogation:felix_hub:felix_ask_2010
flag.asked_felix_2010=1
checksum=<16-hex FNV-1a 64-bit>
END_DEADAIR_SAVE
```

### Strict Compatibility & Validation Rules
Before touching live `GameState`, `SaveSerializer::deserialize()` parses into a
temporary `GameState` and rejects the save atomically if ANY check fails:

1. **Size & character safety:** payload > 64 KiB, > 2048 lines, > 512 items per list, NUL bytes, or unexpected control characters.
2. **Framing & integrity:** missing `DEADAIR_SAVE_V1`, missing `END_DEADAIR_SAVE` (truncated save), or FNV-1a 64-bit `checksum` mismatch (any corruption or modification).
3. **Version compatibility:**
   - `save_version` must match `deadair::kSaveFormatVersion` (`1`).
   - `game_version` must match `deadair::kEngineVersion` (`0.1.0`).
   - `content_version` must match `ContentLibrary::contentVersion()` (`"deadair-production-1.0"` for the full game; prototype saves `"deadair-prototype-1.0"` are rejected by the production engine).
4. **Content integrity:** every location, scene, dialogue node, character, clue, ending, accused suspect, decision-log entry (`scene:node:choice`), flag ID, and trust entry must exist and be valid inside the loaded `ContentLibrary`.
5. **Zero partial restore:** if validation fails, the currently running `GameState` remains 100% untouched.

---

## 3. IndexedDB Schema (`dead_air_local_db`, v1)

| Object Store | Key Path | Indexes | Contents |
|---|---|---|---|
| `saves` | `slotId` | — | `"autosave"`, `"slot_1"`, `"slot_2"`, `"slot_3"` — each holds opaque C++ `payload`, version metadata, `savedAt`, `locationId`/`locationName`, `sceneId`/`nodeId`, `cluesCount`, `elapsedMs`, and `progressSummary`. |
| `completed_runs` | `runId` | `by_score` (`finalScore`), `by_duration` (`durationMs`), `by_completed_at` (`completedAt`) | Completed run records mapped 1:1 from C++ `FinalRunResult` (score is NEVER recalculated in JS). |
| `settings` | `key` | — | `"ui_preferences"` mirroring `SettingsManager` (`soundEnabled`, `volume`, `revealIntervalMs`, `reducedMotion`). |

### Autosave Concurrency & Isolation
- Autosave runs automatically after every successful state-changing C++ action (`newGame`, `travelTo`, `inspectEvidence`, `interrogate`, `choose`, `advance`, `openAccusation`, `accuse`/`finalizeRun`), and **never** during visual dialogue reveal ticks.
- `LocalStorageManager.enqueueAutosave()` enforces a **single in-flight transaction** with a **latest-wins coalescing queue**, ensuring rapid consecutive clicks never allow an older async write to overwrite a newer game state.
- Manual save operations (`saveManualSlot`, `deleteManualSlot`) strictly accept slot numbers `1..3` (`slot_1`..`slot_3`) and **never** modify or delete `"autosave"`.

---

## 4. Local Leaderboard Categories & Honest Limitations

### Categories
1. **Best Detective:** all completed local runs ranked by:
   1. `finalScore` descending (authoritative C++ `FinalRunResult.finalScore`)
   2. `accusationCorrect` descending
   3. `durationMs` ascending
   4. `completedAt` ascending, then `runId` ascending
2. **Fastest Speedrun:** only local runs satisfying `completed === true`, `accusationCorrect === true`, solved ending (`the_last_broadcast` or `the_sixth_voice`), `speedrunEligible === true`, and `durationMs > 0`, ranked by shortest `durationMs` ascending.

### Duplicate Prevention & Replay Safety
- Each completed run is assigned one UUID (`runId`) when entering the Ending phase.
- Re-renders never auto-save; saving twice with the same `runId` is blocked in both the UI controller and the IndexedDB transaction (`duplicate: true`).
- Clicking **Play Again** or **Main Menu** resets run submission state so a prior run cannot be accidentally re-saved.

### Important Local-Only Limitations
- **Not a global leaderboard:** Rankings exist **only** in the current browser origin (`http://127.0.0.1:8000` or `http://localhost:8000`) and Chrome profile.
- **Not shared:** Records are not synchronized across different computers, different browsers, or different Chrome profiles.
- **Volatile if site data is cleared:** Clearing Chrome's site data / IndexedDB for `localhost` removes local saves and local leaderboard records unless backed up.

---

## 5. JSON Backup Export & Import Procedure

1. Open **Leaderboard** from the Main Menu or Ending screen.
2. Click **Export JSON Backup** to download `dead-air-local-leaderboard.json` (`format: "deadair_local_runs_v1"`).
3. To restore on another profile or after clearing browser data, click **Import JSON Backup** and select a backup JSON file.
4. Every entry in the imported file is strictly validated (`runId` UUID, 3–20 char nickname rules, score/duration bounds, canonical ending & suspect IDs, `completed === true`, and speedrun consistency) before writing to IndexedDB; duplicate `runId` records are skipped automatically, and malformed or tampered files are rejected cleanly.

---

## 6. Manual Chrome Reload Verification Checklist

Because automated Chrome DevTools remote debugging was unavailable in the build
environment, verify real Chrome persistence locally with:

```bash
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

1. Open `http://127.0.0.1:8000/index.html` in Chrome.
2. Click **Settings**, change volume/speed/reduced motion, reload the page, and confirm settings persisted.
3. Click **New Investigation**, advance past the intro, inspect a clue, travel to Audio Archive, and open **Save / Load** → save into **Slot 1**.
4. Close Chrome completely, reopen `http://127.0.0.1:8000/index.html`, and verify **Continue** is enabled with your Audio Archive location & clue count.
5. Click **Continue** and confirm exact room, clues, and dialogue resume seamlessly.
6. Complete an investigation, enter a nickname on the Ending screen, click **Save Result Locally**, reload Chrome, open **Leaderboard**, and confirm the entry persists under **Best Detective** (and **Fastest Speedrun** if solved).
