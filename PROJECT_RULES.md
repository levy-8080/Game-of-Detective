# DEAD AIR — Project Rules

These rules apply to every contributor (human or AI assistant). If a rule blocks
good engineering, raise it in `docs/OPEN_QUESTIONS.md` instead of silently breaking it.

---

## 1. Golden rules

1. **All game logic lives in C++.** Story flow, choice availability, clue discovery,
   flags, character state, accusation evaluation, endings and scoring are C++ only.
2. **JavaScript is presentation only.** JS renders state, plays sound, animates,
   handles input and talks to Supabase. JS never decides *what happens* in the story.
3. **The engine is platform-independent.** Code in `engine/` must compile with
   `g++`, `clang++` and `em++` with no `#ifdef __EMSCRIPTEN__` and no browser,
   terminal or file-system dependencies.
4. **Story canon is sacred.** Never invent or change established story facts in code
   or docs without updating `docs/STORY_CANON.md` and getting approval from the
   project lead. Unconfirmed ideas must be labelled `[PROPOSED]`.
5. **No secrets in the repository.** Never commit Supabase secret / service-role keys,
   passwords or tokens. Only the public (publishable / anon) key may appear in
   frontend code, and only once Row Level Security is configured.
6. **Inspect before you overwrite.** Never overwrite or delete an existing file
   without reading it first.

## 2. Technology constraints

| Allowed | Not allowed |
|---|---|
| C++17 (standard library only in `engine/`) | C++20/23 features (keep emcc + student compatibility) |
| CMake ≥ 3.20, Emscripten, Embind | Unity, Unreal, Godot, Phaser, other game engines |
| HTML, CSS, vanilla JS (ES modules) | React/Vue/Angular for the prototype |
| Web Audio API | Heavy JS libraries for things the browser already does |
| Supabase (REST / supabase-js), Netlify | A custom backend server |
| Python 3 `http.server` for local serving | Committing build output (`build/`, generated `.wasm`) |

New dependencies require a short justification in `docs/ARCHITECTURE.md` (§ Decisions).

## 3. C++ coding standards

- **Standard:** C++17, `CMAKE_CXX_EXTENSIONS OFF`, warnings enabled
  (`-Wall -Wextra -Wpedantic`). New code must compile warning-free.
- **Namespace:** everything in `engine/` is inside `namespace deadair`.
- **Naming:**
  - Classes / structs / enums: `PascalCase` (`EvidenceManager`, `ClueDef`)
  - Functions and local variables: `camelCase` (`hasClue`, `nextNodeId`)
  - Member variables: `m_` prefix (`m_discoveredClues`)
  - Constants: `kPascalCase` (`kMaxNicknameLength`)
  - Content IDs (clues, nodes, characters…): `lower_snake_case` strings (`felix_edit_log`)
- **Files:** one main class per `.h`/`.cpp` pair, file named after the class.
  Headers use `#pragma once`. Target ≤ 400 lines per file; 600 is a hard limit.
- **Headers:** never `using namespace std;` in a header. Include what you use.
- **Memory:** no raw `new`/`delete`. Use values, `std::vector`, `std::unordered_map`,
  `std::unique_ptr` only if truly needed.
- **No mutable globals.** State belongs to objects owned by `GameManager`.
- **No I/O in the engine.** No `std::cin`, `std::cout`, files, clocks or randomness in
  `engine/`. Time is passed in by the host. The game is deterministic.
- **Error handling:** engine functions report failure through return values
  (`bool` / `Result`) plus a readable error message. Exceptions must never cross the
  C++ ↔ JavaScript boundary; the bindings layer catches everything.
- **Comments:** explain *why*, not *what*. Every public class gets a short header
  comment describing its responsibility.
- **Simplicity:** code must be understandable by first-year C++ students. Avoid
  template metaprogramming, deep inheritance, and design patterns that are not
  clearly needed.

## 4. JavaScript / CSS standards

- Vanilla ES modules, no bundler, no transpiler. Target current evergreen browsers.
- Only `web/js/engine-bridge.js` may touch the WebAssembly module directly.
- Never compute story outcomes, scores or choice availability in JS.
- `camelCase` for functions/variables, `kebab-case` for file names and CSS classes.
- Respect accessibility settings (`prefers-reduced-motion`, mute, text speed).

## 5. Story content rules

- Story content is authored as C++ data tables in `engine/src/content/`.
- Every ID referenced in content must exist; the `StoryValidator` and its tests enforce this.
- Every ending must be reachable by at least one scripted playthrough test.
- Changes to facts → update `docs/STORY_CANON.md` first, code second.

## 6. Testing rules

- Every manager has unit tests in `tests/`.
- Every bug fix adds a test that would have caught it.
- All four endings have scripted playthrough tests (`tests/playthroughs/`).
- `ctest` must pass (native build, both g++ and clang++) before merging.

## 7. Git workflow

- `main` must always build and pass tests.
- Work on short-lived branches: `feature/…`, `fix/…`, `docs/…`, `content/…`.
- Commit messages follow Conventional Commits:
  `feat(engine): add EvidenceManager`, `fix(web): stop double advance on Enter`,
  `docs: update story canon`, `test: add dead-air playthrough`.
- Small, focused commits. Do not mix refactors with features.
- Do not push, force-push or rewrite shared history without the team's agreement.

## 8. Documentation rules

- Architecture changes → update `docs/ARCHITECTURE.md` in the same commit.
- Resolved open questions → move the answer into the relevant doc and mark the
  question as resolved in `docs/OPEN_QUESTIONS.md` (do not delete it).
- Milestone completion → tick it in `docs/DEVELOPMENT_ROADMAP.md`.
