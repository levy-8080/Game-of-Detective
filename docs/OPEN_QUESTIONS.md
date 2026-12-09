# DEAD AIR — Open Questions

Questions tracked across milestones. All blocking 🔴 story-canon questions were
resolved and locked in **Milestone M6 (2026-12-09)** inside
`docs/STORY_BIBLE.md` and `docs/STORY_CANON.md`. Remaining open items below
concern polish, persistence, leaderboard tuning, and university submission
details (Milestones M7–M11).

**Priority:** 🟠 needed before the related milestone · 🟢 nice to settle.
**Status:** Open / Resolved (all resolved items are preserved in the Resolved
table below with date and source document).

---

## 1. Gameplay & Polish (Open)

| ID | Question | Priority | Working assumption |
|---|---|---|---|
| OQ-G2 | Should character trust values affect future dialogue polish or remain unused? | 🟢 | Engine supports integer `TrustAtLeast`/`ChangeTrust`; currently unused in M6 script (clues & flags drive all branches). |
| OQ-G4 | Final scoring formula weights (clues, correctness, ending bonus, exploration)? | 🟠 | Provisional `ScoreConfig` (`1.0-provisional`, max 1850 on 100% Sixth Voice route) active in M6; tune before M9 leaderboard launch. |
| OQ-G5 | Should pauses/settings modals stop the speedrun timer? | 🟢 | Currently `performance.now()` runs from `newGame()` to `accuse()`/`finalizeRun()`. Pause-exclusion optional in M7/M8. |
| OQ-G6 | Should players be able to skip already-seen dialogue automatically on replay? | 🟢 | Instant reveal-all via Enter/Space/click is implemented; auto-skip optional in M7. |
| OQ-G7 | Target content rating (violence, language)? | 🟠 | Teen-appropriate noir thriller; zero graphic depictions (enforced in M6 script). |

## 2. Project & Technical (Open)

| ID | Question | Priority | Working assumption |
|---|---|---|---|
| OQ-P1 | Team size, roles, and the submission deadline? | 🟠 | Unknown; roadmap is sequential and ready for M7–M11. |
| OQ-P2 | Course deliverables (report format, UML diagrams, test report, demo video)? | 🟠 | `docs/` supports the report; formal diagrams added in M11. |
| OQ-P3 | Who produces final art/audio? Is AI-generated artwork allowed by the university? | 🟠 | All 5 backgrounds + 6 character portraits are original local dark-noir illustrations tracked in `web/assets/CREDITS.md` and mapped via `web/js/assets.js` for easy replacement in M7. |
| OQ-P4 | Should the pre-existing local commit `"removed everthing"` (ahead of `origin/main`) be pushed? | 🟢 | Left untouched; team decides when to push. |
| OQ-P6 | *(Resolved — see Resolved section below.)* | 🟢 | Resolved in M7. |
| OQ-P7 | *(Resolved — see Resolved section below.)* | 🟢 | Resolved in M7. |
| OQ-P8 | Project licence (MIT, all rights reserved, …)? | 🟢 | Undecided; no licence file yet. |
| OQ-P11 | Should `ScoreConfig` weights and `scoreFormulaVersion` lock before public launch (currently `1.0-provisional`, also accepted alongside `1.0` in Supabase migration)? | 🟠 | Keep `1.0-provisional` through playtesting; bump to `1.0` when balanced. |
| OQ-P13 | Live desktop browser verification (manual Chrome/Firefox pass on `index.html` and `dev-smoke.html`) pending because Chrome DevTools remote debugging was unavailable during M4–M7. | 🟠 | Run manual pass locally via `python3 -m http.server 8000 --bind 127.0.0.1 --directory web`. |
| OQ-P14 | Live Supabase project setup & PostgreSQL migration execution (`supabase/tests/leaderboard_verification.sql`) pending project owner credentials (`psql`/Docker/Supabase CLI not installed locally). | 🟠 | Follow `docs/SUPABASE_SETUP.md` to apply the migration and test against a real Supabase project. |

---

## Resolved

| ID | Resolution | Date | Documented in |
|---|---|---|---|
| OQ-T1 | Disappearance occurred on **October 17, 2010** (exact 16-year anniversary on October 17, 2026). | 2026-12-09 | `docs/STORY_BIBLE.md`, `docs/STORY_CANON.md` |
| OQ-T2 | Yes — the 2010 interruption happened at **2:17:00–2:17:17 AM**; Nora set the 2026 relay timer for 2:17 AM deliberately. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-T3 | Yes — **2:17 AM** mirrors the **17 erased seconds** (2:17:00–2:17:17 AM) spliced from the October 17 master reel. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-T4 | KBLW 91.7 FM shut down on **November 29, 2010**, the same day Chief Arthur Hale closed case `#2010-1017`. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-T5 | Hale closed the investigation **six weeks later** (November 29, 2010) as a "voluntary departure," discarding Jonah's statement. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-T6 | All five suspects' exact 2010 locations and alibis established (Evelyn & Saira in studio; Felix at booth; Jonah on security; Hale arriving ~2:05 AM and descending to basement at 2:15 AM). | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-T7 | No in-game countdown clock; scenes are untimed (external real-time timer tracks speedruns only). | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-S1 | The sixth voice is **Daniel Kestrel**, former Blackwood county clerk whose civic records Hale expunged after the 2006 Blackwood Quarry cover-up. | 2026-12-09 | `docs/STORY_BIBLE.md`, `docs/STORY_CANON.md` |
| OQ-S2 | The five recorded voices before 2:17:00 AM are Evelyn Voss, Felix Marr, Dr. Saira Rahman, Jonah Pike, and Chief Arthur Hale; Daniel Kestrel's basement intercom broadcast is the sixth voice. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-S3 | **The Night Watcher** (unidentified 2010 caller/listener) is **Daniel Kestrel**, distinct from the 2026 police caller (**Nora Vale / Evelyn Voss**). | 2026-12-09 | `docs/STORY_BIBLE.md`, `docs/STORY_CANON.md` |
| OQ-S4 | **Daniel Kestrel** is the second person who disappeared — killed by Hale in KBLW's basement on October 17, 2010 after four years living off-grid in the sub-basement crawlspace. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-S5 | Yes — Option A adopted: Daniel Kestrel unifies Saira's "Unidentified Male" medical report, Jonah's off-camera 2:10 AM visitor, and the sixth voice. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-S6 | Strictly **realistic psychological thriller**; every mystery element has a grounded physical explanation. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C1 | Evelyn ran downstairs to save Daniel; Hale crushed her larynx on the stairs; Dr. Saira Rahman performed off-book emergency throat surgery at 4:10 AM and helped her flee Blackwood. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C2 | Laryngeal trauma lowered Evelyn's voice an octave, allowing her to host smaller broadcasts elsewhere as **Nora Vale** unrecognized for 16 years. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C3 | Nora is cooperative because **she** orchestrated the 2026 gathering (before KBLW's demolition) to put all suspects and physical records under one detective's eyes. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C4 | **Nora Vale** typed and sent all five invitations on the same worn typewriter ribbon, including a decoy card for herself. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C5 | **Chief Arthur Hale** ordered Felix at 3:00 AM via an initialed transfer memo (`A.H.`) to splice out the 17 seconds containing Daniel's accusation and murder; Felix secretly kept the spliced strip (`sixth_voice_fragment`). | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C6 | Hale buried 2006 Blackwood Quarry safety records, expunged Daniel Kestrel's civic records, looped CCTV with Precinct Key #01, killed Daniel in the basement, injured Evelyn, coerced Saira & Felix, and closed `#2010-1017`. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C7 | Hale threatened to close Saira's clinic and destroy her career if she refused to sign the 3:05 AM "accidental fall / Unidentified Male" report. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C8 | Jonah saw Daniel slip through the service door at 2:10 AM, was ordered out of the basement by Hale at 2:15 AM, found the CCTV empty, and suspects someone died by the switchgear. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C9 | Unnamed, neutral **"Detective"** with no personal backstory tied to Blackwood. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C10 | The 2026 caller is **Nora Vale (Evelyn Voss)** using a masked landline call routed from KBLW at 2:17:19 AM; she is present inside the Broadcasting Studio. | 2026-12-09 | `docs/STORY_BIBLE.md` |
| OQ-C11 | Expressions locked per character (`normal`, `calm`, `suspicious`, `nervous`, `shocked`, `angry`, `impatient`) and mapped in `web/js/assets.js`. | 2026-12-09 | `web/js/assets.js`, `web/assets/CREDITS.md` |
| OQ-E1 | Final accusation names the culprit behind the October 17, 2010 murder and cover-up; configured culprit is **`arthur_hale`** (`CaseSolutionDef`, never leaked in JSON). | 2026-12-09 | `docs/STORY_BIBLE.md`, `ProductionWorld.cpp` |
| OQ-E2 | Single `the_wrong_accusation` ending narrative covering any innocent suspect with >= 5 clues (accusation verdict names the accused suspect dynamically). | 2026-12-09 | `ProductionWorld.cpp` |
| OQ-E3 | `dead_air` triggers on rushed accusation (`0–4` clues, any suspect) OR accusing Hale with >= 5 clues while missing any of the 3 core proofs (`sealed_case_file`, `cctv_override_log`, `spliced_master_tape`); marked `countsAsSolved = false` so rushed guesses cannot qualify for speedruns. | 2026-12-09 | `docs/STORY_BIBLE.md`, `ProductionWorld.cpp` |
| OQ-E4 | `the_sixth_voice` (priority 40) requires accusing Hale with >= 8 clues, `sixth_voice_fragment`, `crawlspace_journal`, `kestrel_expunged_record`, `nora_identity_revealed`, and `sixth_voice_truth_unlocked`; reachable on a thorough first playthrough. | 2026-12-09 | `docs/STORY_BIBLE.md`, `ProductionWorld.cpp` |
| OQ-E5 | Nora's identity reveal is **optional** for `the_last_broadcast` (so players can solve the main case without every optional lead) and **required** for `the_sixth_voice`. | 2026-12-09 | `docs/STORY_BIBLE.md`, `ProductionWorld.cpp` |
| OQ-G1 | All four locations (`broadcasting_studio`, `audio_archive`, `basement`, `records_office`) are unlocked from the start for free non-linear exploration with zero softlocks. | 2026-12-09 | `docs/STORY_BIBLE.md`, `ProductionWorld.cpp` |
| OQ-G3 | Evidence is presented via clue-conditioned dialogue choices (displayed with an `Evidence` badge in the browser UI). | 2026-12-09 | `docs/ARCHITECTURE.md`, `Scenes*.cpp` |
| OQ-P5 | Installed official Emscripten SDK (`emsdk`, stable **7.0.4**) user-locally at `$HOME/.local/share/emsdk` without `sudo`, pacman, or modifying `config.fish`. | 2026-12-09 | `docs/ENVIRONMENT_REPORT.md` |
| OQ-P9 | `deadair_cli --interactive` now launches production `buildDefaultContent()` by default; `--interactive --prototype` retains the M2 Felix prototype. | 2026-12-09 | `native/main.cpp` |
| OQ-P10 | Kept `interrogate` and `inspectEvidence` consistently across C++, Embind (`wasm/Bindings.cpp`), and JS (`web/js/engine.js`). | 2026-12-09 | `wasm/Bindings.cpp`, `web/js/engine.js` |
| OQ-P6 | Adopted PostgreSQL check constraints + RLS + validating `submit_game_run` RPC for the university project, and documented clearly in `docs/ARCHITECTURE.md`, `supabase/README.md`, and `docs/SUPABASE_SETUP.md` that client-side WASM scores are not cryptographically cheat-proof without a future server-side decision-log replay validator. | 2026-12-09 | `docs/ARCHITECTURE.md`, `docs/SUPABASE_SETUP.md` |
| OQ-P7 | Standardized nickname policy across PostgreSQL and JS: 3–20 characters, trimmed, alphanumeric start/end, letters/digits/single spaces/hyphens/underscores only (`^[A-Za-z0-9][A-Za-z0-9 _-]{1,18}[A-Za-z0-9]$`, no consecutive whitespace). | 2026-12-09 | `supabase/migrations/20261209000001_create_dead_air_leaderboard.sql`, `web/js/supabase-client.js` |
| OQ-P12 | Kept UMD `web,node` output (`deadair.js` exporting `createDeadAirModule`) wrapped cleanly by ES-module `web/js/engine.js` so the exact same compiled artifact powers both browser UI and Node.js WASM smoke/integration tests. | 2026-12-09 | `docs/ARCHITECTURE.md` |
