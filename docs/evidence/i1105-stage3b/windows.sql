-- Item 1105 stage 3b (UTC; PST = UTC-8). run_id 2 = the bots tip 30cb9e4172af booted after import-routes.sh --compile.
-- regress: burst4.sh walks c f i3 (04:54:44..04:58:20), bots outside any party. dun: the SFK all-bot party, 05:00:50..05:10:16.
CREATE TEMP TABLE win(label TEXT, run INTEGER, t0 INTEGER, t1 INTEGER);
INSERT INTO win SELECT 'regress', 2, strftime('%s','2026-11-18 04:54:44')*1000, strftime('%s','2026-11-18 04:58:20')*1000;
INSERT INTO win SELECT 'dun', 2, strftime('%s','2026-11-18 05:00:50')*1000, strftime('%s','2026-11-18 05:10:16')*1000;
