# DEAD AIR — Player & User Guide

> *"Some voices should never have been heard."*

**DEAD AIR** is a choice-driven 2D detective thriller set in Blackwood (2026),
powered by a **C++17** game engine compiled to **WebAssembly** and designed to
run **100% locally in Chrome over `localhost`** with zero internet or cloud
requirements.

---

## 1. How to Launch DEAD AIR Locally

You only need **Python 3** (standard library) and **Google Chrome** (or any
modern desktop browser) to play the prebuilt WebAssembly release.

1. Open a terminal in the project root directory (`/path/to/detective-game`).
2. Start the local server:
   ```bash
   python3 tools/serve_local.py
   ```
   *(Optional custom port: `python3 tools/serve_local.py --port 8080`)*
3. Open your browser and navigate to:
   ```text
   http://127.0.0.1:8000/
   ```
4. When finished playing, press `Ctrl+C` in the terminal to stop the server cleanly.

> [!IMPORTANT]
> Always open the game through `http://127.0.0.1:8000/` — never double-click
> `web/index.html` (`file://`), because browsers block WebAssembly loading and
> ES modules over `file://`.

---

## 2. How to Play

At 2:17 AM on October 17, 2026, abandoned radio station **KBLW 91.7 FM** begins
broadcasting again, sixteen years after radio host **Evelyn Voss** vanished on
air. An anonymous caller warns the police that *"she wasn't the only one who
disappeared."*

Your goal as the investigating Detective is to explore all four areas of the
station, gather physical and testimonial clues, interrogate all five suspects,
and deliver your **Final Accusation** to unlock one of **four endings**
(*The Last Broadcast*, *The Wrong Accusation*, *Dead Air*, or the secret ending
*The Sixth Voice*).

---

## 3. Controls

### Keyboard Controls
| Key | Action |
|---|---|
| `↑` / `↓` | Highlight previous / next dialogue choice |
| `Enter` / `Space` | Reveal remaining text of current line immediately; press again to select highlighted choice or continue linear dialogue (`Space` will not scroll the page) |
| `Esc` | Close Evidence Drawer, Save / Load, Local Leaderboard, Settings, or About modals |

### Mouse Controls
- **Click the dialogue box** to reveal the full current line immediately, or click again to advance linear dialogue.
- **Click any dialogue choice** to select it (evidence-unlocked choices are marked with an **EVIDENCE** badge).
- **Click any card** in the Investigation panel to **Interrogate** a suspect, **Inspect** a clue, or **Travel** to another room.
- **Top HUD bar:** open **Evidence**, **Save / Load**, **Sound: On/Off**, **Settings**, or **Main Menu** at any time.

---

## 4. Investigation Mechanics

### Exploring Locations
All four rooms of KBLW 91.7 FM can be explored in any order with no softlocks:
1. **Broadcasting Studio** — Nora Vale, Arthur Hale, and 3 physical clues.
2. **Audio Archive** — Felix Marr and 3 physical clues (+ 1 interrogation clue).
3. **Basement** — Jonah Pike and 3 physical clues.
4. **Records Office** — Dr. Saira Rahman and 3 physical clues (+ 1 interrogation clue).

Travelling between locations triggers a cinematic fade-to-black scene transition
with a 2-second atmospheric hold.

### Evidence & Interrogations
- Inspecting room hotspots logs clues into your **Evidence** case file (accessible from the top HUD bar without losing your place).
- Discovering specific clues unlocks new **EVIDENCE**-tagged confrontation options during suspect interrogations — some confrontations yield critical additional clues and story revelations!
- You do **not** need every optional clue to reach the main true ending (*The Last Broadcast*), while uncovering the hidden layers unlocks the secret ending (*The Sixth Voice*).

### Final Accusation
- Once you have discovered at least one clue, **Make Final Accusation** appears in the Investigation header.
- Be cautious: accusing too early (with insufficient physical proof) leads to **Dead Air**, and accusing the wrong suspect leads to **The Wrong Accusation**.
- Review your **Evidence** drawer before confirming your suspect.

---

## 5. Sound & Dialogue Settings

Click **Settings** from the Main Menu or top HUD bar to adjust:
- **Global Sound:** Master mute switch for all dialogue blips, radio static, and room ambience (also toggleable from the HUD or dialogue panel).
- **Master Volume / Dialogue Volume / Ambient Volume:** Independent sliders (0%–100%). Audio initializes automatically on your first click or keypress.
- **Dialogue Reveal Interval:** Controls reveal pacing of ~4-word groups (`150 ms` fast to `450 ms` deliberate; default `290 ms`).
- **Reduced Motion:** Shortens fade animations while preserving the intentional 2-second scene hold.

All preferences persist automatically in your browser across Chrome restarts.

---

## 6. Saving, Manual Slots & Continuing

- **Autosave:** Every meaningful game action (starting, travelling, collecting clues, interrogating, choosing dialogue, reaching an ending) automatically exports your verified C++ game state into Chrome's local **IndexedDB**.
- **Continue:** After closing and reopening Chrome on `http://127.0.0.1:8000/`, click **Continue** on the Main Menu to resume from your exact location, clues, flags, and dialogue node.
- **Three Manual Save Slots:** Open **Save / Load** from the top HUD bar (or **Load Game** on the Main Menu) to save, overwrite (with confirmation), load, or delete Slots 1–3. Manual slots never overwrite your autosave.

---

## 7. Local Leaderboard & JSON Backup

- When you reach an ending, the C++ engine computes your **Detective Score**, records your **Completion Time**, and evaluates **Speedrun Eligibility** (requires a completed, solved ending with positive duration).
- Enter a 3–20 character nickname and click **Save Result Locally** to store your run in Chrome's local IndexedDB. Each completed run can only be saved once, and an accidental-leave warning protects unsaved results.
- Open **Leaderboard** from the Main Menu or Ending screen to compare **Best Detective** and **Fastest Speedrun** local rankings.
- **Backup & Restore:** Use **Export JSON Backup** to download `dead-air-local-leaderboard.json`, and **Import JSON Backup** to validate and restore runs later or on another browser profile.

> [!NOTE]
> Rankings and saves are **local to your browser profile and localhost port**.
> They are not shared online, and clearing Chrome site data for `127.0.0.1` will
> erase local saves and leaderboard entries unless you export a JSON backup first.

---

## 8. Troubleshooting

| Issue | Solution |
|---|---|
| `Port 8000 already in use` | Run `python3 tools/serve_local.py --port 8080` and open `http://127.0.0.1:8080/`. |
| `required production files are missing from web/` | Rebuild WebAssembly: `source $HOME/.local/share/emsdk/emsdk_env.fish && emcmake cmake --preset wasm-release && cmake --build --preset wasm-release`. |
| No sound on startup | Click anywhere or press a key (browsers block audio until a user gesture); verify **Global Sound** is enabled and volume sliders are above 0%. |
| Continue button is disabled | No local autosave exists yet on this browser/port, or browser site data was cleared. Start a **New Investigation** to create a fresh autosave. |
| Save fails to load ("Incompatible save") | The save payload was corrupted or came from an incompatible build/content version; click **New Investigation** to begin cleanly. |
