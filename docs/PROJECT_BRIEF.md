# DEAD AIR — Project Brief

> *"Some voices should never have been heard."*

| | |
|---|---|
| **Project** | DEAD AIR |
| **Type** | Cinematic, choice-driven 2D detective thriller (visual-novel style) |
| **Context** | University software engineering project |
| **Platform** | Desktop web browsers (WebAssembly), plus a native C++ build for testing |
| **Status** | Milestone 0 — Project initialization (documentation only) |
| **Last updated** | 2026-12-09 |

---

## 1. Vision

A short, replayable detective thriller in which the player investigates an
abandoned radio station that has started broadcasting again, sixteen years after
its star host vanished on air. The player explores four locations, collects
evidence, interrogates five suspects, and makes a final accusation. Choices and
discovered evidence determine which of four endings is reached.

The project is also an exercise in **software engineering**: a clean, tested C++
engine that runs both natively and in the browser via WebAssembly, with a thin
JavaScript presentation layer.

## 2. Story summary (see `STORY_CANON.md` for the authoritative version)

Blackwood, 2026. The town's radio station closed sixteen years ago after its
famous host, **Evelyn Voss**, disappeared during a live broadcast. At exactly
**2:17 AM** the abandoned station starts broadcasting again, and a mysterious
caller tells the police:

> "Detective, I know what happened to Evelyn. But there's something you need to
> understand. She wasn't the only one who disappeared."

Inside the station the detective finds five people — Nora Vale, Felix Marr,
Dr. Saira Rahman, Jonah Pike and Arthur Hale — who all claim they were invited
there that night. All of them have secrets.

## 3. Core gameplay

- Static cinematic backgrounds, character portraits with expressions.
- Dialogue revealed in groups of ~4 words with a short electronic blip.
- Branching dialogue; some options appear only after discovering specific clues.
- Four investigation locations: Broadcasting Studio, Audio Archive, Basement, Records Office.
- 10–15 important clues collected in an evidence inventory.
- Final accusation screen; outcome depends on evidence and earlier decisions.
- Four endings: **The Last Broadcast** (true), **The Wrong Accusation**,
  **Dead Air** (bad), **The Sixth Voice** (secret).
- Fade-to-black scene transitions (~2 s hold).
- Mouse, arrow keys, Enter/Space, and a dialogue-sound mute control.
- Online leaderboards: best detective (score) and fastest correct speedrun.

## 4. Technology choices

| Area | Choice | Reason |
|---|---|---|
| Game engine | C++17 | Course requirement; portable; testable natively |
| Web build | Emscripten → WebAssembly | Runs the same C++ in the browser |
| C++ ↔ JS | Embind (one facade class) | Type-safe, minimal glue code |
| Build | CMake + CMakePresets | One build description for native and WASM |
| Tests | CTest + small in-house test helper | Zero external dependencies |
| UI | HTML + CSS + vanilla JS (ES modules) | No framework needed for a visual novel |
| Audio | Web Audio API (synthesized blips) | No audio files needed for blips; low latency |
| Online data | Supabase (Postgres + RLS) | Leaderboard without a custom backend |
| Hosting | Netlify (static) | Simple static hosting with correct `.wasm` MIME type |
| VCS | Git + GitHub (`levy-8080/Game-of-Detective`) | Existing remote |

## 5. Scope

### In scope
- Complete playable story with all four endings.
- Native C++ build with a command-line debug runner and automated tests.
- Browser build with full presentation layer, settings, and sound.
- Supabase leaderboard (later milestone).
- Netlify deployment (later milestone).

### Out of scope (for this project)
- 3D graphics, walking/movement, animation rigs.
- Multiplayer, accounts/login, payments.
- Voice acting (unless assets become available).
- Mobile-first design (layout should degrade gracefully, but desktop is the target).
- Server-side anti-cheat beyond database constraints (see risks in `ARCHITECTURE.md`).

## 6. Engineering assumptions (made without asking — revisit if wrong)

| # | Assumption |
|---|---|
| A1 | Single-player, English-language game. |
| A2 | Desktop-first; keyboard + mouse. Touch support is a nice-to-have. |
| A3 | Target play time ≈ 30–45 minutes per run; designed for replay. |
| A4 | The game is fully deterministic (no randomness) — reproducible tests and fair speedruns. |
| A5 | Completion time = active play time, excluding menus and paused time. |
| A6 | Story text is authored as C++ data tables (keeps logic and content in C++, avoids a JSON parser and file loading in WASM). |
| A7 | Placeholder art/audio is used until final assets exist; all asset licences are recorded. |
| A8 | Character dialogue blips are synthesized in Web Audio; each character may have its own pitch defined in C++ content. |
| A9 | The team may include several students with mixed experience, so readability beats cleverness. |
| A10 | Supported browsers: current Chrome, Firefox, Edge and Safari. |

## 7. Success criteria

1. The same C++ engine source builds natively (g++ and clang++) and to WebAssembly.
2. All four endings are reachable and covered by automated playthrough tests.
3. JavaScript contains no story decisions or ending/score calculations.
4. The browser game is playable start to finish with mouse or keyboard only.
5. Runs are submitted to Supabase and both leaderboards display correctly, with RLS enforced.
6. The game is publicly deployed on Netlify.
7. Documentation (this folder) accurately describes the final system.
