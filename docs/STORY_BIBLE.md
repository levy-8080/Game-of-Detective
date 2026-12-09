# DEAD AIR — Complete Story Bible

> *"Some voices should never have been heard."*

**Status:** Locked for Milestone M6 Production Implementation (2026-12-09).
**Scope:** Private design reference documenting the complete truth, timeline,
cast biographies, clues, dialogue branches, and ending rules implemented in
`deadair::buildDefaultContent()`.

---

## A. Narrative premise

Blackwood, October 17, 2026. Sixteen years to the night after local radio
station **KBLW 91.7 FM** shut down following the live on-air disappearance of
its star host **Evelyn Voss**, the abandoned station's transmitter powers back
on at **2:17 AM**. Moments later, an anonymous caller contacts Blackwood Police:

> *"Detective, I know what happened to Evelyn. But there's something you need to
> understand. She wasn't the only one who disappeared."*

The player — an independent Detective — enters KBLW to find five people already
inside: **Nora Vale**, **Felix Marr**, **Dr. Saira Rahman**, **Jonah Pike**, and
**Arthur Hale**. Every one of them claims to have received an invitation for
2:17 AM, and every one of them is concealing a piece of what happened on
October 17, 2010.

---

## B. Full chronological timeline

| Date / Time | Event | Supporting Evidence in Game |
|---|---|---|
| **Autumn 2006** | A tunnel collapse at Blackwood Quarry kills two workers. County clerk **Daniel Kestrel** prepares to leak falsified safety inspection reports implicating municipal officials and **Police Chief Arthur Hale**. Hale buries the report and uses precinct & county leverage to expunge Daniel's civic records, forcing Daniel off-grid. | `kestrel_expunged_record`, `crawlspace_journal` |
| **2006–2010** | Living off-grid and officially non-existent, Daniel Kestrel shelters intermittently inside the unused sub-basement utility crawlspace beneath KBLW. | `crawlspace_journal` |
| **Sept–Oct 2010** | Daniel begins phoning Evelyn Voss's late-night broadcast *After Hours* as the **unidentified listener** ("The Night Watcher"), feeding her leads on the 2006 quarry cover-up. | `listener_call_ledger` |
| **Oct 17, 2010 — 2:00 AM** | Live broadcast underway at KBLW. Five people are officially in the building: **Evelyn Voss** (host), **Felix Marr** (sound engineer), **Dr. Saira Rahman** (on-air guest discussing quarry dust illnesses), **Jonah Pike** (night guard), and **Chief Arthur Hale** (arriving unannounced under the pretext of a noise/harassment check). | `spliced_master_tape`, `sealed_case_file` |
| **Oct 17, 2010 — 2:10 AM** | Evelyn secretly unlatches the Basement service door for Daniel Kestrel. **Jonah Pike** witnesses Daniel slip inside carrying a folder, but when Jonah checks security playback later, 2:10–2:25 AM has been looped using Hale's precinct override key. | `cctv_override_log`, `crawlspace_journal`, Jonah interrogation |
| **Oct 17, 2010 — 2:17:00–2:17:17 AM** | Arthur Hale intercepts Daniel in the Basement electrical room. Daniel manually keys the wall intercom (feeding live into the studio mixing desk) at **2:17:04 AM**, becoming **the Sixth Voice** on the broadcast tape: *"Hale buried the quarry reports—he's down in the basement right now—"* Hale strikes Daniel fatally against the breaker switchgear. Evelyn rushes downstairs; Hale grabs her throat in the stairwell before Dr. Saira arrives at the commotion. | `spliced_master_tape`, `basement_intercom_log`, `sixth_voice_fragment` |
| **Oct 17, 2010 — 2:30–3:15 AM** | Under threat to her clinic and license, Hale coerces **Dr. Saira Rahman** to sign an emergency death/disposal report for an *"Unidentified Male — No Civic Record Found"* listing blunt trauma as an accidental fall. Hale forces **Felix Marr** to razor-splice exactly **17 seconds (2:17:00–2:17:17)** from the master tape; Felix obeys in panic but hides a backup cassette strip in the Audio Archive. | `john_doe_medical_report`, `edit_order_slip`, `sixth_voice_fragment` |
| **Oct 17, 2010 — 4:00 AM** | Wracked with guilt, Saira secretly treats Evelyn's vocal-cord/laryngeal injury and helps Evelyn disappear from Blackwood before dawn under a new identity: **Nora Vale**. | `throat_scar_photo`, `saira_laryngeal_note` |
| **Nov 29, 2010** | Chief Arthur Hale closes Missing-Person Case **#2010-1017** (Evelyn Voss) as a "voluntary runaway," suppressing Jonah's statement and the tape splice. KBLW shuts down in December 2010. | `sealed_case_file` |
| **2010–2026 (16 years)** | Evelyn lives quietly away from Blackwood as Nora Vale, speaking in a lower, measured voice altered by the 2010 throat trauma. Felix obsesses over archived reels. Saira maintains composure and silence. Jonah avoids the station. Hale retires with civic honors. | All character interviews |
| **Oct 17, 2026 — 2:17 AM** | Days before KBLW's scheduled demolition (which would erase the physical basement evidence), **Nora Vale** sends invitations to all four (+ one to herself as cover), wires a timer to restart the dormant transmitter at 2:17 AM, and places the anonymous police call via KBLW's landline patch so an independent Detective will uncover the proof and stop Hale. | `invitation_bundle`, `burner_call_log`, Nora interrogation |

---

## C. Complete truth (private summary)

- **True Culprit:** **Arthur Hale** (Retired Police Chief). He killed Daniel Kestrel in the Basement electrical room on October 17, 2010 to bury the 2006 quarry cover-up, wiped the basement CCTV with his precinct override key, coerced Dr. Saira Rahman into signing an off-book "Unidentified Male" medical report, ordered Felix Marr to erase 17 seconds of the live master tape, injured Evelyn Voss, and closed his own police investigation.
- **Identity of Nora Vale:** Nora Vale **is Evelyn Voss**, living under a new identity for 16 years after Dr. Saira Rahman treated her injured throat and helped her flee Hale in 2010.
- **Identity of the Sixth Voice & Unidentified Listener:** **Daniel Kestrel**, a former county clerk whose civic records Hale expunged in 2006. He was the anonymous late-night caller ("The Night Watcher") feeding Evelyn leads, the unrecorded visitor Jonah saw at 2:10 AM, the "Unidentified Male" on Dr. Rahman's report, and the **second person who disappeared** in 2010.
- **Who restarted the broadcast & called the police:** **Nora Vale (Evelyn Voss)** orchestrated the invitations, the 2:17 AM broadcast timer, and the anonymous call so an outsider detective could gather physical proof before KBLW's demolition destroyed it.

---

## D. Character biographies, ages & secrets

| ID | Name | Age (2010 → 2026) | Role | Location (2026) | Established Secret & 2010 Connection | Why They Hide Information |
|---|---|---|---|---|---|---|
| `nora_vale` | **Nora Vale** | 32 → 48 | Former radio host | Broadcasting Studio | **She is Evelyn Voss.** Arranged the 2026 invitations, 2:17 AM transmitter timer, and police call; secretly unlocked the basement door for Daniel Kestrel in 2010. | Fears Hale will silence witnesses or destroy proof if she reveals herself prematurely; carries deep guilt over Daniel's death. |
| `felix_marr` | **Felix Marr** | 26 → 42 | Former sound engineer | Audio Archive | Razor-spliced **17 seconds** out of the 2010 master broadcast on Chief Hale's orders; secretly preserved a degraded backup strip (`sixth_voice_fragment`). | Terrified of prosecution as an accessory to obstruction and murder. |
| `saira_rahman` | **Dr. Saira Rahman** | 34 → 50 | Doctor | Records Office | Signed the 2010 "Unidentified Male" medical report for Daniel Kestrel under Hale's coercion; then treated Evelyn's throat injury and helped her flee as Nora Vale. | Protecting both her medical license and Nora/Evelyn's hidden identity. |
| `jonah_pike` | **Jonah Pike** | 43 → 59 | Former security guard | Basement | Saw Daniel Kestrel enter the basement at 2:10 AM, then discovered Hale's precinct override had looped the CCTV footage. | Intimidated by Hale in 2010 and haunted by his own decision to walk away. |
| `arthur_hale` | **Arthur Hale** | 50 → 66 | Retired police chief | Broadcasting Studio | **True Culprit.** Killed Daniel Kestrel in 2010, wiped CCTV, coerced Felix and Saira, concealed his involvement, and closed Case #2010-1017. Returned in 2026 to locate and destroy any surviving tape or file. | Self-preservation, reputation, and freedom from murder prosecution. |
| `evelyn_voss` | **Evelyn Voss** | 32 (in 2010) | Missing radio host (2010) | *(Historical identity of Nora Vale)* | Vanished on air on Oct 17, 2010; survived and returned as Nora Vale. | — |
| *(Victim)* | **Daniel Kestrel** | 36 (deceased 2010) | Former county clerk ("The Night Watcher") | *(Killed in Basement, 2010)* | Expunged by Hale in 2006 after challenging falsified Blackwood Quarry safety reports; lived off-grid in KBLW's crawlspace and spoke as the Sixth Voice at 2:17:04 AM. | — |

---

## E. Suspect relationships & motives

```mermaid
flowchart LR
    Hale["Arthur Hale (Culprit, 66)"]
    Nora["Nora Vale / Evelyn Voss (48)"]
    Felix["Felix Marr (42)"]
    Saira["Dr. Saira Rahman (50)"]
    Jonah["Jonah Pike (59)"]
    Daniel["Daniel Kestrel (Sixth Voice, dec. 2010)"]

    Hale -->|"Killed in 2010; erased 2006 records"| Daniel
    Hale -->|"Coerced 17s splice (2010)"| Felix
    Hale -->|"Coerced John Doe report (2010)"| Saira
    Hale -->|"Ordered out & looped CCTV (2010)"| Jonah
    Hale -->|"Injured throat & closed case"| Nora
    Saira -->|"Treated throat & aided escape"| Nora
    Nora -->|"Unlatched door (2010); seeks justice (2026)"| Daniel
    Felix -->|"Hid 17s strip preserving voice"| Daniel
```

- **Nora ↔ Saira:** Quiet, unspoken pact since 2010; Saira guards Nora's secret while Nora avoids implicating Saira unnecessarily.
- **Hale ↔ Felix / Jonah / Saira:** Power asymmetry. In 2010 Hale used his badge to coerce all three; in 2026 he acts collegial toward the Detective to steer blame onto Felix's nerves and Jonah's secrecy.
- **Nora ↔ Daniel Kestrel:** Evelyn trusted her anonymous caller enough to leave the basement service latch open at 2:10 AM; her 2026 broadcast is both justice against Hale and atonement for Daniel.

---

## F. Locations (all 4 unlocked from start for free exploration)

1. **`broadcasting_studio` — Broadcasting Studio** (`bg_broadcasting_studio`): Analog mixing desk, suspended studio mic, dark booth window. Present: **Nora Vale**, **Arthur Hale**.
2. **`audio_archive` — Audio Archive** (`bg_audio_archive`): Steel shelves of magnetic broadcast reels, amber banker lamp, vintage tape deck. Present: **Felix Marr**.
3. **`basement` — Basement** (`bg_basement`): Damp electrical room, transmitter switchgear, locked service door, boiler crawlspace vents. Present: **Jonah Pike**.
4. **`records_office` — Records Office** (`bg_records_office`): Municipal & station filing cabinets, closed case folders, medical correspondence. Present: **Dr. Saira Rahman**.

---

## G. Evidence catalogue (14 clues)

| # | Clue ID | Name | Source | Narrative Function |
|---|---|---|---|---|
| 1 | `invitation_bundle` | Station Invitations | Broadcasting Studio | Shows all 5 invitations (including Nora's) were typed on the same ribbon for 2:17 AM. |
| 2 | `burner_call_log` | 2:17 AM Transmitter & Call Timer | Broadcasting Studio | Proves the 2:17 AM signal and police call originated from inside KBLW tonight. |
| 3 | `throat_scar_photo` | 2010 Studio Publicity Photo | Broadcasting Studio | Links Evelyn Voss's cufflink & handwriting directly to Nora Vale. |
| 4 | `spliced_master_tape` | Oct 17, 2010 Master Reel (17-Second Gap) | Audio Archive | **Core Proof #1.** Confirms 5 voices + razor-spliced 17-second gap at 2:17:00. |
| 5 | `edit_order_slip` | Precinct Audio Transfer Memo | Audio Archive | Signed with Hale's initials ordering tape "sanitization"; unlocks Felix's confession. |
| 6 | `listener_call_ledger` | "Night Watcher" Call-In Ledger | Audio Archive | Documents the unidentified listener warning Evelyn about the 2006 quarry cover-up. |
| 7 | `sixth_voice_fragment` | Restored 17-Second Backup Cassette | *Felix interrogation* | **Secret Key #1.** Plays the Sixth Voice naming Hale from the basement + struggle. |
| 8 | `cctv_override_log` | Security Console Override Log | Basement | **Core Proof #2.** Proves Hale's precinct override key looped 2:10–2:25 AM CCTV. |
| 9 | `basement_intercom_log` | Switchgear & Hot-Mic Intercom Log | Basement | Shows physical impact mark on breaker box + manual intercom key at 2:17:04 AM. |
| 10 | `crawlspace_journal` | Sub-Basement Crawlspace Journal | Basement | **Secret Key #2.** Daniel Kestrel's hidden notebook confirming Evelyn unlatched the door. |
| 11 | `sealed_case_file` | Closed Case File (#2010-1017) | Records Office | **Core Proof #3.** Shows Hale personally closed Evelyn's case and suppressed statements. |
| 12 | `john_doe_medical_report` | Unidentified Male Medical Report | Records Office | Signed by Dr. Saira Rahman at 3:05 AM for a blunt-trauma victim with no civic record. |
| 13 | `kestrel_expunged_record` | Expunged County File: Daniel Kestrel | Records Office | **Secret Key #3.** Proves Daniel Kestrel's records were deleted in 2006 after quarry complaints. |
| 14 | `saira_laryngeal_note` | Off-Book Throat Surgery Card | *Saira interrogation* | Proves Dr. Rahman treated Evelyn's throat injury on Oct 17, 2010 and relocated her as Nora Vale. |

---

## H. Clue dependency matrix

| Clue / Flag Unlocked | Required Prerequisite(s) | Where Triggered |
|---|---|---|
| `sixth_voice_fragment` (clue) + `felix_admitted_hale_order` | `HasClue(spliced_master_tape)` + `HasClue(edit_order_slip)` | Felix Marr interrogation |
| `saira_laryngeal_note` (clue) + `saira_confirmed_evelyn_escape` | `HasClue(john_doe_medical_report)` + `HasClue(throat_scar_photo)` | Dr. Saira Rahman interrogation |
| `nora_identity_revealed` (flag) | `HasClue(throat_scar_photo)` + `HasClue(saira_laryngeal_note)` | Nora Vale interrogation |
| `sixth_voice_truth_unlocked` (flag) | `FlagSet(nora_identity_revealed)` + `HasClue(sixth_voice_fragment)` + `HasClue(crawlspace_journal)` | Nora Vale interrogation |
| `jonah_confirmed_sixth_visitor` (flag) | `HasClue(cctv_override_log)` | Jonah Pike interrogation |
| `hale_confronted_coverup` (flag) | `HasClue(cctv_override_log)` + `HasClue(edit_order_slip)` | Arthur Hale interrogation |
| `hale_confronted_sixth_voice` (flag) | `HasClue(sixth_voice_fragment)` | Arthur Hale interrogation |

Every room is unlocked from the start and every physical clue can be discovered in any order; no prerequisite forms a cycle and no clue can ever be permanently missed.

---

## I. Dialogue branches summary (6 scenes, 54 nodes)

- **`intro_arrival` (3 nodes):** Verbatim 2:17 AM anonymous call → Detective enters Broadcasting Studio → transitions cleanly to `Investigation`.
- **`nora_interrogation` (12 nodes):** Invitation inquiry, 2:17 AM timer confrontation (`burner_call_log`), Evelyn Voss identity reveal (`throat_scar_photo` + `saira_laryngeal_note`), and Sixth Voice confession (`sixth_voice_fragment` + `crawlspace_journal` after identity reveal).
- **`felix_interrogation` (10 nodes):** 2010 engineering role, Night Watcher listener (`listener_call_ledger`), spliced tape confrontation (`spliced_master_tape`), Hale's edit order confrontation (`spliced_master_tape` + `edit_order_slip` → grants `sixth_voice_fragment`).
- **`saira_interrogation` (10 nodes):** Reason for visiting, Unidentified Male report confrontation (`john_doe_medical_report`), Daniel Kestrel expunged record (`kestrel_expunged_record`), Evelyn's escape confrontation (`john_doe_medical_report` + `throat_scar_photo` → grants `saira_laryngeal_note`).
- **`jonah_interrogation` (9 nodes):** Discomfort in the basement, missing CCTV footage (`cctv_override_log`), breaker & hot-mic intercom (`basement_intercom_log`), crawlspace journal (`crawlspace_journal`).
- **`hale_interrogation` (10 nodes):** Helpful façade & deflection, sealed case file (`sealed_case_file`), CCTV override + edit order cover-up (`cctv_override_log` + `edit_order_slip`), restored 17-second Sixth Voice tape (`sixth_voice_fragment`).

---

## J. Four ending conditions & priority table (disjoint, zero ambiguity)

Accusation opens (`openAccusation()`) after finding at least **1 clue** (`minCluesToOpenAccusation = 1`, `correctSuspectId = "arthur_hale"`).

| Priority | Ending ID | Title | Match Rule | Clues | Extra Conditions | Score Bonus |
|---|---|---|---|---|---|---|
| **40** | `the_sixth_voice` | **The Sixth Voice** *(Secret)* | `Correct` (`arthur_hale`) | `>= 8` | `HasClue(sixth_voice_fragment)`, `HasClue(crawlspace_journal)`, `HasClue(kestrel_expunged_record)`, `FlagSet(nora_identity_revealed)`, `FlagSet(sixth_voice_truth_unlocked)` | `+150` |
| **30** | `the_last_broadcast` | **The Last Broadcast** *(True)* | `Correct` (`arthur_hale`) | `>= 5` | `HasClue(sealed_case_file)`, `HasClue(cctv_override_log)`, `HasClue(spliced_master_tape)` | `+100` |
| **20** | `dead_air` | **Dead Air** *(Bad — rushed)* | `Any` | `0..4` | *(Insufficient investigation — case collapses before trial)* | `+0` |
| **15** | `dead_air` | **Dead Air** *(Bad — uncorroborated)* | `Correct` (`arthur_hale`) | `>= 5` | *(Accused Hale without the three core physical proofs; Hale dismantles the charge)* | `+0` |
| **10** | `the_wrong_accusation` | **The Wrong Accusation** | `Incorrect` | `>= 5` | *(Accused an innocent suspect; Arthur Hale walks free)* | `+0` |

Every rule has a distinct integer priority (`40, 30, 20, 15, 10`), and the five rules partition 100% of reachable accusation states.

### Ending Narratives (Implemented Verbatim in `ProductionWorld.cpp`)

1. **The Last Broadcast (`the_last_broadcast`):** Confronted with the closed case file, his precinct CCTV override, and the spliced October 17 master reel, Arthur Hale's composed facade shatters. Blackwood state troopers take the retired chief into custody before dawn. As the rain clears outside KBLW, Nora Vale steps quietly behind the old microphone one final time—speaking without disguise as Evelyn Voss to close the sixteen-year silence.
2. **The Wrong Accusation (`the_wrong_accusation`):** You point your accusation at the wrong person. Arthur Hale watches in quiet relief as an innocent suspect is escorted out into the cold rain while the real killer remains free. Before morning, the remaining reels in the archive vanish, and by next week the demolition crew levels KBLW—burying what happened at 2:17 AM forever.
3. **Dead Air (`dead_air`):** Your accusation lands without the hard physical chain of evidence needed to break a retired police chief's alibi. Arthur Hale calmly dismantles your case point by point before county supervisors arrive. By sunrise the station doors are padlocked for demolition, the red ON AIR bulb flickers out, and KBLW returns to dead air.
4. **The Sixth Voice (`the_sixth_voice`):** You uncover every buried layer of October 17, 2010: Arthur Hale's murder of Daniel Kestrel, the erased 2006 county records, Evelyn Voss's hidden life as Nora Vale, and the truth that she unlatched the basement door for the man who lived in the walls. With Hale in handcuffs, Nora threads Felix's restored 17-second strip onto the KBLW deck and opens the live 91.7 FM transmitter. Across Blackwood, radios wake from static to hear Daniel Kestrel's final words—returning a name and a voice to the man who officially never existed.

---

## K–M. Sixth voice, mysterious caller & final revelation

- **The Sixth Voice:** Daniel Kestrel keying the hot basement intercom at 2:17:04 AM on October 17, 2010, exposing Arthur Hale live on air during the 17 seconds Felix was forced to erase.
- **The Mysterious Caller:** Nora Vale (Evelyn Voss), routing an outbound VoIP call through KBLW's landline at 2:17 AM in 2026 to summon an unbiased detective before the building's demolition.
- **The Final Revelation:**
  - In **The Last Broadcast**, Arthur Hale is arrested using the sealed file, CCTV override log, and spliced tape; the 16-year cover-up ends and Nora speaks on air one final time.
  - In **The Sixth Voice**, the Detective also recovers Daniel Kestrel's erased identity, his crawlspace journal, and Felix's hidden 17-second cassette, uncovering Evelyn's role in unlatching the door and broadcasting Daniel's restored voice across Blackwood so the man who "officially never existed" is finally heard and remembered.

---

## N. Timeline & consistency checks

- **2026 − 16 = 2010:** Exact match (October 17, 2010 → October 17, 2026).
- **Character age math:** Every surviving character ages exactly +16 years between 2010 and 2026 (Nora/Evelyn 32→48, Felix 26→42, Dr. Saira 34→50, Jonah 43→59, Arthur Hale 50→66; Hale served 30 years on Blackwood Police before retiring in his early 60s).
- **2:17 AM & 17 seconds:** Both occur on October 17, 2010 (2:17:00–2:17:17 AM), echoing the date (17th) and Nora's 2:17 AM 2026 timer.
- **Five known voices vs. Sixth Voice:** Evelyn, Felix, Saira, Jonah, and Hale = 5; Daniel Kestrel = 6th.
- **Nora / Evelyn identity:** One person (`nora_vale` is present-day suspect; `evelyn_voss` is non-suspect historical identity). Voice change explained realistically via October 17, 2010 throat trauma treated by Dr. Saira Rahman (`saira_laryngeal_note`).
- **No un-foreshadowed twists:** Every claim in every ending maps directly to physical clues and dialogue flags discoverable during gameplay.
- **Tone & content rating:** Strictly grounded psychological suspense — no supernatural twists, no gore, no graphic violence.
