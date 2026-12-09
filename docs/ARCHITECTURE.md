# DEAD AIR — Architecture

Status: **Release Complete (Milestones M1–M8 verified — native C++17 core, optimized Release WebAssembly build, dark-noir local Chrome application, IndexedDB save/load & local leaderboard, procedural Web Audio soundscape, and Python localhost server)**.
All components in `engine/`, `native/`, `tests/`, `wasm/`, `web/`, and `tools/`
are implemented and verified with zero external runtime dependencies.

---

## 1. Big picture

```mermaid
flowchart LR
    subgraph Shared["engine/ (C++17, platform-independent)"]
        GM["GameManager (facade)"]
        Managers["Story / Dialogue / Character / Evidence / Location / Decision / Ending / Score managers"]
        Content["Content tables (story data in C++)"]
        GM --> Managers
        Managers --> Content
    end

    subgraph Native["Native build (g++ / clang++)"]
        CLI["deadair_cli (debug runner + script player)"]
        Tests["deadair_tests (CTest)"]
    end

    subgraph Web["WebAssembly build (em++)"]
        Bind["wasm/Bindings.cpp (Embind)"]
        WasmOut["deadair_engine.js + .wasm"]
        Bridge["web/js/engine-bridge.js"]
        UI["Renderer, dialogue box, input, audio, transitions"]
        SB["Supabase (leaderboard, later)"]
    end

    GM --> CLI
    GM --> Tests
    GM --> Bind --> WasmOut --> Bridge --> UI
    UI --> SB
```

**Key idea:** one C++ library (`deadair_core`) contains *all* game logic and story
content. It has no knowledge of browsers, terminals, files or clocks. Two thin
"hosts" drive it through the same public API:

- **Native host** — a command-line runner and the test suite.
- **Web host** — Embind bindings + JavaScript presentation layer.

Because both hosts call the identical API, anything that works in a native
scripted playthrough test will behave the same in the browser.

## 2. Proposed directory structure

```text
detective-game/
├── PROJECT_RULES.md
├── README.md                    # (Milestone 1) quick start
├── CMakeLists.txt               # root: shared settings, adds subdirectories
├── CMakePresets.json            # native-debug, native-release, wasm-debug, wasm-release
├── .gitignore  .editorconfig  .clang-format
│
├── docs/                        # all project documentation
│   ├── PROJECT_BRIEF.md  ARCHITECTURE.md  DEVELOPMENT_ROADMAP.md
│   ├── STORY_CANON.md  OPEN_QUESTIONS.md  ENVIRONMENT_REPORT.md
│   └── diagrams/                # (later) UML / flow diagrams for the report
│
├── engine/                      # SHARED GAME LOGIC — compiled by every build
│   ├── CMakeLists.txt           # defines static library target `deadair_core`
│   ├── include/deadair/         # public headers
│   │   ├── Types.h              # Condition, Effect, ids, enums, Result
│   │   ├── ContentTypes.h       # ClueDef, CharacterDef, Scene, DialogueNode, Choice…
│   │   ├── GameManager.h        # the facade used by all hosts
│   │   ├── StoryManager.h  DialogueManager.h  CharacterManager.h
│   │   ├── EvidenceManager.h  LocationManager.h  DecisionManager.h
│   │   ├── EndingManager.h  ScoreManager.h
│   │   ├── ContentLibrary.h  StoryValidator.h
│   │   └── JsonWriter.h  TextChunker.h  SaveSerializer.h
│   └── src/
│       ├── *.cpp                # one per header above
│       └── content/             # story data as C++ tables (split to keep files small)
│           ├── Characters.cpp   Clues.cpp   Locations.cpp   Endings.cpp
│           ├── scenes_intro.cpp  scenes_studio.cpp  scenes_archive.cpp
│           ├── scenes_basement.cpp  scenes_records.cpp  scenes_accusation.cpp
│           └── ContentRegistry.cpp   # assembles everything into a ContentLibrary
│
├── native/                      # NATIVE HOST
│   ├── CMakeLists.txt           # executable `deadair_cli`
│   └── main.cpp                 # interactive debug console + `--script <file>` mode
│
├── wasm/                        # WEB HOST GLUE (only compiled by Emscripten)
│   ├── CMakeLists.txt           # executable `deadair_engine` (.js + .wasm)
│   └── Bindings.cpp             # Embind registration of the facade — no logic
│
├── tests/                       # NATIVE TESTS (CTest)
│   ├── CMakeLists.txt
│   ├── TestHelpers.h            # tiny CHECK / CHECK_EQ macros, no dependency
│   ├── test_evidence.cpp  test_conditions.cpp  test_dialogue.cpp
│   ├── test_endings.cpp  test_score.cpp  test_text_chunker.cpp
│   ├── test_content_validation.cpp
│   └── playthroughs/            # scripted runs, one per ending (+ edge cases)
│       ├── true_ending.txt  wrong_accusation.txt  dead_air.txt  sixth_voice.txt
│
├── web/                         # STATIC SITE (Netlify publish directory)
│   ├── index.html
│   ├── css/  main.css  screens.css  dialogue.css  transitions.css
│   ├── js/
│   │   ├── main.js              # bootstrap: load WASM, start menu
│   │   ├── engine-bridge.js     # ONLY file that calls the WASM module
│   │   ├── renderer.js          # view snapshot → DOM
│   │   ├── dialogue-box.js      # chunked text reveal
│   │   ├── input.js             # mouse + keyboard focus/selection
│   │   ├── transitions.js       # fade-out / hold / fade-in sequencer
│   │   ├── audio.js             # Web Audio blips, cues, mute
│   │   ├── settings.js          # preferences in localStorage
│   │   ├── screens.js           # menu / settings / leaderboard screen switching
│   │   ├── leaderboard.js       # (Milestone 9) Supabase calls
│   │   └── config.js            # (Milestone 9) public Supabase URL + publishable key
│   ├── assets/
│   │   ├── backgrounds/  portraits/<character>/<expression>.webp
│   │   ├── audio/  fonts/  ui/
│   │   └── CREDITS.md           # licence of every asset
│   └── engine/                  # GENERATED by the wasm build (git-ignored)
│
├── supabase/                    # (Milestone 9) SQL migrations, RLS policies
│   └── migrations/
├── tools/                       # helper scripts (serve.sh, build-wasm.sh)
├── netlify.toml                 # (Milestone 10)
└── build/                       # GENERATED, git-ignored (build/native, build/wasm)
```

## 3. How native and WebAssembly builds share the same logic

1. `engine/CMakeLists.txt` defines **one** static library, `deadair_core`, from the
   same source files for every compiler.
2. The root `CMakeLists.txt` checks the platform:

   ```cmake
   add_subdirectory(engine)            # always
   if(EMSCRIPTEN)
       add_subdirectory(wasm)          # Embind module → web/engine/
   else()
       add_subdirectory(native)        # deadair_cli
       enable_testing()
       add_subdirectory(tests)         # deadair_tests + playthrough tests
   endif()
   ```
3. Builds are selected with **CMake presets** (`CMakePresets.json`):

   | Preset | Toolchain | Output |
   |---|---|---|
   | `gcc-debug` | `g++` (Ninja) | `build/gcc-debug/` CLI + 27 CTests, `-Werror`, ASan + UBSan |
   | `clang-debug` | `clang++` (Ninja) | `build/clang-debug/` CLI + 27 CTests, `-Werror`, ASan + UBSan |
   | `wasm-debug` | `emcmake` / Emscripten 7.0.4 (Ninja) | `build/wasm-debug/` → `web/engine/deadair.{js,wasm}` (~6.89 MiB `.wasm`), `-Werror`, `-sASSERTIONS=1` |
   | `wasm-release` | `emcmake` / Emscripten 7.0.4 (Ninja) | `build/wasm-release/` → `web/engine/deadair.{js,wasm}` (`471.7 KiB` `.wasm`, `41.1 KiB` `.js`), `-O3 -flto -sASSERTIONS=0 -g0` |

4. Emscripten link flags (implemented in `wasm/CMakeLists.txt`):
   `-lembind -sMODULARIZE=1 -sEXPORT_NAME=createDeadAirModule -sENVIRONMENT=web,node
   -sALLOW_MEMORY_GROWTH=1 -sNO_EXIT_RUNTIME=1` plus `-sASSERTIONS=1` in Debug
   and global `-fwasm-exceptions` in `CMakeLists.txt` (exceptions only as a safety
   net in the bindings layer; see §8). Output files (`web/engine/deadair.js`,
   `web/engine/deadair.wasm`) are generated artifacts and git-ignored.
5. **Rule:** `engine/` never contains `#ifdef __EMSCRIPTEN__`. Anything
   platform-specific belongs in `native/` or `wasm/`.

## 4. Engine components (C++ responsibilities)

The engine separates **content** (immutable story definitions in `ContentLibrary`)
from **state** (one authoritative `GameState` owned exclusively by `GameManager`).
Managers do **not** duplicate player progress; each manager is stateless and
operates on `(const ContentLibrary&, GameState&)`.

| Component | Responsibility | Status |
|---|---|---|
| `GameState` | Single authoritative record of player progress (started, phase, current location/scene/node/character/ending, accusation & finalization state, discovered evidence, visited & unlocked locations, interrogated characters, flags, trust, decision log, transient UI hints). | **Implemented (M2–M3)** |
| `ContentLibrary` | Immutable definitions: characters, locations, clues, scenes, dialogue nodes, endings, prioritized ending rules, starting location/scene, and optional `CaseSolutionDef`. | **Implemented (M1–M3)** |
| `ContentRegistry` | `buildDefaultContent()` (complete M6 production story assembled from `ProductionWorld.cpp` + `Scenes*.cpp`), `buildPrototypeContent()` (M2 Felix prototype), and `buildSyntheticEndingTestContent()` (M3 isolated test fixture). | **Implemented (M1–M6)** |
| `StoryValidator` | Validates IDs, uniqueness, starting location/scene, optional `CaseSolutionDef`, ending rules, and cross-references before `newGame()`. | **Implemented (M2–M3)** |
| `GameManager` | **Facade and coordinator.** The only class hosts talk to. Owns `ContentLibrary`, `GameState`, and managers; routes string-ID commands; serializes `getView()` and `getRunSummary()`. | **Implemented (M1–M3)** |
| `StoryManager` | Coordinates `startStory()`, scene transitions (with chained `GoToScene` depth guard), location travel scenes, and character interrogations. | **Implemented (M2)** |
| `DialogueManager` | Node-level dialogue flow, condition-filtered choices, choice/advance validation, decision logging, and `TextChunker` chunk generation. | **Implemented (M2)** |
| `CharacterManager` | Character lookup, location presence checks, interrogation start, and interrogated tracking. | **Implemented (M2)** |
| `EvidenceManager` | Clue discovery at current location, duplicate/wrong-location rejection, effect clue grants, and inventory listing. | **Implemented (M2)** |
| `LocationManager` | Location lookup, unlock/visited tracking, and travel validation. | **Implemented (M2)** |
| `DecisionManager` | Data-driven `Condition` evaluation and `Effect` application against `GameState`. | **Implemented (M2)** |
| `EndingManager` | Priority-based evaluation of `EndingRule`s via `DecisionManager`; rejects missing references, zero matches, and equal-priority ties (`ResultCode::Ambiguous`). | **Implemented (M3)** |
| `ScoreManager` | Deterministic Best Detective scoring (`ScoreConfig`, `formulaVersion = "1.0-provisional"`), independent Speedrun eligibility, host-supplied duration validation, and `FinalRunResult` JSON serialization. | **Implemented (M3)** |
| `TextChunker` | Splits dialogue into ~4-word groups while preserving punctuation and word order. | **Implemented (M1)** |
| `JsonWriter` | Write-only, escaped JSON builder with structural misuse detection. | **Implemented (M1)** |
| `SaveSerializer` | Deterministic versioned text serialization (`DEADAIR_SAVE_V1`) with FNV-1a 64-bit checksum, version/content checks, full `ContentLibrary` validation, and atomic all-or-nothing restore. | **Implemented (M7)** |

### 4.1 Core data model (sketch)

```cpp
namespace deadair {

enum class ConditionType { HasClue, LacksClue, FlagSet, FlagNotSet,
                           TrustAtLeast, VisitedLocation };
struct Condition { ConditionType type; std::string id; int value = 0; };

enum class EffectType { AddClue, SetFlag, ClearFlag, ChangeTrust,
                        UnlockLocation, RevealSecret, PlayCue, GoToScene };
struct Effect { EffectType type; std::string id; int value = 0; };

struct Choice {
    std::string id;                    // stable ID used by the UI ("ask_invitation")
    std::string text;
    std::vector<Condition> conditions; // ALL must pass for the choice to be visible
    std::vector<Effect> effects;
    std::string nextNodeId;            // empty = end of scene
};

struct DialogueNode {
    std::string id;
    std::string speakerId;             // "" = narrator
    std::string expression;            // "calm", "nervous", …
    std::string text;
    std::vector<Effect> onEnter;
    std::vector<Choice> choices;       // empty = linear line, use nextNodeId
    std::string nextNodeId;
};

struct Scene {
    std::string id, locationId, backgroundId, startNodeId;
    std::vector<DialogueNode> nodes;
};

struct EndingRule {                    // evaluated in priority order, first match wins
    std::string endingId;
    std::string accusedId;             // "*" = any suspect
    std::vector<Condition> conditions;
    int minCluesFound = 0;
};

} // namespace deadair
```

Conditions and effects are plain data, so story designers add content without
writing new C++ logic, and every rule is visible and testable.

### 4.2 Game phases (engine state machine)

```mermaid
stateDiagram-v2
    [*] --> NotStarted
    NotStarted --> Scene: newGame()
    Scene --> Scene: advance() / choose()
    Scene --> Investigation: scene ends (return to hub)
    Investigation --> Scene: travelTo() / examine() / talkTo()
    Investigation --> Accusation: openAccusation() (when unlocked)
    Scene --> Ending: story-triggered ending (e.g. Dead Air)
    Accusation --> Ending: accuse()
    Ending --> [*]
```

Menus, settings and the leaderboard are **presentation screens** handled in JS;
they do not exist in the engine.

## 5. C++ ↔ JavaScript communication boundary

### 5.1 Principles

1. **Commands in, snapshots out.** JS sends small commands with primitive
   arguments (strings, ints). After every command, JS asks for a **view snapshot**:
   a JSON string describing everything the UI needs to draw.
2. **One facade.** Only `GameManager` is exposed through Embind (as `DeadAirEngine`).
   No managers, vectors or structs cross the boundary → no Embind memory leaks
   (no `.delete()` bookkeeping in JS).
3. **IDs, not indexes.** Choices, clues and locations are referenced by stable
   string IDs, so a stale UI can never pick the wrong option.
4. **Engine validates everything.** Invalid commands (unknown ID, wrong phase,
   locked choice) are rejected and return `false`; the reason is in `lastError`.
5. **Never throw across the boundary.** The bindings wrap calls in `try/catch`.
6. **Versioned contract.** The snapshot contains `apiVersion`; the bridge checks it.

### 4.3 Accusation, ending resolution, and scoring (implemented in M3)

1. **Accusation workflow:**
   - A case configures its hidden culprit and unlock rules in `CaseSolutionDef`
     (`correctSuspectId`, `minCluesToOpenAccusation`, `openConditions`). Unresolved
     production/prototype content leaves `correctSuspectId` empty; `openAccusation()`
     and `accuse()` reject attempts with `ResultCode::InvalidState` rather than
     inventing a culprit. `correctSuspectId` is **never** serialized into `getView()`
     or `getRunSummary()`.
   - `openAccusation()` requires `GamePhase::Investigation`, a configured solution,
     at least one suspect, and all clue/condition requirements; it transitions to
     `GamePhase::Accusation`.
   - `accuse(suspectId)` requires `GamePhase::Accusation`, validates `suspectId` is a
     known character with `isSuspect == true`, computes correctness against
     `CaseSolutionDef`, calls `EndingManager::evaluate(...)`, and on success records
     the accusation and transitions to `GamePhase::Ending` (`runCompleted = true`).
     Repeated accusations after completion are rejected.
2. **Ending resolution (`EndingManager`):**
   - Evaluates every `EndingRule` (`minCluesFound`, optional `maxCluesFound`,
     `accusedId` or `"*"`, `AccusationMatch`, and `DecisionManager::evaluateConditions`).
   - Picks the unique matching rule with the highest integer `priority`.
   - Rejects invalid configurations (`UnknownId`/`InvalidArgument`), zero matches
     (`InvalidState`), and equal-highest-priority ties (`ResultCode::Ambiguous`).
3. **Host-supplied timing & independent scoring (`ScoreManager`):**
   - The engine never reads the system clock. After reaching `GamePhase::Ending`,
     the host supplies active elapsed time via `finalizeRun(elapsedMilliseconds)`
     (negative values rejected with `InvalidArgument`; repeated finalization rejected).
   - **Best Detective score** (`ScoreConfig`, `formulaVersion = "1.0-provisional"`),
     strictly independent of duration:
     - `discoveredClues × 50 + visitedLocations × 25 + interrogatedCharacters × 30`
     - Plus, when `completed`: `+ 100` (completion), `+ 500` (if `accusationCorrect && EndingDef::countsAsSolved`),
       `+ 100` (if all clues found), `+ 50` (if all locations visited), and
       `+ EndingDef::scoreBonus` (if > 0).
   - **Speedrun eligibility:** true **only** when `finalized && completed &&
     accusationCorrect && EndingDef::countsAsSolved && !endingId.empty() &&
     !accusedSuspectId.empty() && completionDurationMs > 0`. Zero-duration runs
     finalize for Best Detective score but are **not** speedrun-eligible; incorrect
     accusations and failed-case endings (`dead_air`) never qualify regardless of speed.

### 5.2 Exposed API (implemented in `wasm/Bindings.cpp` + `GameManager`)

| Embind symbol / method | Return type (JS) | Purpose | Status |
|---|---|---|---|
| `Module.createProductionEngine()` | `DeadAirEngine` (`std::unique_ptr`) | Creates a `GameManager` backed by the complete M6 `buildDefaultContent()` production story | **Implemented (M6)** |
| `Module.createPrototypeEngine()` | `DeadAirEngine` (`std::unique_ptr`) | Creates a `GameManager` backed by the isolated M2 `buildPrototypeContent()` (retained for `dev-smoke.html` and diagnostic tests) | **Implemented (M4)** |
| `new Module.DeadAirEngine()` | `DeadAirEngine` | Creates a `GameManager` backed by `buildDefaultContent()` | **Implemented (M1–M6)** |
| `engine.delete()` | `void` | Releases the C++ `GameManager` instance cleanly (Embind ownership) | **Implemented (M4)** |
| `newGame()` | JSON `Result` string | Validate content, reset `GameState`, start story | **Implemented (M2–M4)** |
| `advance()` | JSON `Result` string | Continue a linear dialogue line | **Implemented (M2–M4)** |
| `choose(choiceId)` | JSON `Result` string | Pick an available dialogue choice | **Implemented (M2–M4)** |
| `travelTo(locationId)` | JSON `Result` string | Move to an unlocked location | **Implemented (M2–M4)** |
| `inspectEvidence(evidenceId)` | JSON `Result` string | Inspect and discover evidence at current location | **Implemented (M2–M4)** |
| `interrogate(characterId)` | JSON `Result` string | Start interrogation with character at current location | **Implemented (M2–M4)** |
| `openAccusation()` | JSON `Result` string | Enter final accusation phase when requirements are met | **Implemented (M3–M4)** |
| `accuse(suspectId)` | JSON `Result` string | Evaluate suspect accusation and resolve ending | **Implemented (M3–M4)** |
| `finalizeRun(elapsedMs)` | JSON `Result` string | Record host-supplied duration and finalize score/speedrun | **Implemented (M3–M4)** |
| `getView()` | JSON snapshot string | Full player-facing view snapshot (`apiVersion: 1`; never exposes secret solution) | **Implemented (M1–M4)** |
| `getRunSummary()` | JSON summary string | `FinalRunResult` JSON (never exposes secret solution) | **Implemented (M3–M4)** |
| `isAccusationAvailable()` | `bool` | Whether accusation requirements are currently satisfied | **Implemented (M3–M4)** |
| `getLastError()` / `getLastErrorCode()` | `string` | Human-readable reason & code for last failure | **Implemented (M1–M4)** |
| `getVersion()` | `string` | Engine semantic version | **Implemented (M1–M4)** |
| `exportSave()` | JSON string (`{ok,code,message,payload}`) | Export opaque versioned C++ save payload (`DEADAIR_SAVE_V1`) | **Implemented (M7)** |
| `importSave(saveData)` | JSON `Result` string | Atomically validate and restore C++ `GameState` from opaque payload | **Implemented (M7)** |
| `getContentVersion()` / `getSaveFormatVersion()` | `string` / `int` | Content & save compatibility versions | **Implemented (M7)** |

All command wrappers in `wasm/Bindings.cpp` serialize `deadair::Result` via
`JsonWriter` into `{"ok":bool,"code":string,"message":string}` and catch any
unexpected C++ exceptions before they can cross into JavaScript. Internal
managers, `GameState`, `ContentLibrary`, and `CaseSolutionDef` are never exposed.

### 5.2.1 WASM Verification Harnesses (M4)
- **Node.js smoke test (`tools/wasm_smoke_test.cjs`):** loads `web/engine/deadair.js`,
  instantiates `Module.createPrototypeEngine()`, runs the full M2 Felix Marr
  prototype sequence (including locked-choice rejection before evidence discovery),
  validates JSON snapshots and `apiVersion`, and releases the handle in `finally`
  via `engine.delete()`.
- **Minimal browser diagnostic page (`web/dev-smoke.html`, `web/js/dev-smoke.js`):**
  development-only page served over HTTP (`python3 -m http.server --directory web`)
  that loads `deadair.js` + `deadair.wasm`, exercises C++ commands, prints raw
  formatted `getView()` JSON, and releases the engine cleanly.

Embind registration will look like this — glue only, no logic:

```cpp
EMSCRIPTEN_BINDINGS(dead_air) {
    emscripten::class_<deadair::GameManager>("DeadAirEngine")
        .constructor<>()
        .function("newGame", &deadair::GameManager::newGame)
        .function("getView", &deadair::GameManager::getView)
        .function("choose",  &deadair::GameManager::choose)
        // …
        ;
}
```

### 5.3 View snapshot (draft schema)

```json
{
  "apiVersion": 1,
  "phase": "scene",
  "scene": { "id": "studio_arrival", "locationId": "studio",
             "background": "studio_night", "changed": true },
  "line": {
    "speakerId": "nora", "speakerName": "Nora Vale", "expression": "calm",
    "voicePitch": 1.0,
    "text": "You took your time, Detective. The signal started at 2:17.",
    "chunks": ["You took your time,", "Detective. The signal started", "at 2:17."]
  },
  "choices": [ { "id": "ask_invitation", "text": "Who invited you here?", "unlockedByClue": false } ],
  "canAdvance": false,
  "locations": [ { "id": "studio", "name": "Broadcasting Studio", "unlocked": true, "visited": true } ],
  "hotspots": [],
  "charactersPresent": [ "nora", "felix" ],
  "evidence": [ { "id": "invitation_card", "name": "Invitation Card", "description": "…", "image": "…" } ],
  "newEvidence": [ "invitation_card" ],
  "audioCues": [ "static_burst" ],
  "accusationAvailable": false,
  "ending": null,
  "error": null
}
```

*(Dialogue text above is placeholder, not canon.)*

### 5.4 Responsibility split

| C++ engine decides | JavaScript does |
|---|---|
| Which scene/line/speaker/expression is current | Draw background, portrait, dialogue box |
| Which choices are visible (clue/flag conditions) | Highlight, keyboard navigation, click handling |
| How text is split into ~4-word chunks | Reveal chunks on a timer, play a blip per chunk |
| Which clues are discovered and when | Show inventory UI and "new evidence" toast |
| Location unlocking, hotspot availability | Location map/selection screen |
| Accusation availability and the resulting ending | Accusation screen UI, ending screen |
| Score, run summary, decision log | Display score; send summary to Supabase |
| `scene.changed` / which audio cue to play | Fade transition, Web Audio playback, mute |
| Save data contents | Storing the save string in `localStorage` |
| — | Menus, settings, leaderboard screens, timers |

### 5.5 Browser presentation layer (implemented in M5, upgraded in M6)

The browser UI in `web/` uses vanilla HTML5, CSS3, and ES modules with zero
frameworks and zero duplicated game logic:

| Module | Path | Responsibility |
|---|---|---|
| Entry & coordinator | `web/js/main.js` | Wires engine adapter (`initProductionEngine()` on `New Investigation`), renderer, dialogue, audio, input, transitions, settings, run timer (`performance.now()` → `finalizeRun`), and `commandBusy` double-fire guard |
| Engine adapter | `web/js/engine.js` | **Sole Embind consumer** (`DeadAirEngineAdapter`): loads `createDeadAirModule`, exposes `initProductionEngine()` & `initPrototypeEngine()`, executes C++ commands, parses JSON results & `getView()`, releases via `engine.delete()` |
| Asset manifest | `web/js/assets.js` | Maps all 5 background IDs (`bg_main_menu`, `bg_broadcasting_studio`, `bg_audio_archive`, `bg_basement`, `bg_records_office`) and 6 character portraits (`nora_vale`, `felix_marr`, `saira_rahman`, `jonah_pike`, `arthur_hale`, `evelyn_voss` + expression slots) to local files with SVG fallbacks |
| DOM renderer | `web/js/renderer.js` | Pure view projection from `getView()` JSON into Main Menu, HUD, stage background, static character portrait, dialogue box, choices, Investigation panel (`Make Final Accusation` when C++ sets `accusationAvailable`), Final Accusation screen (suspect selection + confirmation), Ending & Final Score screen, and Evidence drawer |
| Dialogue revealer | `web/js/dialogue.js` | Reveals C++-provided `view.line.chunks` (~4 words) at configurable interval (150–450 ms, default 290 ms); instant `skipToEnd()`; deduplicates identical lines so re-renders never replay text or audio |
| Audio synthesizer | `web/js/audio.js` | 100% local procedural Web Audio engine: ~32 ms speaker-pitched dialogue blips, evidence chime, radio-static transition sweep, smooth per-location/screen procedural ambience, and ending stings; Global Mute + Master/Dialogue/Ambient volume sliders; bounded non-blocking `unlock()` |
| Transitions | `web/js/transitions.js` | Compares previous vs next `(locationId, backgroundId)` and entry into `ending` phase; runs input-locked fade-out (~450 ms / ~140 ms reduced motion) → **2000 ms black hold** (concurrent background preload) → DOM swap → fade-in |
| Input controls | `web/js/controls.js` | `ArrowUp`/`ArrowDown` choice highlight & focus, `Enter`/`Space` reveal-or-select-or-advance (preventing Space scroll & button double-fire), `Escape` closes drawers/modals |
| Local settings | `web/js/settings.js` | Persists sound toggle, volume, reveal interval, and reduced-motion preference in `localStorage` + IndexedDB mirror without touching C++ game state |
| Local storage | `web/js/local-storage.js` | IndexedDB (`dead_air_local_db`) for `saves` (sequential latest-wins autosave + 3 isolated manual slots), `completed_runs`, and `settings`; pure Best Detective / Fastest Speedrun ranking & validated JSON backup export/import |
| Save/Load UI | `web/js/saves-ui.js` | Dark-noir Save/Load modal showing read-only Autosave strip + 3 manual save slots with inline overwrite/delete confirmations |
| Local leaderboard UI | `web/js/leaderboard.js` + `web/css/leaderboard.css` | Tabbed Best Detective / Fastest Speedrun local archive modal (explicitly labelled local-only) + JSON backup export/import + Ending screen local run save with per-run UUID duplicate prevention |

- **M6 production assets:** cohesive original dark-noir backgrounds for all 4
  station rooms + Main Menu and portraits for all 5 suspects + historical
  `evelyn_voss`, tracked in `web/assets/CREDITS.md` and mapped centrally in
  `web/js/assets.js`.
- **M8 Release verification:** Verified in real headless Google Chrome via
  `node tools/chrome_e2e_test.mjs` against `python3 tools/serve_local.py` (0
  console errors, 0 failed requests, 3 responsive viewports, real Release WASM,
  settings persistence, autosave/manual slot/Continue across real reloads, full
  playthrough to *The Last Broadcast*, Local Leaderboard persistence, and
  `dev-smoke.html`), alongside `tools/release_qa_check.mjs` (0 external runtime
  dependencies) and 27/27 GCC & Clang CTests.

## 6. Native host

`deadair_cli` (`native/main.cpp`, `native/ScriptRunner.h/.cpp`) is a developer and
testing host. Terminal I/O, filesystem reads, and `std::chrono` timing live here
rather than inside `deadair_core`.

- **Default mode (`deadair_cli`):** prints the initial JSON view snapshot to `stdout`
  and exits 0 (used by `test_cli_smoke`).
- **Interactive mode (`deadair_cli --interactive`):** plays the complete M6
  production mystery in the terminal (`--interactive --prototype` retains the
  isolated M2 Felix prototype), supporting `help`, `new`, `status`, `look`,
  `travel`, `inspect`, `talk`, `choose`, `advance`, `open_accusation`, `accuse`,
  `finalize`, `view`, and `quit`, measuring elapsed time via `std::chrono::steady_clock`.
- **Script mode (`deadair_cli --script <file>`):** runs a plain-text command script
  with `#` comments, `dataset <prototype|synthetic|default>`, gameplay commands,
  `finalize <ms|auto>`, and `expect_*` assertions (`expect_phase`, `expect_location`,
  `expect_clue`, `expect_flag`, `expect_choice_locked`, `expect_ending`,
  `expect_accused`, `expect_accusation_correct`, `expect_score`,
  `expect_speedrun_eligible`, `expect_duration`, `expect_finalized`). Any error
  reports `<file>:<line>` and exits non-zero. All nine scripts in
  `tests/playthroughs/` (4 M6 production + 4 M3 synthetic + 1 M2 prototype) run
  automatically in CTest.

## 7. Local Persistence (M7) & Optional Future Online Services

### Local Browser Persistence (Implemented in Milestone M7 — Active)
- **100% offline/local:** Zero network requests; runs entirely on `localhost` in Chrome/Firefox.
- **C++ Save Core:** `SaveSerializer` (`DEADAIR_SAVE_V1`, FNV-1a 64-bit checksum, version/content checks, atomic restore) exposed via `GameManager::exportSave()` / `importSave()` and Embind.
- **IndexedDB (`dead_air_local_db`):** `saves` (`autosave` + 3 manual slots `slot_1`..`slot_3`), `completed_runs` (authoritative C++ `FinalRunResult` records ranked locally for Best Detective and Fastest Speedrun, with JSON backup export/import), and `settings` mirror. See `docs/LOCAL_STORAGE.md`.

### Optional Future Online Services (Disconnected / Deferred)
- Remote Supabase/Netlify integration is **not** used by the active local browser application (no Supabase modules are imported or loaded by `web/index.html` / `web/js/main.js`). Optional database SQL scaffolding created earlier in `supabase/` remains unused on disk for potential future online milestones.
- Publish directory: `web/` (containing the generated `web/engine/` files).
- Netlify's build image does not include Emscripten, so the WASM module is built
  by GitHub Actions (or locally) and deployed as static files.

## 8. Decisions log

| # | Decision | Rationale | Alternatives considered |
|---|---|---|---|
| D1 | Single static library shared by all builds | Guarantees native tests exercise the browser logic | Separate code paths (rejected: drift) |
| D2 | One Embind facade class, JSON snapshot out | Avoids Embind vector/struct lifetime bugs; easy to debug; identical output in native | Embind `value_object`/`register_vector` (more glue, manual `.delete()`) |
| D3 | Engine writes JSON, never parses it | No JSON library dependency in C++ | nlohmann/json (extra dependency) |
| D4 | Story content as C++ data tables | Keeps content in C++; no file loading in WASM; compile-time checked | JSON content files + parser (possible later if writers need it) |
| D5 | String IDs for all content | Readable content, stable save files, safe UI commands | Integer indexes (fragile) |
| D6 | Deterministic engine, time injected by host | Reproducible tests and speedruns | Engine reads clock (untestable) |
| D7 | Errors via return values; bindings catch exceptions | Exceptions in WASM are opt-in; simpler for students | Exceptions throughout |
| D8 | Text chunking in C++ | Rule is testable; JS only animates | Chunking in JS |
| D9 | No bundler, ES modules served directly | Fewer tools; Emscripten supports `EXPORT_ES6` | Vite/webpack (unnecessary for now) |
| D10 | In-house test helper + CTest | Zero dependencies, works offline | doctest/GoogleTest (can be adopted later) |
| D11 | Story content is data-driven and ending rules are data | Engine can be built before the story canon is finalized | Hard-coded story logic |
| D12 | Single authoritative `GameState` owned by `GameManager`; stateless managers (M2) | Prevents split/stale progress across managers; deterministic `std::vector`/`std::map` ordering; trivially testable | Per-manager state copies (rejected: sync bugs) |
| D13 | Isolate M2 prototype in `buildPrototypeContent()`, keep `buildDefaultContent()` empty (M2) | Allows full end-to-end testing without polluting production content or inventing unresolved canon | Putting prototype inside default content (rejected: risk of shipping placeholder text) |
| D14 | Isolate M3 ending tests in `buildSyntheticEndingTestContent()` with fictional suspects & configurable `CaseSolutionDef` (M3) | Verifies all 4 ending slots, accusation workflow, and scoring without hardcoding canonical suspects or spoilers | Hardcoding a canon culprit before canon lock (rejected: breaks story rules) |
| D15 | Priority-based `EndingManager` with explicit `ResultCode::Ambiguous` on equal-priority ties (M3) | Catches conflicting ending rule configurations deterministically instead of silently picking insertion order | First-match-wins silently masking rule overlap |
| D16 | Independent Best Detective score and Speedrun eligibility; host-supplied `finalizeRun(elapsedMs)` with `duration > 0` required for speedrun (M3) | Keeps engine clock-free and deterministic; prevents wrong or zero-ms runs from qualifying for speedruns | Engine-internal clock or score coupled to completion time |
| D17 | Embind returns JSON-serialized `Result` strings + `std::unique_ptr` factories (`createProductionEngine()`, `createPrototypeEngine()`); modularized UMD output (`web,node`) without `SINGLE_FILE` (M4, M6) | Single JS/WASM artifact works natively in both browsers and Node.js smoke tests; zero internal structs cross Embind; explicit `engine.delete()` ownership | Exposing `Result`/`ContentLibrary` structs or separate Node/browser builds |
| D18 | `EndingDef::countsAsSolved` gates solved-case score bonus and speedrun eligibility (M6) | Prevents players from cheesing the speedrun leaderboard by rushing `dead_air` (1-clue lucky guess) without proving the case | Checking `accusationCorrect` alone regardless of ending outcome |
| D19 | Versioned line-based `SaveSerializer` (`DEADAIR_SAVE_V1`) with FNV-1a 64-bit checksum + IndexedDB local persistence & local leaderboard (M7) | Zero external parser dependencies, atomic validation preventing partial restores, sequential latest-wins autosave queue preventing async race conditions, and 100% offline localhost Chrome play with zero remote services | Parsing JSON inside C++ or coupling local play to cloud backends |

## 9. Technical risks

| # | Risk | Impact | Mitigation |
|---|---|---|---|
| R1 | ~~Emscripten is not installed~~ **Resolved (M4 & M8):** Emscripten 7.0.4 installed in `$HOME/.local/share/emsdk`; `wasm-release` (`-O3 -flto -g0 -sASSERTIONS=0`) shrinks `deadair.wasm` from `6.89 MiB` → **`471.7 KiB`** (`deadair.js` `41.1 KiB`) | — | Both `wasm-debug` and `wasm-release` presets verified |
| R2 | ~~Story canon has gaps~~ **Resolved (M6):** Complete canon locked in `docs/STORY_BIBLE.md` & `docs/STORY_CANON.md` and implemented in `buildDefaultContent()` | — | Validated by `StoryValidator` + 4 production ending playthroughs |
| R3 | Very new local toolchain (GCC 16, Clang 23, CMake 4.4) vs. older teammate/CI toolchains | "Works on my machine" | Strict C++17, `CMAKE_CXX_EXTENSIONS OFF`, `cmake_minimum_required(VERSION 3.20)`, CI with g++ and clang++ |
| R4 | emcc is Clang-based; code that only works on GCC breaks the web build | WASM build failures | Build/test with clang++ natively too |
| R5 | Embind memory/lifetime issues | Leaks or crashes in browser | Expose only one facade and primitives (D2) |
| R6 | C++ exceptions disabled by default in Emscripten | Silent aborts | Return-value errors (D7); `-fwasm-exceptions` in bindings as a safety net |
| R7 | JS animations and C++ state get out of sync (double input, input during fades) | Skipped lines, broken transitions | Input lock during transitions; IDs instead of indexes; engine rejects invalid commands |
| R8 | Browser autoplay policy blocks audio | No blips on first load | Create/resume `AudioContext` on first click/keypress (menu "Start") |
| R9 | `file://` cannot load `.wasm` | "Game doesn't start" for teammates | Always serve via `python3 -m http.server` or `emrun`; document in README |
| R10 | Leaderboard cheating (client computes score) | Fake scores | RLS + DB check constraints + validating RPC; accepted as residual risk for a university project; optional future server replay of decision log |
| R11 | Public Supabase key misuse | Spam / data tampering | RLS, insert-only via RPC, nickname length/character limits, no update/delete |
| R12 | Netlify cannot build WASM natively | Deployment friction | Build in GitHub Actions (`setup-emsdk`) or locally; deploy static files |
| R13 | Art/audio production and licensing (incl. AI-generated art policies) | Missing or non-compliant assets | Placeholders first; `web/assets/CREDITS.md`; confirm university policy |
| R14 | C++ content files become large | Hard to maintain | Split by location/scene; 600-line limit; validator tests |
| R15 | Scope creep (many branches × 4 endings) | Missed deadline | Vertical slice first; content budget per location; roadmap gates |
| R16 | Local branch is 1 commit ahead of `origin/main` ("removed everything") | Confusing history for teammates | Team to decide when to push; no automatic pushes |
