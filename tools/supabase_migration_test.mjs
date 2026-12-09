// DEAD AIR — Static SQL Migration & Security Verification Audit (Milestone M7).
//
// NOTE: This script performs deterministic static verification of the SQL
// migration, PostgreSQL test fixture, example config, and .gitignore rules.
// It does NOT substitute for executing the SQL against a live PostgreSQL /
// Supabase database (see supabase/tests/leaderboard_verification.sql).
//
// Run: node tools/supabase_migration_test.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(__dirname, "..");

const migrationPath = path.join(
    repoRoot,
    "supabase/migrations/20261209000001_create_dead_air_leaderboard.sql"
);
const pgTestPath = path.join(repoRoot, "supabase/tests/leaderboard_verification.sql");
const exampleConfigPath = path.join(repoRoot, "web/js/supabase-config.example.js");
const gitignorePath = path.join(repoRoot, ".gitignore");

function readSqlNormalized(filePath) {
    assert.ok(fs.existsSync(filePath), `Missing file: ${filePath}`);
    const raw = fs.readFileSync(filePath, "utf8");
    // Strip -- single-line comments for structural SQL assertions.
    const noComments = raw.replace(/--[^\n]*/g, "");
    return { raw, sql: noComments, lower: noComments.toLowerCase() };
}

function runAudit() {
    const { sql, lower } = readSqlNormalized(migrationPath);

    // 1. Table & required columns
    assert.match(lower, /create table if not exists public\.game_runs\s*\(/);
    const requiredColumns = [
        "id uuid primary key default gen_random_uuid()",
        "client_run_id uuid not null unique",
        "player_name text not null",
        "final_score integer not null",
        "score_formula_version text not null",
        "duration_ms bigint not null",
        "ending_id text not null",
        "accused_suspect_id text not null",
        "accusation_correct boolean not null",
        "clues_found integer not null",
        "locations_visited integer not null",
        "completed boolean not null",
        "speedrun_eligible boolean not null",
        "created_at timestamptz not null default now()",
    ];
    for (const col of requiredColumns) {
        assert.ok(lower.includes(col), `Migration missing required column definition: ${col}`);
    }

    // 2. Constraints covering all validation rules
    const requiredConstraints = [
        "game_runs_player_name_length_chk",
        "game_runs_player_name_trimmed_chk",
        "game_runs_player_name_format_chk",
        "game_runs_player_name_no_double_space_chk",
        "game_runs_final_score_range_chk",
        "game_runs_score_formula_version_chk",
        "game_runs_duration_range_chk",
        "game_runs_ending_id_chk",
        "game_runs_accused_suspect_id_chk",
        "game_runs_clues_found_chk",
        "game_runs_locations_visited_chk",
        "game_runs_completed_chk",
        "game_runs_ending_accusation_consistency_chk",
        "game_runs_speedrun_eligibility_chk",
    ];
    for (const name of requiredConstraints) {
        assert.ok(lower.includes(`constraint ${name}`), `Migration missing constraint: ${name}`);
    }

    // All four canonical endings and five suspects must be listed in constraints.
    for (const ending of [
        "'the_last_broadcast'",
        "'the_wrong_accusation'",
        "'dead_air'",
        "'the_sixth_voice'",
    ]) {
        assert.ok(lower.includes(ending), `Migration missing canonical ending ${ending}`);
    }
    for (const suspect of [
        "'nora_vale'",
        "'felix_marr'",
        "'saira_rahman'",
        "'jonah_pike'",
        "'arthur_hale'",
    ]) {
        assert.ok(lower.includes(suspect), `Migration missing suspect ${suspect}`);
    }

    // 3. Indexes for both leaderboards + personal best deduplication
    const requiredIndexes = [
        "idx_game_runs_best_detective_rank",
        "idx_game_runs_best_detective_player",
        "idx_game_runs_fastest_speedrun_rank",
        "idx_game_runs_fastest_speedrun_player",
    ];
    for (const idx of requiredIndexes) {
        assert.ok(lower.includes(`create index if not exists ${idx}`), `Missing index: ${idx}`);
    }

    // 4. Two public views with security_invoker = true, personal-best deduplication,
    //    deterministic ordering, and zero exposure of client_run_id or accused_suspect_id.
    const bestViewMatch = lower.match(
        /create or replace view public\.leaderboard_best_detective([\s\S]*?);/
    );
    assert.ok(bestViewMatch, "Missing public.leaderboard_best_detective view");
    assert.ok(bestViewMatch[1].includes("with (security_invoker = true)"));
    assert.ok(bestViewMatch[1].includes("distinct on (lower(r.player_name))"));
    assert.ok(bestViewMatch[1].includes("final_score desc"));
    assert.ok(bestViewMatch[1].includes("accusation_correct desc"));
    assert.ok(bestViewMatch[1].includes("duration_ms asc"));
    assert.ok(bestViewMatch[1].includes("created_at asc"));
    assert.equal(bestViewMatch[1].includes("client_run_id"), false);
    assert.equal(bestViewMatch[1].includes("accused_suspect_id"), false);

    const speedViewMatch = lower.match(
        /create or replace view public\.leaderboard_fastest_speedrun([\s\S]*?);/
    );
    assert.ok(speedViewMatch, "Missing public.leaderboard_fastest_speedrun view");
    assert.ok(speedViewMatch[1].includes("with (security_invoker = true)"));
    assert.ok(speedViewMatch[1].includes("distinct on (lower(r.player_name))"));
    assert.ok(speedViewMatch[1].includes("r.completed = true"));
    assert.ok(speedViewMatch[1].includes("r.accusation_correct = true"));
    assert.ok(speedViewMatch[1].includes("r.speedrun_eligible = true"));
    assert.ok(speedViewMatch[1].includes("r.duration_ms > 0"));
    assert.equal(speedViewMatch[1].includes("client_run_id"), false);
    assert.equal(speedViewMatch[1].includes("accused_suspect_id"), false);

    // 5. Row Level Security & least-privilege grants
    assert.ok(lower.includes("alter table public.game_runs enable row level security"));
    assert.ok(lower.includes("revoke all on table public.game_runs from public, anon, authenticated"));
    assert.ok(lower.includes("for select\n    to anon, authenticated\n    using (completed = true)"));
    assert.ok(lower.includes("grant select on table public.leaderboard_best_detective to anon, authenticated"));
    assert.ok(lower.includes("grant select on table public.leaderboard_fastest_speedrun to anon, authenticated"));
    // No direct INSERT/UPDATE/DELETE grants on game_runs for anon/authenticated.
    assert.equal(/\bgrant\s+(insert|update|delete|all)\b[^;]*public\.game_runs/.test(lower), false);
    assert.equal(/\bfor\s+(insert|update|delete|all)\b[^;]*public\.game_runs/.test(lower), false);

    // Column-level SELECT grant on game_runs must omit client_run_id and accused_suspect_id.
    const colGrantMatch = lower.match(
        /grant select\s*\(([\s\S]*?)\)\s*on table public\.game_runs to anon, authenticated;/
    );
    assert.ok(colGrantMatch, "Expected column-scoped SELECT grant on public.game_runs");
    assert.equal(colGrantMatch[1].includes("client_run_id"), false);
    assert.equal(colGrantMatch[1].includes("accused_suspect_id"), false);

    // 6. SECURITY DEFINER submission RPC safety
    const rpcMatch = lower.match(
        /create or replace function public\.submit_game_run\s*\(([\s\S]*?)\)\s*returns jsonb([\s\S]*?)\$\$;/
    );
    assert.ok(rpcMatch, "Missing public.submit_game_run function");
    assert.equal(
        rpcMatch[1].includes("created_at"),
        false,
        "submit_game_run must NEVER accept client-supplied created_at"
    );
    assert.ok(rpcMatch[2].includes("security definer"));
    assert.ok(rpcMatch[2].includes("set search_path = ''"));
    assert.ok(rpcMatch[2].includes("insert into public.game_runs"));
    assert.ok(rpcMatch[2].includes("on conflict (client_run_id) do nothing"));
    assert.equal(/\bexecute\s+/.test(rpcMatch[2]), false, "RPC must not use dynamic SQL EXECUTE");

    assert.ok(lower.includes("revoke all on function public.submit_game_run("));
    assert.ok(lower.includes("grant execute on function public.submit_game_run("));

    // Verify balanced dollar-quote blocks and parentheses sanity.
    const dollarTags = (sql.match(/\$\$/g) || []).length;
    assert.equal(dollarTags % 2, 0, "Unbalanced $$ delimiter in SQL migration");

    // 7. PostgreSQL runtime verification fixture sanity
    const pgTest = readSqlNormalized(pgTestPath);
    assert.ok(pgTest.lower.includes("begin;"));
    assert.ok(pgTest.lower.includes("rollback;"));
    assert.ok(pgTest.lower.includes("set local role anon;"));
    assert.ok(pgTest.lower.includes("insufficient_privilege"));
    assert.ok(pgTest.lower.includes("invalid_parameter_value"));

    // 8. Secret-hygiene check on example config & .gitignore
    const exampleCfg = fs.readFileSync(exampleConfigPath, "utf8");
    const exampleNoComments = exampleCfg.replace(/\/\/[^\n]*/g, "");
    assert.ok(exampleNoComments.includes("sb_publishable_YOUR_PUBLISHABLE_KEY_HERE"));
    assert.equal(exampleNoComments.includes("sb_secret_"), false);
    assert.equal(/eyJhbGciOi/.test(exampleNoComments), false, "Example config must not include JWT keys");

    const gitignore = fs.readFileSync(gitignorePath, "utf8");
    assert.ok(
        gitignore.includes("/web/js/supabase-config.local.js"),
        ".gitignore must exclude /web/js/supabase-config.local.js"
    );

    console.log(
        "SUPABASE MIGRATION STATIC AUDIT PASS (table, 14 constraints, 4 indexes, 2 security_invoker views, RLS, RPC, and secret hygiene verified)"
    );
}

try {
    runAudit();
} catch (err) {
    console.error("SUPABASE MIGRATION STATIC AUDIT FAIL:", err);
    process.exit(1);
}
