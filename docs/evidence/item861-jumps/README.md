# Zygor step jumps and `|or` accept groups - offline acceptance on slice-861

Compiler: branch `tooling/i861` (root repo, 8f32ebe). Controller + schema: this branch.

## Compiler offline tests (`tools/guide-compiler/tests/test_item861.py`, oracle = the Zygor source lines)

    uv run --script tools/guide-compiler/tests/test_item861.py
    11 passed

Cases: (a) Chromie Time "Choose an Expansion", both faction copies: 9 entry jumps, `chromie_time == N`, target =
the labelled section's step; (b) the DF jump reaches the Story Only guide (Alliance: folded, the section has no
row; Horde: the section's step, whose completion jump names Story Only); (c) the Burning Crusade `|or` group
{60120, 60959} (Horde {60123, 60959}) marked `accept_or`; (d) a BFA guide's `|complete ... |next "Label" |or`
compiles to a label target; plus synthetic shapes and the SQL emitter.

## Full compile + import into the slice DB (`DB_CONTAINER=wow-slice-861-db import-routes.sh --compile`)

    jumps: 5720 row(s) (878 conditional, 5535 on completion; 5371 to a step of the same guide, 349 to another guide); accept |or rows: 1940
    jumps with an unresolved label: 1
      unresolved jump label: Daily Guides\Mists of Pandaria Dailies\Sunreaver Onslaught Dailies [Horde] -> only if default
    importing routes_jumps.sql (944K)...
    jump rows: 5720 imported, 5720 in routes_jumps.sql
    accept |or rows: 1940

The unresolved label is a source defect: `ZygorDailiesHordeMOP.lua:2983 Routing to Ihgaluk Crag |next only if default`.

## Acceptance (`observe slice-861 check --since-boot acceptance.check`, after the post-import restart)

    PASS  1  db  20 >= 18      entry jumps with a condition on the Chromie Time guide (9 eras x 2 + 2 Shadowlands skips)
    PASS  2  db  65 >= 18      all jumps on the Chromie Time guide (the vplan's step 1 query)
    PASS  3  db  7 >= 2        jumps naming the Story Only guide (vplan step 2)
    PASS  4  db  5720 > 0
    PASS  5  db  4 == 4        accept_or rows 60120/60959 (Alliance) + 60123/60959 (Horde)
    PASS  6  log  0 == 0       Bots.log accept_refused for an era intro quest this boot (vplan step 3)
    check: 6 passed, 0 failed

The vplan queries verbatim on the slice: `jumps_ok`, `df_ok`, `0`/`0`. No slice bot holds a Chromie Time cursor
(`character_bot_route` 0 rows), so check 6 shows no regression only and proves no behaviour; the live
verification plan covers that.

## Build and repository gates

`./dev-loop.sh --stack slice-861`: worldserver built, deployed and restarted; the updater applied
`2026_11_03_01_characters_bot_guide_step_jump.sql` (`updates` row RELEASED); `wow-sql-migration check`:
verdict ok. `./check.sh` in the tooling worktree: ALL OK: 74 passed, 0 failed.
