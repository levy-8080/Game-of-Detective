# DEAD AIR — Story Canon

**Status: LOCKED (Milestone M6 — 2026-12-09).** All core timeline, culprit,
sixth-voice, and ending questions were authorized for resolution in M6 and are
reconciled with `docs/STORY_BIBLE.md` and `deadair::buildDefaultContent()`.

This file is the single source of truth for story facts. Code and other docs must
agree with it. Every statement carries a label:

| Label | Meaning |
|---|---|
| **[CANON]** | Established by the project lead or locked under M6 authority. |
| **[DERIVED]** | Follows directly from canon facts. |

---

## Part A — Established canon

### A1. Identity
- **[CANON]** Title: **DEAD AIR**.
- **[CANON]** Tagline: *"Some voices should never have been heard."*
- **[CANON]** Genre: cinematic, choice-driven 2D detective thriller, visual-novel style.

### A2. Setting
- **[CANON]** Present day: **October 17, 2026**.
- **[CANON]** Location: the small town of **Blackwood**.
- **[CANON]** An abandoned radio station (**KBLW 91.7 FM**), closed **16 years ago**
  after its famous radio host, **Evelyn Voss**, mysteriously disappeared **during
  a live broadcast** on **October 17, 2010** (station closed December 2010 after
  Hale closed the investigation on November 29, 2010).
- **[DERIVED]** Exact 16-year anniversary: October 17, 2010 → October 17, 2026.

### A3. Inciting incident
- **[CANON]** At exactly **2:17 AM**, the abandoned station suddenly starts broadcasting again.
- **[CANON]** A mysterious caller contacts the police and says, verbatim:

  > "Detective, I know what happened to Evelyn. But there's something you need to
  > understand. She wasn't the only one who disappeared."

- **[CANON]** The player is a **detective** who investigates the abandoned station.
- **[CANON]** **Five** suspicious people are present inside the station. They all
  **claim** to have received invitations to visit that night. All of them have secrets.

### A4. Cast

| # | Character | Public identity | Personality | Secret **[CANON]** |
|---|---|---|---|---|
| 1 | **Nora Vale** | Former radio host | Calm, intelligent, unusually cooperative | She **is Evelyn Voss**, living under a different identity. |
| 2 | **Felix Marr** | Former sound engineer | Nervous, impatient, obsessed with old recordings | He **edited the original broadcast** and claims **someone ordered him to erase 17 seconds of audio**. |
| 3 | **Dr. Saira Rahman** | Doctor | Extremely composed, careful with her words | She **signed a medical report connected to someone who officially never existed**. |
| 4 | **Jonah Pike** | Former security guard | Quiet, observant, uncomfortable around the basement | He **remembers seeing someone enter the station who does not appear in security footage**. |
| 5 | **Arthur Hale** | Retired police chief | Experienced, helpful, apparently interested in solving the mystery | He **was responsible for closing the original investigation and concealed his own involvement**. |
| 6 | **Evelyn Voss** | The missing radio host | — | Her disappearance 16 years ago is at the centre of the mystery. **Nora Vale is Evelyn Voss.** |

- **[DERIVED]** There are five people physically present but six named identities,
  because Nora Vale and Evelyn Voss are the same person (`nora_vale` is the
  present-day suspect; `evelyn_voss` is her historical 2010 identity).
- **[CANON]** **Arthur Hale** gave the order for Felix Marr to erase 17 seconds of
  audio (2:17:00–2:17:17 AM) and coerced Dr. Saira Rahman to sign the "Unidentified
  Male" medical report.

### A5. Central mysteries (resolved & locked in M6 — see `docs/STORY_BIBLE.md`)
- **[CANON]** **The Sixth Voice & Unidentified Listener:** **Daniel Kestrel**, a
  former county clerk whose civic records Chief Arthur Hale expunged after a 2006
  Blackwood Quarry cover-up. Living off-grid inside KBLW's sub-basement crawlspace,
  Daniel called Evelyn's late-night show as "The Night Watcher." On October 17, 2010,
  Evelyn unlatched the basement service door at 2:10 AM (seen by Jonah Pike before
  Hale looped the CCTV). At 2:17:04 AM Daniel keyed the hot basement intercom into
  the live studio mix, becoming the **sixth voice** (alongside the five official
  occupants: Evelyn, Felix, Saira, Jonah, and Hale) and naming Hale right before
  Hale fatally struck him against the breaker switchgear.
- **[CANON]** **"She wasn't the only one who disappeared":** refers to Daniel
  Kestrel, whose death was hidden via Dr. Saira Rahman's coerced "Unidentified Male"
  report and whose existence was erased from civic records.
- **[CANON]** **Evelyn's disappearance & Nora Vale's return:** After Hale injured
  Evelyn's throat in the stairwell, Dr. Saira Rahman treated her vocal-cord trauma
  and helped her flee Blackwood under the identity **Nora Vale** (explaining her
  altered, quieter voice). On October 17, 2026—days before KBLW's demolition—Nora
  sent the invitations (plus one to herself as cover), wired the 2:17 AM broadcast
  timer, and placed the anonymous police call via KBLW's landline patch so an
  independent detective would uncover the proof.
- **[CANON]** **Tone:** strictly grounded psychological realism; no supernatural
  elements in any ending.

### A6. Locations
- **[CANON]** Four main investigation locations:
  1. Broadcasting Studio
  2. Audio Archive
  3. Basement
  4. Records Office

### A7. Structure & endings
- **[CANON]** Approximately **10–15 important clues**.
- **[CANON]** Some dialogue options only become available after discovering particular clues.
- **[CANON]** The final accusation depends on evidence and previous decisions.
- **[CANON]** Choices have meaningful consequences; the story is not linear.
- **[CANON]** Four endings:

| Ending | Type | Priority | Locked Conditions (`buildDefaultContent()`) |
|---|---|---|---|
| **The Sixth Voice** (`the_sixth_voice`) | Secret ending | 40 | Accuse `arthur_hale` + ≥ 8 clues + `sixth_voice_fragment` + `crawlspace_journal` + `kestrel_expunged_record` + `nora_identity_revealed` + `sixth_voice_truth_unlocked` |
| **The Last Broadcast** (`the_last_broadcast`) | True ending | 30 | Accuse `arthur_hale` + ≥ 5 clues + `sealed_case_file` + `cctv_override_log` + `spliced_master_tape` |
| **Dead Air** (`dead_air`) | Bad ending | 20 / 15 | Accuse any suspect with ≤ 4 clues (priority 20), OR accuse `arthur_hale` with ≥ 5 clues lacking the three core physical proofs (priority 15) |
| **The Wrong Accusation** (`the_wrong_accusation`) | Wrong-suspect ending | 10 | Accuse any innocent suspect (`nora_vale`, `felix_marr`, `saira_rahman`, or `jonah_pike`) with ≥ 5 clues |

---

## Part B — Locked Production Clue Catalogue (14 Clues)

| # | Clue ID | Name | Source |
|---|---|---|---|
| 1 | `invitation_bundle` | Station Invitations | Broadcasting Studio |
| 2 | `burner_call_log` | 2:17 AM Transmitter & Call Timer | Broadcasting Studio |
| 3 | `throat_scar_photo` | 2010 Studio Publicity Photo | Broadcasting Studio |
| 4 | `spliced_master_tape` | Oct 17, 2010 Master Reel (17-Second Gap) | Audio Archive |
| 5 | `edit_order_slip` | Precinct Audio Transfer Memo | Audio Archive |
| 6 | `listener_call_ledger` | "Night Watcher" Call-In Ledger | Audio Archive |
| 7 | `sixth_voice_fragment` | Restored 17-Second Backup Cassette | Felix Marr interrogation |
| 8 | `cctv_override_log` | Security Console Override Log | Basement |
| 9 | `basement_intercom_log` | Switchgear & Hot-Mic Intercom Log | Basement |
| 10 | `crawlspace_journal` | Sub-Basement Crawlspace Journal | Basement |
| 11 | `sealed_case_file` | Closed Case File (#2010-1017) | Records Office |
| 12 | `john_doe_medical_report` | Unidentified Male Medical Report | Records Office |
| 13 | `kestrel_expunged_record` | Expunged County File: Daniel Kestrel | Records Office |
| 14 | `saira_laryngeal_note` | Off-Book Throat Surgery Card | Dr. Saira Rahman interrogation |

Full scene-by-scene narrative details live in `docs/STORY_BIBLE.md`.

---

## Change log

| Date | Change | By |
|---|---|---|
| 2026-12-09 | Initial canon captured from the project brief; drafts separated and labelled. | Lead architect (M0) |
| 2026-12-09 | Reconciled timeline, culprit (Arthur Hale), Sixth Voice (Daniel Kestrel), Nora/Evelyn reveal, 14 clues, and all four endings; locked canon for M6. | Lead architect (M6) |
