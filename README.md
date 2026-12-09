# DEAD AIR

> *"Some voices should never have been heard."*

A complete, choice-driven 2D detective thriller set in Blackwood (2026), built
with a shared **C++17** game engine (`deadair_core`) compiled both natively
(GCC & Clang) and to optimized **WebAssembly** (`-O3 -flto`, `471.7 KiB` `.wasm`)
for **100% local Chrome play over `localhost`** with zero cloud dependencies.

## Project status

**All Milestones M1–M8 Complete (Local Chrome Release Verified):**
- **Complete Mystery (`buildDefaultContent()`):** 4 freely explorable locations (`broadcasting_studio`, `audio_archive`, `basement`, `records_office`), 5 suspects (+ historical Evelyn Voss reveal), 14 clues, 6 branching scenes (54 dialogue nodes), and 4 endings (*The Last Broadcast*, *The Wrong Accusation*, *Dead Air*, *The Sixth Voice*).
- **Shared C++17 Engine:** Deterministic story, dialogue, evidence, condition/effect, ending, score, and versioned save/restore (`SaveSerializer`, `DEADAIR_SAVE_V1`) compiled identically by GCC, Clang, and Emscripten.
- **100% Local Browser Experience (`web/`):** Dark-noir visual novel UI, progressive ~4-word dialogue reveal, procedural Web Audio soundscape (dialogue blips, radio static, per-location ambience, ending cues, independent volume sliders), 2-second fade-to-black scene transitions, IndexedDB autosave + 3 manual save slots, Main Menu **Continue**, and Local **Best Detective** / **Fastest Speedrun** leaderboards with JSON backup export/import.
- **Zero External Runtime Dependencies:** Runs completely offline once launched on `127.0.0.1`. No Supabase, Firebase, Netlify, remote APIs, or external CDNs are used.

## Quick Start — Play Locally in Chrome

Only **Python 3** and **Google Chrome** are needed to play the prebuilt release:

```bash
python3 tools/serve_local.py
```

Then open **http://127.0.0.1:8000/** in Chrome (`Ctrl+C` stops the server cleanly).
- Developer WASM diagnostic page: **http://127.0.0.1:8000/dev-smoke.html**
- Custom port: `python3 tools/serve_local.py --port 8080`
- Full gameplay instructions: see [docs/USER_GUIDE.md](docs/USER_GUIDE.md).

## Directory layout

```text
├── engine/      Shared C++17 game engine (deadair_core) — no I/O, clock, or browser APIs
├── native/      Native CLI executable (deadair_cli: JSON, --interactive, --script)
├── tests/       27 CTest suites (unit/integration, SaveSerializer, + 9 scripted playthroughs)
├── wasm/        Embind bindings for Emscripten (createProductionEngine, createPrototypeEngine, save/restore)
├── web/         100% local dark-noir browser frontend (index.html, css/, js/, assets/, engine/, dev-smoke.html)
├── tools/       serve_local.py + Node.js WASM, local storage, QA, and real Chrome E2E tests
└── docs/        User guide, story bible/canon, architecture, roadmap, local storage & environment report
```

## Building & Testing from Source

### Native C++17 (GCC & Clang Debug + ASan/UBSan)

```bash
cmake --preset gcc-debug && cmake --build --preset gcc-debug && ctest --preset gcc-debug --output-on-failure
cmake --preset clang-debug && cmake --build --preset clang-debug && ctest --preset clang-debug --output-on-failure

# Play in the terminal:
./build/gcc-debug/native/deadair_cli --interactive
```

### WebAssembly Release & Debug (Emscripten 7.0.4)

```fish
source $HOME/.local/share/emsdk/emsdk_env.fish

# Optimized production release (471.7 KiB .wasm, 41.1 KiB .js):
emcmake cmake --preset wasm-release && cmake --build --preset wasm-release

# Debug build with runtime assertions:
emcmake cmake --preset wasm-debug && cmake --build --preset wasm-debug
```

### Automated Verification Suites

```bash
node tools/wasm_smoke_test.cjs
node tools/wasm_production_smoke_test.cjs
node tools/web_modules_test.mjs
node tools/local_storage_test.mjs
node tools/release_qa_check.mjs
node tools/chrome_e2e_test.mjs
```

### Code Formatting

```bash
clang-format --dry-run --Werror engine/include/deadair/*.h engine/src/*.cpp \
    engine/src/content/*.h engine/src/content/*.cpp native/*.h native/*.cpp \
    wasm/*.cpp tests/*.h tests/*.cpp
```

## Documentation

- [docs/USER_GUIDE.md](docs/USER_GUIDE.md) — player manual, controls, saves, local leaderboard & troubleshooting
- [PROJECT_RULES.md](PROJECT_RULES.md) — engineering & coding rules
- [docs/PROJECT_BRIEF.md](docs/PROJECT_BRIEF.md) — project overview & scope
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — system design & C++ ↔ JS boundary
- [docs/DEVELOPMENT_ROADMAP.md](docs/DEVELOPMENT_ROADMAP.md) — milestone plan & completion log (M0–M8)
- [docs/STORY_BIBLE.md](docs/STORY_BIBLE.md) — complete locked mystery, timeline, clues, dialogue & endings
- [docs/STORY_CANON.md](docs/STORY_CANON.md) — locked canonical facts
- [docs/LOCAL_STORAGE.md](docs/LOCAL_STORAGE.md) — C++ save format, IndexedDB schema & backup guide
- [docs/OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md) — resolved & deferred questions
- [docs/ENVIRONMENT_REPORT.md](docs/ENVIRONMENT_REPORT.md) — local toolchain & Emscripten report
