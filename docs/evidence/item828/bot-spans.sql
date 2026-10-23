-- Item 828: one bot's steps, each step's attempts in order, each attempt's trips and each trip's hops; an open row
-- shows OPEN. Trips with no attempt (goal travel, corpse run) follow in time order with step columns empty.
-- Run: sqlite3 -header -column bots-events.sqlite -cmd ".parameter set :guid 7" < bot-spans.sql
SELECT step, zyg, action, att, run, opened_by, att_end, reason, trip, trip_end, hop, kind, hop_end, how FROM (
  SELECT s.step_index AS step, s.zygor_step AS zyg, s.action AS action,
         a.id AS att, a.run_id AS run, a.opened_by AS opened_by, COALESCE(a.ended_by, 'OPEN') AS att_end, a.reason AS reason,
         t.id AS trip, CASE WHEN t.id IS NULL THEN NULL ELSE COALESCE(t.outcome, 'OPEN') END AS trip_end,
         h.hop AS hop, h.kind AS kind, CASE WHEN h.id IS NULL THEN NULL ELSE COALESCE(h.outcome, 'OPEN') END AS hop_end, h.how AS how,
         a.opened_ms AS k1, a.id AS k2, t.id AS k3, h.id AS k4
  FROM step s JOIN attempt a ON a.step_id = s.id LEFT JOIN trip t ON t.attempt_id = a.id LEFT JOIN hop h ON h.trip_id = t.id
  WHERE s.guid = :guid
  UNION ALL
  SELECT NULL, NULL, NULL, NULL, t.run_id, NULL, NULL, NULL,
         t.id, COALESCE(t.outcome, 'OPEN'), h.hop, h.kind, CASE WHEN h.id IS NULL THEN NULL ELSE COALESCE(h.outcome, 'OPEN') END, h.how,
         t.opened_ms, 0, t.id, h.id
  FROM trip t LEFT JOIN hop h ON h.trip_id = t.id
  WHERE t.guid = :guid AND t.attempt_id IS NULL
) ORDER BY k1, k2, k3, k4;
