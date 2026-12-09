# DEAD AIR — Supabase Database Schema & Security

This directory contains the PostgreSQL migration and verification test script for
DEAD AIR's online leaderboard (**Milestone M7**).

## Layout

```text
supabase/
├── migrations/
│   └── 20261209000001_create_dead_air_leaderboard.sql
├── tests/
│   └── leaderboard_verification.sql
└── README.md
```

## Schema Overview

### Table: `public.game_runs`
Stores completed DEAD AIR runs submitted from the browser WASM engine:

| Column | Type | Constraints / Purpose |
|---|---|---|
| `id` | `uuid` PK | Server-generated primary key (`gen_random_uuid()`) |
| `client_run_id` | `uuid` UNIQUE | Client-generated UUID for idempotent submissions (excluded from public column grants) |
| `player_name` | `text` | Trimmed, 3–20 chars, alphanumeric start/end, `[A-Za-z0-9 _-]`, no double spaces |
| `final_score` | `integer` | `0..5000` (`0..2500` enforced in RPC for `1.0-provisional`) |
| `score_formula_version` | `text` | `'1.0-provisional'` or `'1.0'` |
| `duration_ms` | `bigint` | `0..86400000` (must be `> 0` for eligible speedruns) |
| `ending_id` | `text` | Canonical M6 endings (`the_last_broadcast`, `the_wrong_accusation`, `dead_air`, `the_sixth_voice`) |
| `accused_suspect_id` | `text` | Present-day suspects (`nora_vale`, `felix_marr`, `saira_rahman`, `jonah_pike`, `arthur_hale`) |
| `accusation_correct` | `boolean` | Checked for consistency with `ending_id` |
| `clues_found` | `integer` | `0..14` |
| `locations_visited` | `integer` | `1..4` |
| `completed` | `boolean` | Must be `true` |
| `speedrun_eligible` | `boolean` | May be `true` only if `completed`, `accusation_correct`, `duration_ms > 0`, and solved ending |
| `created_at` | `timestamptz` | Always server-generated (`default now()`) |

### Public Views (`WITH (security_invoker = true)`)
Both views deduplicate per case-insensitive `player_name` (`DISTINCT ON (lower(player_name))`) so each player's personal best appears once per category, with fully deterministic tie-breaking (`id ASC` final tie-breaker):

1. **`public.leaderboard_best_detective`** — ranks completed runs by `final_score DESC, accusation_correct DESC, duration_ms ASC, created_at ASC, id ASC`.
2. **`public.leaderboard_fastest_speedrun`** — includes only runs with `completed = true AND accusation_correct = true AND speedrun_eligible = true AND duration_ms > 0`, ranked by `duration_ms ASC, final_score DESC, created_at ASC, id ASC`.

### Controlled Submission RPC: `public.submit_game_run(...)`
- `SECURITY DEFINER` with `SET search_path = ''` and schema-qualified `public.game_runs`.
- Validates every parameter, ignores client timestamps, and uses `INSERT ... ON CONFLICT (client_run_id) DO NOTHING` for idempotency.
- Returns JSONB `{ status: "created" | "duplicate", duplicate: bool, ... }`.
- `EXECUTE` revoked from `PUBLIC` and granted only to `anon, authenticated`.

## Security Model & Honest Limitations

- **Row Level Security** is enabled on `public.game_runs`.
- `anon` and `authenticated` have **no** `INSERT`, `UPDATE`, `DELETE`, or `TRUNCATE` privileges on `public.game_runs` and cannot read `client_run_id`.
- Browser requests authenticate with the modern Supabase **publishable key** (`sb_publishable_...`) via the `apikey` HTTP header — never a secret key (`sb_secret_...`) or `service_role` key.
- **Client-side trust limitation:** Because the C++17 game engine executes locally in the player's browser as WebAssembly, a determined user can inspect or tamper with browser memory/requests to submit forged scores that pass schema validation. RLS and RPC checks protect database integrity and prevent tampering with other players' rows, **not** cryptographic proof of gameplay authenticity. A future production anti-cheat system would require trusted server-side replay of a decision log.

## Setup & Verification

See [docs/SUPABASE_SETUP.md](../docs/SUPABASE_SETUP.md) for step-by-step project setup and migration instructions.
