-- DEAD AIR — Milestone M7 Supabase Leaderboard Migration
--
-- Creates:
--   1. public.game_runs                    (completed game runs with strict constraints)
--   2. Performance indexes                 (Best Detective & Fastest Speedrun rankings)
--   3. public.leaderboard_best_detective   (personal-best score ranking, security_invoker)
--   4. public.leaderboard_fastest_speedrun (personal-best eligible speedrun ranking, security_invoker)
--   5. Row Level Security & least-privilege grants (read-only public views; no direct writes)
--   6. public.submit_game_run(...)         (SECURITY DEFINER idempotent submission RPC)
--
-- Security note:
--   Because the C++17 game engine executes client-side via WebAssembly, RLS and
--   RPC validation protect database integrity and enforce schema/domain rules,
--   but cannot cryptographically prove a client-reported score is authentic.
--   Stronger anti-cheat authenticity would require trusted server-side replay.

-- Note: gen_random_uuid() is built into PostgreSQL 13+ (pg_catalog), so no
-- superuser extension installation is required.

-- ============================================================================
-- 1. Main table: public.game_runs
-- ============================================================================
create table if not exists public.game_runs (
    id uuid primary key default gen_random_uuid(),
    client_run_id uuid not null unique,
    player_name text not null,
    final_score integer not null,
    score_formula_version text not null,
    duration_ms bigint not null,
    ending_id text not null,
    accused_suspect_id text not null,
    accusation_correct boolean not null,
    clues_found integer not null,
    locations_visited integer not null,
    completed boolean not null,
    speedrun_eligible boolean not null,
    created_at timestamptz not null default now(),

    -- Nickname: 3-20 chars, trimmed, alphanumeric start/end, allowed characters only,
    -- no consecutive whitespace.
    constraint game_runs_player_name_length_chk
        check (char_length(player_name) between 3 and 20),
    constraint game_runs_player_name_trimmed_chk
        check (player_name = btrim(player_name)),
    constraint game_runs_player_name_format_chk
        check (player_name ~ '^[A-Za-z0-9][A-Za-z0-9 _-]{1,18}[A-Za-z0-9]$'),
    constraint game_runs_player_name_no_double_space_chk
        check (player_name !~ '[[:space:]]{2,}'),

    -- Score and scoring formula version bounds.
    constraint game_runs_final_score_range_chk
        check (final_score between 0 and 5000),
    constraint game_runs_score_formula_version_chk
        check (score_formula_version in ('1.0-provisional', '1.0')),

    -- Duration: 0 ms up to 24 hours; speedruns strictly require > 0 ms.
    constraint game_runs_duration_range_chk
        check (duration_ms between 0 and 86400000),

    -- Canonical M6 endings and present-day suspects.
    constraint game_runs_ending_id_chk
        check (ending_id in (
            'the_last_broadcast',
            'the_wrong_accusation',
            'dead_air',
            'the_sixth_voice'
        )),
    constraint game_runs_accused_suspect_id_chk
        check (accused_suspect_id in (
            'nora_vale',
            'felix_marr',
            'saira_rahman',
            'jonah_pike',
            'arthur_hale'
        )),

    -- Investigation progress bounds (14 production clues, 4 production locations).
    constraint game_runs_clues_found_chk
        check (clues_found between 0 and 14),
    constraint game_runs_locations_visited_chk
        check (locations_visited between 1 and 4),

    -- Only completed runs may be stored.
    constraint game_runs_completed_chk
        check (completed = true),

    -- Ending vs accusation consistency (mirrors C++ EndingManager & ProductionWorld).
    constraint game_runs_ending_accusation_consistency_chk
        check (
            (ending_id = 'the_wrong_accusation' and accusation_correct = false)
            or (ending_id in ('the_last_broadcast', 'the_sixth_voice') and accusation_correct = true)
            or (ending_id = 'dead_air')
        ),

    -- Speedrun eligibility consistency (mirrors C++ ScoreManager & EndingDef::countsAsSolved).
    constraint game_runs_speedrun_eligibility_chk
        check (
            not speedrun_eligible
            or (
                completed = true
                and accusation_correct = true
                and duration_ms > 0
                and ending_id in ('the_last_broadcast', 'the_sixth_voice')
            )
        )
);

comment on table public.game_runs is
    'Completed DEAD AIR game runs submitted from the browser WASM engine via submit_game_run RPC.';
comment on column public.game_runs.client_run_id is
    'Client-generated UUID used exclusively for idempotent submission deduplication.';
comment on column public.game_runs.created_at is
    'Server-generated UTC timestamp; client timestamps are never accepted.';

-- ============================================================================
-- 2. Indexes for leaderboard queries and personal-best deduplication
-- ============================================================================
create index if not exists idx_game_runs_best_detective_rank
    on public.game_runs (
        final_score desc,
        accusation_correct desc,
        duration_ms asc,
        created_at asc,
        id asc
    )
    where (completed = true);

create index if not exists idx_game_runs_best_detective_player
    on public.game_runs (
        lower(player_name),
        final_score desc,
        accusation_correct desc,
        duration_ms asc,
        created_at asc,
        id asc
    )
    where (completed = true);

create index if not exists idx_game_runs_fastest_speedrun_rank
    on public.game_runs (
        duration_ms asc,
        final_score desc,
        created_at asc,
        id asc
    )
    where (
        completed = true
        and accusation_correct = true
        and speedrun_eligible = true
        and duration_ms > 0
    );

create index if not exists idx_game_runs_fastest_speedrun_player
    on public.game_runs (
        lower(player_name),
        duration_ms asc,
        final_score desc,
        created_at asc,
        id asc
    )
    where (
        completed = true
        and accusation_correct = true
        and speedrun_eligible = true
        and duration_ms > 0
    );

-- ============================================================================
-- 3. Public Leaderboard Views (personal best per player, security_invoker)
-- ============================================================================

-- A. Best Detective:
--    One personal-best entry per case-insensitive player_name.
--    Deterministic ordering:
--      1. final_score DESC
--      2. accusation_correct DESC
--      3. duration_ms ASC
--      4. created_at ASC
--      5. id ASC (deterministic tie-breaker)
create or replace view public.leaderboard_best_detective
with (security_invoker = true) as
with personal_best as (
    select distinct on (lower(r.player_name))
        r.id,
        r.player_name,
        r.final_score,
        r.score_formula_version,
        r.ending_id,
        r.accusation_correct,
        r.clues_found,
        r.locations_visited,
        r.duration_ms,
        r.created_at
    from public.game_runs as r
    where r.completed = true
    order by
        lower(r.player_name),
        r.final_score desc,
        r.accusation_correct desc,
        r.duration_ms asc,
        r.created_at asc,
        r.id asc
)
select
    row_number() over (
        order by
            pb.final_score desc,
            pb.accusation_correct desc,
            pb.duration_ms asc,
            pb.created_at asc,
            pb.id asc
    )::integer as rank,
    pb.player_name,
    pb.final_score,
    pb.score_formula_version,
    pb.ending_id,
    pb.accusation_correct,
    pb.clues_found,
    pb.locations_visited,
    pb.duration_ms,
    pb.created_at
from personal_best as pb
order by rank asc;

-- B. Fastest Speedrun:
--    Includes only completed, correct-accusation, speedrun-eligible runs with
--    strictly positive duration_ms. One personal best per player_name.
--    Deterministic ordering:
--      1. duration_ms ASC
--      2. final_score DESC
--      3. created_at ASC
--      4. id ASC
create or replace view public.leaderboard_fastest_speedrun
with (security_invoker = true) as
with personal_best as (
    select distinct on (lower(r.player_name))
        r.id,
        r.player_name,
        r.duration_ms,
        r.final_score,
        r.score_formula_version,
        r.ending_id,
        r.clues_found,
        r.locations_visited,
        r.created_at
    from public.game_runs as r
    where r.completed = true
      and r.accusation_correct = true
      and r.speedrun_eligible = true
      and r.duration_ms > 0
    order by
        lower(r.player_name),
        r.duration_ms asc,
        r.final_score desc,
        r.created_at asc,
        r.id asc
)
select
    row_number() over (
        order by
            pb.duration_ms asc,
            pb.final_score desc,
            pb.created_at asc,
            pb.id asc
    )::integer as rank,
    pb.player_name,
    pb.duration_ms,
    pb.final_score,
    pb.score_formula_version,
    pb.ending_id,
    pb.clues_found,
    pb.locations_visited,
    pb.created_at
from personal_best as pb
order by rank asc;

-- ============================================================================
-- 4. Row Level Security & Least-Privilege Permissions
-- ============================================================================
alter table public.game_runs enable row level security;

-- Revoke all direct privileges first; explicitly grant only column-scoped SELECT
-- (excluding client_run_id and accused_suspect_id so public queries cannot
-- harvest idempotency UUIDs or spoil the mystery culprit) while allowing
-- security_invoker views to execute cleanly under caller RLS.
revoke all on table public.game_runs from public, anon, authenticated;

grant select (
    id,
    player_name,
    final_score,
    score_formula_version,
    duration_ms,
    ending_id,
    accusation_correct,
    clues_found,
    locations_visited,
    completed,
    speedrun_eligible,
    created_at
) on table public.game_runs to anon, authenticated;

drop policy if exists game_runs_public_read_completed on public.game_runs;
create policy game_runs_public_read_completed
    on public.game_runs
    for select
    to anon, authenticated
    using (completed = true);

-- Grant read-only access to the two public leaderboard views.
revoke all on table public.leaderboard_best_detective from public, anon, authenticated;
revoke all on table public.leaderboard_fastest_speedrun from public, anon, authenticated;

grant select on table public.leaderboard_best_detective to anon, authenticated;
grant select on table public.leaderboard_fastest_speedrun to anon, authenticated;

-- ============================================================================
-- 5. Controlled Idempotent Submission RPC (SECURITY DEFINER)
-- ============================================================================
create or replace function public.submit_game_run(
    p_client_run_id uuid,
    p_player_name text,
    p_final_score integer,
    p_score_formula_version text,
    p_duration_ms bigint,
    p_ending_id text,
    p_accused_suspect_id text,
    p_accusation_correct boolean,
    p_clues_found integer,
    p_locations_visited integer,
    p_completed boolean,
    p_speedrun_eligible boolean
)
returns jsonb
language plpgsql
security definer
set search_path = ''
as $$
declare
    v_player_name text;
    v_formula_version text;
    v_ending_id text;
    v_accused_id text;
    v_inserted public.game_runs%rowtype;
    v_existing public.game_runs%rowtype;
begin
    -- 1. Validate client_run_id
    if p_client_run_id is null then
        raise exception 'client_run_id is required.'
            using errcode = '22023';
    end if;

    -- 2. Normalize and validate player nickname
    v_player_name := btrim(coalesce(p_player_name, ''));
    if char_length(v_player_name) < 3 or char_length(v_player_name) > 20 then
        raise exception 'Nickname must be between 3 and 20 characters.'
            using errcode = '22023';
    end if;
    if v_player_name !~ '^[A-Za-z0-9][A-Za-z0-9 _-]{1,18}[A-Za-z0-9]$'
       or v_player_name ~ '[[:space:]]{2,}' then
        raise exception 'Nickname may contain letters, digits, single spaces, hyphens, and underscores only.'
            using errcode = '22023';
    end if;

    -- 3. Validate completion status
    if p_completed is distinct from true then
        raise exception 'Only completed investigations may be submitted.'
            using errcode = '22023';
    end if;

    -- 4. Validate scoring formula version and score range
    v_formula_version := btrim(coalesce(p_score_formula_version, ''));
    if v_formula_version not in ('1.0-provisional', '1.0') then
        raise exception 'Unsupported score_formula_version.'
            using errcode = '22023';
    end if;

    if p_final_score is null or p_final_score < 0 or p_final_score > 5000 then
        raise exception 'final_score is out of allowed range (0..5000).'
            using errcode = '22023';
    end if;

    if v_formula_version = '1.0-provisional' and p_final_score > 2500 then
        raise exception 'final_score exceeds maximum allowed for formula 1.0-provisional.'
            using errcode = '22023';
    end if;

    -- 5. Validate duration
    if p_duration_ms is null or p_duration_ms < 0 or p_duration_ms > 86400000 then
        raise exception 'duration_ms must be between 0 and 86400000.'
            using errcode = '22023';
    end if;

    -- 6. Validate canonical ending & accused suspect IDs
    v_ending_id := btrim(coalesce(p_ending_id, ''));
    if v_ending_id not in (
        'the_last_broadcast',
        'the_wrong_accusation',
        'dead_air',
        'the_sixth_voice'
    ) then
        raise exception 'Invalid ending_id.'
            using errcode = '22023';
    end if;

    v_accused_id := btrim(coalesce(p_accused_suspect_id, ''));
    if v_accused_id not in (
        'nora_vale',
        'felix_marr',
        'saira_rahman',
        'jonah_pike',
        'arthur_hale'
    ) then
        raise exception 'Invalid accused_suspect_id.'
            using errcode = '22023';
    end if;

    if p_accusation_correct is null then
        raise exception 'accusation_correct is required.'
            using errcode = '22023';
    end if;

    -- 7. Validate clue and location counts
    if p_clues_found is null or p_clues_found < 0 or p_clues_found > 14 then
        raise exception 'clues_found must be between 0 and 14.'
            using errcode = '22023';
    end if;

    if p_locations_visited is null or p_locations_visited < 1 or p_locations_visited > 4 then
        raise exception 'locations_visited must be between 1 and 4.'
            using errcode = '22023';
    end if;

    -- 8. Validate cross-field consistency (ending, accusation, speedrun eligibility)
    if v_ending_id = 'the_wrong_accusation' and p_accusation_correct = true then
        raise exception 'the_wrong_accusation cannot have accusation_correct = true.'
            using errcode = '22023';
    end if;

    if v_ending_id in ('the_last_broadcast', 'the_sixth_voice')
       and p_accusation_correct = false then
        raise exception 'Solved endings require accusation_correct = true.'
            using errcode = '22023';
    end if;

    if p_speedrun_eligible is null then
        raise exception 'speedrun_eligible is required.'
            using errcode = '22023';
    end if;

    if p_speedrun_eligible = true then
        if p_accusation_correct <> true
           or p_duration_ms <= 0
           or v_ending_id not in ('the_last_broadcast', 'the_sixth_voice') then
            raise exception 'speedrun_eligible requires a solved ending, correct accusation, and duration_ms > 0.'
                using errcode = '22023';
        end if;
    end if;

    -- 9. Idempotent insert by client_run_id (created_at is always server-generated)
    insert into public.game_runs (
        client_run_id,
        player_name,
        final_score,
        score_formula_version,
        duration_ms,
        ending_id,
        accused_suspect_id,
        accusation_correct,
        clues_found,
        locations_visited,
        completed,
        speedrun_eligible
    )
    values (
        p_client_run_id,
        v_player_name,
        p_final_score,
        v_formula_version,
        p_duration_ms,
        v_ending_id,
        v_accused_id,
        p_accusation_correct,
        p_clues_found,
        p_locations_visited,
        true,
        p_speedrun_eligible
    )
    on conflict (client_run_id) do nothing
    returning * into v_inserted;

    if found then
        return jsonb_build_object(
            'status', 'created',
            'duplicate', false,
            'id', v_inserted.id,
            'player_name', v_inserted.player_name,
            'final_score', v_inserted.final_score,
            'duration_ms', v_inserted.duration_ms,
            'ending_id', v_inserted.ending_id,
            'speedrun_eligible', v_inserted.speedrun_eligible,
            'created_at', v_inserted.created_at
        );
    end if;

    -- Duplicate submission: return existing record cleanly without creating a second row.
    select *
    into v_existing
    from public.game_runs as r
    where r.client_run_id = p_client_run_id;

    return jsonb_build_object(
        'status', 'duplicate',
        'duplicate', true,
        'id', v_existing.id,
        'player_name', v_existing.player_name,
        'final_score', v_existing.final_score,
        'duration_ms', v_existing.duration_ms,
        'ending_id', v_existing.ending_id,
        'speedrun_eligible', v_existing.speedrun_eligible,
        'created_at', v_existing.created_at
    );
end;
$$;

revoke all on function public.submit_game_run(
    uuid,
    text,
    integer,
    text,
    bigint,
    text,
    text,
    boolean,
    integer,
    integer,
    boolean,
    boolean
) from public;

grant execute on function public.submit_game_run(
    uuid,
    text,
    integer,
    text,
    bigint,
    text,
    text,
    boolean,
    integer,
    integer,
    boolean,
    boolean
) to anon, authenticated;
