-- Orders of the instance controller per kind (Group.controller.order), one row per (party, order_id), since :since (ms).
-- run: sqlite3 bots-events.sqlite -cmd ".param set :since <ms>" < orders-by-kind.sql
WITH o AS (
  SELECT json_extract(payload,'$.party') party, json_extract(payload,'$.order_id') id, json_extract(payload,'$.kind') kind,
         json_extract(payload,'$.state') state, json_extract(payload,'$.reason') reason
  FROM event WHERE subsystem='Group' AND feature='controller' AND type='order' AND t >= :since AND t < :until
), per AS (
  SELECT party, id, MAX(kind) kind,
    MAX(state IN ('accepted') OR (state='refused' AND reason<>'unknown')) acked,
    MAX(state IN ('landed','missed','refused','expired','cancelled')) closed,
    MAX(CASE WHEN state IN ('landed','missed','refused','expired','cancelled') THEN state END) outcome
  FROM o GROUP BY party, id
)
SELECT kind, COUNT(*) orders, SUM(acked) acknowledged, SUM(closed) with_outcome, SUM(1-closed) open_ FROM per GROUP BY kind
UNION ALL SELECT 'outcome ' || kind || ' ' || COALESCE(outcome,'-'), COUNT(*), NULL, NULL, NULL FROM per GROUP BY kind, outcome;
