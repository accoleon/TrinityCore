#!/usr/bin/env bash
# Per-raid rows of one stage run from the slice's event DB: measure.sh <events.sqlite> <run_id> <stage .out> [<since ms epoch>]
# The stage's end is the .out file's mtime (BotStageMgr::Finish closes it as the run ends).
set -euo pipefail
db=$1 run=$2 out=$3 since=${4:-0}
end_ms=$(python3 -c "import os,sys; print(int(os.stat(sys.argv[1]).st_mtime*1000))" "$out")
q() { sqlite3 -readonly -header -column "$db" "$1"; echo; }
echo "stage end (ms epoch) $end_ms  ($out)"; echo
echo "== finder.proposal rows: proposal, result, the member's LFG state on the row"
q "select json_extract(payload,'$.proposal') proposal, json_extract(payload,'$.result') result, json_extract(payload,'$.state') state, count(*) n
   from event where run_id=$run and t>=$since and subsystem='Group' and feature='finder' and type='proposal' group by 1,2,3 order by 1,2,3"
echo "== per LFG group: first run.enter (s after the stage end), run.enter what=member rows, what=start, run.end ended_by"
q "with e as (select json_extract(payload,'$.group') g, t, json_extract(payload,'$.what') w from event
              where run_id=$run and t>=$since and subsystem='Group' and feature='run' and type='enter'),
        x as (select json_extract(payload,'$.group') g, group_concat(json_extract(payload,'$.ended_by')) ended_by, count(*) n from event
              where run_id=$run and t>=$since and subsystem='Group' and feature='run' and type='end' group by 1)
   select e.g lfg_group, round((min(e.t)-$end_ms)/1000.0,2) first_enter_s, sum(e.w='member') members, sum(e.w='start') start_rows,
          coalesce(x.ended_by,'') ended_by from e left join x on x.g=e.g group by e.g order by min(e.t)"
echo "== run.end rows by ended_by"
q "select json_extract(payload,'$.ended_by') ended_by, count(*) n from event where run_id=$run and t>=$since and subsystem='Group' and feature='run' and type='end' group by 1"
echo "== finder.stale rows by result"
q "select json_extract(payload,'$.result') result, count(*) n from event where run_id=$run and t>=$since and subsystem='Group' and feature='finder' and type='stale' group by 1"
echo "== finder.queue rows by result (queued = a bot the pool queue QueueRaids seated)"
q "select json_extract(payload,'$.result') result, count(*) n from event where run_id=$run and t>=$since and subsystem='Group' and feature='finder' and type='queue' group by 1"
echo "== finder.instant rows (the stage raid block's instant entry)"
q "select t, round((t-$end_ms)/1000.0,2) s_after_stage_end, payload from event where run_id=$run and t>=$since and subsystem='Group' and feature='finder' and type='instant' order by t"
echo "== dungeon guide progress per LFG group: Guide.step rows (open/done), the highest step order, pulls, encounters"
q "select json_extract(payload,'$.group') lfg_group, sum(type='open') opened, sum(type='done') done, max(json_extract(payload,'$.step')) max_step
   from event where run_id=$run and t>=$since and subsystem='Guide' and feature='step' and json_extract(payload,'$.group') like 'Party%' group by 1 order by 1"
q "select json_extract(payload,'$.group') lfg_group, count(*) pull_rows from event where run_id=$run and t>=$since and subsystem='Group' and feature='pull' and type='pull'
   group by 1 order by 1"
q "select * from encounter where run_id=$run and opened_ms>=$since" 2>/dev/null || true
echo "== first boss pull per LFG group (Encounter.pull.stats rows of its members), s after the stage end"
q "with m as (select guid, json_extract(payload,'$.group') g from event where run_id=$run and t>=$since and subsystem='Group' and feature='run' and type='enter' and json_extract(payload,'$.what')='member')
   select m.g lfg_group, json_extract(e.payload,'$.encounter') encounter_row, count(*) players, round((min(e.t)-$end_ms)/1000.0,1) boss_pull_s
   from event e join m on m.guid=e.guid where e.run_id=$run and e.t>=$since and e.subsystem='Encounter' and e.feature='pull' and e.type='stats' group by 1,2 order by 4"
echo "== span of this run's rows after the stage end (s)"
q "select round((max(t)-$end_ms)/1000.0,1) last_row_s from event where run_id=$run and t>=$since"
echo "== instant entry to inside, per LFG group: the finder.instant row (the join, ms after its raid block's end) to the group's first run.enter"
q "with i as (select json_extract(payload,'$.group') g, t, json_extract(payload,'$.ms') ms from event where run_id=$run and t>=$since and subsystem='Group' and feature='finder' and type='instant' and json_extract(payload,'$.result')='joined'),
        e as (select json_extract(payload,'$.group') g, min(t) t from event where run_id=$run and t>=$since and subsystem='Group' and feature='run' and type='enter' group by 1)
   select i.g lfg_group, i.ms block_to_join_ms, round((e.t-i.t)/1000.0,2) join_to_first_enter_s, round((e.t-i.t+i.ms)/1000.0,2) block_to_first_enter_s from i left join e on e.g=i.g order by i.t"
