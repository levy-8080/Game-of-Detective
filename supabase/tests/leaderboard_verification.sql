-- DEAD AIR — PostgreSQL / Supabase Leaderboard Verification Script
--
-- Purpose:
--   Verifies schema structure, RLS enforcement, least-privilege anon permissions,
--   submit_game_run() RPC validation, duplicate client_run_id idempotency, and
--   both personal-best leaderboard views inside a single rolled-back transaction.
--
-- Usage (requires a live Supabase or PostgreSQL instance with the migration applied):
--   psql "$DATABASE_URL" -v ON_ERROR_STOP=1 -f supabase/tests/leaderboard_verification.sql
--
-- Every test runs inside BEGIN ... ROLLBACK so no test rows persist.

begin;

-- ============================================================================
-- 1. Verify RLS is enabled and direct anon writes are blocked
-- ============================================================================
do $$
declare
    v_rls_enabled boolean;
begin
    select c.relrowsecurity
    into v_rls_enabled
    from pg_catalog.pg_class as c
    join pg_catalog.pg_namespace as n on n.oid = c.relnamespace
    where n.nspname = 'public'
      and c.relname = 'game_runs';

    if v_rls_enabled is distinct from true then
        raise exception 'FAIL: RLS is not enabled on public.game_runs';
    end if;
end $$;

set local role anon;

-- Direct INSERT by anon must fail with insufficient_privilege (42501).
do $$
begin
    insert into public.game_runs (
        client_run_id, player_name, final_score, score_formula_version,
        duration_ms, ending_id, accused_suspect_id, accusation_correct,
        clues_found, locations_visited, completed, speedrun_eligible
    ) values (
        '00000000-0000-4000-8000-000000000001', 'DirectHacker', 1850,
        '1.0-provisional', 50000, 'the_sixth_voice', 'arthur_hale', true,
        14, 4, true, true
    );
    raise exception 'FAIL: Direct INSERT into public.game_runs should have been rejected for anon';
exception
    when insufficient_privilege then
        null; -- expected
end $$;

-- Direct SELECT of client_run_id or accused_suspect_id by anon must fail.
do $$
declare
    v_id uuid;
begin
    select client_run_id into v_id from public.game_runs limit 1;
    raise exception 'FAIL: Direct SELECT of client_run_id should have been rejected for anon';
exception
    when insufficient_privilege then
        null; -- expected
end $$;

do $$
declare
    v_accused text;
begin
    select accused_suspect_id into v_accused from public.game_runs limit 1;
    raise exception 'FAIL: Direct SELECT of accused_suspect_id should have been rejected for anon';
exception
    when insufficient_privilege then
        null; -- expected
end $$;

-- ============================================================================
-- 2. Verify RPC validation rejects invalid nicknames, scores, durations,
--    endings, and invalid speedrun eligibility
-- ============================================================================
do $$
begin
    -- Too short nickname
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000010', 'ab', 1100, '1.0-provisional',
        90000, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );
    raise exception 'FAIL: Short nickname should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

do $$
begin
    -- Illegal characters in nickname
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000011', 'Det<script>', 1100, '1.0-provisional',
        90000, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );
    raise exception 'FAIL: Nickname with special characters should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

do $$
begin
    -- Negative / excessive score
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000012', 'ValidName', 9999, '1.0-provisional',
        90000, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );
    raise exception 'FAIL: Excessive score should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

do $$
begin
    -- Zero duration cannot be speedrun_eligible
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000013', 'ZeroTime', 1100, '1.0-provisional',
        0, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );
    raise exception 'FAIL: Zero-duration speedrun should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

do $$
begin
    -- Wrong accusation cannot be speedrun_eligible
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000014', 'WrongFast', 400, '1.0-provisional',
        25000, 'the_wrong_accusation', 'felix_marr', false, 5, 2, true, true
    );
    raise exception 'FAIL: Incorrect accusation speedrun should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

do $$
begin
    -- Dead Air (failed case) cannot be speedrun_eligible even if accusation_correct=true
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000015', 'RushedGuess', 175, '1.0-provisional',
        12000, 'dead_air', 'arthur_hale', true, 1, 1, true, true
    );
    raise exception 'FAIL: Dead Air speedrun should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

do $$
begin
    -- Incomplete run rejected
    perform public.submit_game_run(
        '00000000-0000-4000-8000-000000000016', 'IncompleteRun', 100, '1.0-provisional',
        12000, 'dead_air', 'arthur_hale', false, 1, 1, false, false
    );
    raise exception 'FAIL: Incomplete run should be rejected';
exception
    when invalid_parameter_value then null;
end $$;

-- ============================================================================
-- 3. Verify valid submissions, duplicate idempotency, personal-best views,
--    and rejection of UPDATE / DELETE by anon
-- ============================================================================
do $$
declare
    v_res1 jsonb;
    v_res_dup jsonb;
    v_top_detective record;
    v_top_speedrun record;
    v_best_count integer;
    v_speed_count integer;
begin
    -- Player Alice: lower score run (fast), then higher score run (slower)
    v_res1 := public.submit_game_run(
        '11111111-1111-4111-8111-111111111111', 'Alice_Blackwood', 1100, '1.0-provisional',
        85000, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );
    if (v_res1 ->> 'status') <> 'created' or (v_res1 ->> 'duplicate')::boolean <> false then
        raise exception 'FAIL: First submission did not return created';
    end if;

    -- Duplicate client_run_id must return duplicate=true and NOT insert a second row
    v_res_dup := public.submit_game_run(
        '11111111-1111-4111-8111-111111111111', 'Alice_Blackwood', 1100, '1.0-provisional',
        85000, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );
    if (v_res_dup ->> 'status') <> 'duplicate' or (v_res_dup ->> 'duplicate')::boolean <> true then
        raise exception 'FAIL: Duplicate client_run_id did not return duplicate';
    end if;

    -- Same player (different case!) achieves a higher score in slower time
    perform public.submit_game_run(
        '11111111-1111-4111-8111-111111111112', 'alice_blackwood', 1850, '1.0-provisional',
        210000, 'the_sixth_voice', 'arthur_hale', true, 14, 4, true, true
    );

    -- Player Bob: wrong accusation (very fast, must NOT appear in speedrun view)
    perform public.submit_game_run(
        '22222222-2222-4222-8222-222222222221', 'Bob_Vance', 430, '1.0-provisional',
        30000, 'the_wrong_accusation', 'felix_marr', false, 5, 2, true, false
    );

    -- Player Carol: eligible speedrun faster than Alice's 85s
    perform public.submit_game_run(
        '33333333-3333-4333-8333-333333333331', 'Carol-91', 1130, '1.0-provisional',
        72000, 'the_last_broadcast', 'arthur_hale', true, 5, 4, true, true
    );

    -- Verify Best Detective view deduplicates Alice (3 distinct players total)
    -- and ranks Alice (1850) #1.
    select count(*) into v_best_count from public.leaderboard_best_detective;
    if v_best_count <> 3 then
        raise exception 'FAIL: Expected 3 personal-best rows in leaderboard_best_detective, got %', v_best_count;
    end if;

    select * into v_top_detective
    from public.leaderboard_best_detective
    where rank = 1;
    if lower(v_top_detective.player_name) <> 'alice_blackwood' or v_top_detective.final_score <> 1850 then
        raise exception 'FAIL: Expected Alice (1850) at rank 1 in Best Detective';
    end if;

    -- Verify Fastest Speedrun view excludes Bob (2 players: Carol 72s #1, Alice 85s #2).
    select count(*) into v_speed_count from public.leaderboard_fastest_speedrun;
    if v_speed_count <> 2 then
        raise exception 'FAIL: Expected 2 eligible rows in leaderboard_fastest_speedrun, got %', v_speed_count;
    end if;

    select * into v_top_speedrun
    from public.leaderboard_fastest_speedrun
    where rank = 1;
    if v_top_speedrun.player_name <> 'Carol-91' or v_top_speedrun.duration_ms <> 72000 then
        raise exception 'FAIL: Expected Carol-91 (72000 ms) at rank 1 in Fastest Speedrun';
    end if;
end $$;

-- Direct UPDATE by anon must fail.
do $$
begin
    update public.game_runs set final_score = 5000;
    raise exception 'FAIL: Direct UPDATE on public.game_runs should be rejected for anon';
exception
    when insufficient_privilege then null;
end $$;

-- Direct DELETE by anon must fail.
do $$
begin
    delete from public.game_runs;
    raise exception 'FAIL: Direct DELETE on public.game_runs should be rejected for anon';
exception
    when insufficient_privilege then null;
end $$;

rollback;
