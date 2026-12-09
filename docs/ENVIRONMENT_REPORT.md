# DEAD AIR — Environment Report

**Last updated:** 2026-12-09 (Milestone M8 — `wasm-release` verified + live Google Chrome headless E2E verified)
**Method:** read-only inspection (`command -v`, `--version`, `git log/status`) plus
official user-local `emsdk` installation in `$HOME/.local/share/emsdk`. No system
packages were installed, no `sudo` was used, and the user's `config.fish` was not
modified.

> [!NOTE]
> Inspection ran inside the assistant's sandboxed shell (hostname `sandbox`), which
> uses the same system binaries as the host. Tools installed only in the user's
> interactive shell profile (e.g. an emsdk activated in `config.fish`) would not be
> visible here — but no emsdk directory was found on disk either (see §4).

## 1. Operating system

| Item | Value |
|---|---|
| OS | CachyOS Linux (Arch-based, rolling release) |
| Kernel | 6.18.55-2-cachyos-lts, x86_64 |
| CPU cores | 8 |
| Memory | 15 GiB |
| User shell | `fish` (`/bin/fish`) — relevant for emsdk activation (`emsdk_env.fish`) |

## 2. Required tools

| Tool | Status | Version | Path |
|---|---|---|---|
| g++ | ✅ Installed | GCC 16.2.1 (20260810) | `/usr/bin/g++` |
| clang++ | ✅ Installed | clang 23.1.4 | `/usr/bin/clang++` |
| CMake | ✅ Installed | 4.4.5 | `/usr/bin/cmake` |
| Node.js | ✅ Installed | v26.12.1 | `/usr/bin/node` |
| npm | ✅ Installed | 12.2.2 | `/usr/bin/npm` |
| Git | ✅ Installed | 2.56.0 | `/usr/bin/git` |
| **Emscripten (`emcc` / `em++` / `emcmake`)** | ✅ Installed (M4) | **7.0.4** (`77bd61788958...`) | `/home/hassan/.local/share/emsdk/upstream/emscripten/` |

C++17 compile check: **g++ OK**, **clang++ OK**, **em++ (WebAssembly) OK**.

## 3. Other useful tools found

| Tool | Status | Version | Use in project |
|---|---|---|---|
| GNU Make | ✅ | 4.4.1 | CMake generator (fallback) |
| Ninja | ✅ | 1.13.2 | Preferred CMake generator (faster builds) |
| Python 3 | ✅ | 3.14.9 | `tools/serve_local.py` local release HTTP server (`application/wasm`); required by emsdk |
| Google Chrome | ✅ | `/usr/bin/google-chrome-stable` | Local play & automated headless E2E verification (`tools/chrome_e2e_test.mjs`) |
| Firefox | ✅ | 159.0.1 (`/usr/bin/firefox`) | Secondary desktop browser |
| npx | ✅ | (with npm) | Can run Netlify/Supabase CLIs later without global install |
| Netlify CLI | ❌ Not found | — | Optional (M10); usable via `npx netlify-cli` |
| Supabase CLI | ❌ Not found | — | Optional (M9); migrations can also be applied in the dashboard |

## 4. Emscripten SDK installation (installed & verified in M4)

| Item | Value |
|---|---|
| Installation method | Official `https://github.com/emscripten-core/emsdk` (no `sudo`, no pacman) |
| Install location (`$EMSDK`) | `/home/hassan/.local/share/emsdk` (outside the project repository) |
| Installed SDK release | `7.0.4` (`sdk-releases-ab1a3ed05d0a9121828449ac081d2b918b96756b-64bit`) |
| `emcc` / `em++` version | `7.0.4 (77bd61788958e87dc61248b1b6675294bcc46290)` |
| Compiler path | `/home/hassan/.local/share/emsdk/upstream/emscripten/emcc` (`em++`, `emcmake`) |
| Bundled Node (`$EMSDK_NODE`) | `/home/hassan/.local/share/emsdk/node/24.19.0_64bit/bin/node` |
| Fish activation (per shell) | `source /home/hassan/.local/share/emsdk/emsdk_env.fish` |
| Permanent fish config | **Not modified** (add the `source` line to `~/.config/fish/config.fish` only if desired) |

### Building WebAssembly Release & Debug (fish shell)

```fish
source /home/hassan/.local/share/emsdk/emsdk_env.fish
# Optimized Release build (471.7 KiB .wasm, 41.1 KiB .js)
emcmake cmake --preset wasm-release
cmake --build --preset wasm-release
# Debug build with assertions (6.89 MiB .wasm)
emcmake cmake --preset wasm-debug
cmake --build --preset wasm-debug
```

### Launching DEAD AIR locally in Chrome

```bash
python3 tools/serve_local.py
# Open http://127.0.0.1:8000/ in Google Chrome
# Developer diagnostic page: http://127.0.0.1:8000/dev-smoke.html
```

## 5. Workspace and version control

| Item | Value |
|---|---|
| Workspace | `/home/hassan/Desktop/detective-game` |
| Contents before M0 | Empty working tree (only `.git/`) |
| Branch | `main` |
| Remote | `origin` → `git@github.com:levy-8080/Game-of-Detective.git` (SSH) |
| Sync state | Local `main` is **1 commit ahead** of `origin/main` (not pushed) |
| History | `1457b59` first commit (README.md) → `1ccfe47` added dfa (dfa.txt) → `18c9339` removed everthing |
| Git identity | `levy-8080` <hassanriaz8080@gmail.com> |

No existing files were overwritten: the working tree was empty, so all M0
documents are new files.

## 6. Compatibility notes

- The local toolchain is **very recent** (GCC 16, Clang 23, CMake 4.4). Teammates,
  CI runners and Emscripten's bundled Clang may be older. The project therefore
  pins **C++17**, disables compiler extensions and requires only
  **CMake ≥ 3.20**. (CMake 4.x rejects `cmake_minimum_required` below 3.5, so old
  snippets from tutorials must not be copied blindly.)
- Emscripten uses its own Clang/LLVM; code must build with `clang++` natively to
  avoid GCC-only surprises in the WASM build.
- Teammates on Windows/macOS: emsdk, CMake and both compilers are available on
  all platforms; on Windows, WSL2 is the simplest equivalent setup.
- WebAssembly cannot be loaded from `file://` URLs; local testing must use an
  HTTP server (`python3 -m http.server` from `web/`, or `emrun`).
