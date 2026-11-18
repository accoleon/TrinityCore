-- The windows (UTC; PST = UTC-8). run_id 1 = the bots tip e00243ad982c with world_z imported (banner e00243ad982c);
-- run_id 2 = the fixed build 118dc94955 (banner 118dc94955ef, clean).
-- baseline: the burst of 02:36:56 (burst4.sh), ended by the goal none at 02:47:03.
INSERT INTO win SELECT 'baseline', 1, strftime('%s','2026-11-18 02:36:56')*1000, strftime('%s','2026-11-18 02:47:03')*1000;
-- dun-baseline: the all-bot Shadowfang Keep party (finder queue at 02:47, entered 02:47:11) until the deploy at 03:04:13.
INSERT INTO win SELECT 'dun-baseline', 1, strftime('%s','2026-11-18 02:47:03')*1000, strftime('%s','2026-11-18 03:04:13')*1000;
-- dun-fixed-1: the same party resumed in the instance after the deploy's boot (03:04:41) until the goal none at 03:13:21.
INSERT INTO win SELECT 'dun-fixed-1', 2, strftime('%s','2026-11-18 03:04:41')*1000, strftime('%s','2026-11-18 03:13:21')*1000;
-- fixed: the burst of 03:15:03 (burst4.sh), ended by the goal none at 03:26:03.
INSERT INTO win SELECT 'fixed', 2, strftime('%s','2026-11-18 03:15:03')*1000, strftime('%s','2026-11-18 03:26:03')*1000;
-- dun-fixed-2: run_id 3 = 62a2e3941e (banner 62a2e3941e38, clean; adds the chase_floor_split row): the same party queued
-- again at 03:27:26 after the deploy's boot, until the goal none at 03:38:36.
INSERT INTO win SELECT 'dun-fixed-2', 3, strftime('%s','2026-11-18 03:27:26')*1000, strftime('%s','2026-11-18 03:38:36')*1000;
-- fixed-h2: walk h alone (burst4.sh ... h) at 03:29:30 on 62a2e3941e, beside the dungeon party, for the chase_floor_split
-- rows, until 03:38:36.
INSERT INTO win SELECT 'fixed-h2', 3, strftime('%s','2026-11-18 03:29:30')*1000, strftime('%s','2026-11-18 03:38:36')*1000;
