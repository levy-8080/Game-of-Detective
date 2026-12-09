# DEAD AIR — Supabase Setup Guide (Milestone M7)

This guide explains how the project owner can connect DEAD AIR's static browser
frontend to a real **Supabase PostgreSQL** project for the **Best Detective**
and **Fastest Speedrun** leaderboards.

> [!NOTE]
> DEAD AIR runs completely offline without Supabase credentials. If no local
> credentials are configured, the Main Menu, full production story, all four
> endings, and local C++ scoring continue to work normally while the Leaderboard
> clearly reports that it is not yet configured.

---

## 1. Create a Supabase Project

1. Sign in to [Supabase](https://supabase.com) and click **New project**.
2. Choose an organization, enter a project name (e.g., `dead-air-leaderboard`),
   set a strong database password (keep it private — **never** commit it), and
   select the nearest region.
3. Wait until the project finishes provisioning.

## 2. Open the SQL Editor (or Use Supabase CLI Migrations)

- **Dashboard SQL Editor (recommended if Supabase CLI is not installed):**
  Open your project dashboard → **SQL Editor** → **New query**.
- **Supabase CLI (optional, if installed locally):**
  Link the project and push the migration in `supabase/migrations/`.

## 3. Apply the Database Migration

1. Open [supabase/migrations/20261209000001_create_dead_air_leaderboard.sql](../supabase/migrations/20261209000001_create_dead_air_leaderboard.sql).
2. Copy its entire contents into the Supabase SQL Editor and click **Run**.
3. This creates:
   - Table `public.game_runs` with validation constraints and 4 ranking indexes.
   - Public `security_invoker = true` views `public.leaderboard_best_detective` and
     `public.leaderboard_fastest_speedrun` (personal best per nickname, deterministic
     tie-breakers, excluding `client_run_id` and `accused_suspect_id`).
   - Row Level Security (`ALTER TABLE public.game_runs ENABLE ROW LEVEL SECURITY`)
     with column-scoped `SELECT` only for `anon, authenticated` (no direct
     `INSERT`/`UPDATE`/`DELETE`).
   - `SECURITY DEFINER` idempotent submission RPC `public.submit_game_run(...)`
     with `SET search_path = ''`.

### Optional: Verify RLS, Permissions, and RPC Rules Against Live PostgreSQL
Paste [supabase/tests/leaderboard_verification.sql](../supabase/tests/leaderboard_verification.sql)
into the SQL Editor (or run it via `psql "$DATABASE_URL" -v ON_ERROR_STOP=1 -f supabase/tests/leaderboard_verification.sql`).
The entire test script executes inside `BEGIN ... ROLLBACK`, so **zero test rows
remain** in your database after verification.

## 4. Obtain Your Project URL

In the Supabase Dashboard:
- Go to **Project Settings → Data API** (or **General**).
- Copy the **Project URL**, which looks like:
  ```text
  https://<your-project-ref>.supabase.co
  ```

## 5. Obtain Your Publishable API Key

In the Supabase Dashboard:
- Go to **Project Settings → API Keys**.
- Copy the current **Publishable key** (`sb_publishable_...`).

> [!CAUTION]
> **NEVER** copy a **Secret key** (`sb_secret_...`) or legacy **`service_role`**
> key into browser code or commit it to Git. DEAD AIR's config validator
> (`web/js/supabase-config.js`) explicitly blocks secret/service-role keys in the
> browser.

## 6. Configure Local Frontend Settings

1. Copy the commit-safe template to the git-ignored local config file:
   ```bash
   cp web/js/supabase-config.example.js web/js/supabase-config.local.js
   ```
2. Open `web/js/supabase-config.local.js` (already ignored by `.gitignore`) and
   paste your real Project URL and Publishable API Key:
   ```js
   export const SUPABASE_CONFIG = Object.freeze({
       url: "https://<your-project-ref>.supabase.co",
       publishableKey: "sb_publishable_<your-key>",
   });
   ```
3. Verify Git ignores the file before ever committing:
   ```bash
   git check-ignore -v web/js/supabase-config.local.js
   ```

## 7. Test Reading the Leaderboards

Start the local HTTP server (never open `index.html` via `file://`):

```bash
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

1. Open `http://127.0.0.1:8000/index.html` in Chrome or Firefox.
2. Click **Leaderboard** on the Main Menu.
3. Verify both tabs (**Best Detective** and **Fastest Speedrun**) load cleanly
   (displaying `"No Records Yet"` on a brand-new database rather than an error).

Optional `curl` read check (note: modern `sb_publishable_...` keys use the
`apikey` header, **not** `Authorization: Bearer`):

```bash
curl -sS "https://<your-project-ref>.supabase.co/rest/v1/leaderboard_best_detective?select=rank,player_name,final_score,ending_id,clues_found,created_at&order=rank.asc&limit=10" \
  -H "apikey: sb_publishable_<your-key>"
```

## 8. Test Submitting a Completed Run

1. Click **New Investigation** in `http://127.0.0.1:8000/index.html` and finish an
   investigation (reaching any of the four endings).
2. On the Ending screen, verify the C++-computed **Detective Score**,
   **Completion Time**, **Clues**, and **Speedrun** status.
3. Enter a 3–20 character nickname (e.g., `Det_Vance`) and click **Submit Score**.
4. Confirm the status shows *"Run submitted to the Blackwood Detective Archive."*
   and the Submit button locks to *"Submitted"*.
5. Click **Leaderboard** to verify your entry appears under **Best Detective**
   (and under **Fastest Speedrun** if you reached a solved ending with positive
   duration).
6. Click **New Investigation** and verify the previous run cannot be resubmitted.

---

## Security Limitations (Important Honest Note)

- **RLS + RPC protect database integrity:** Anonymous visitors cannot update or
  delete existing records, cannot insert directly into `public.game_runs`, cannot
  read `client_run_id` or `accused_suspect_id`, and cannot bypass field/range/ending
  validation in `submit_game_run(...)`.
- **Client-side execution cannot be cheat-proof:** Because the C++17 game engine
  runs inside the user's browser as WebAssembly, a malicious player with browser
  DevTools can inspect network calls and send a forged RPC payload containing a
  valid-looking score or time. For a university demonstration, RLS + RPC range and
  consistency checks are the right balance; preventing forged runs in a competitive
  production release would require a trusted server-side validator replaying a
  signed decision log.
